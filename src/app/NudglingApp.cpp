// SPDX-License-Identifier: MIT
#ifdef ARDUINO_ARCH_ESP32
#include "NudglingApp.h"

#include <Preferences.h>
#include <esp_random.h>

#include <new>

namespace nudgling {

namespace {
// Survives deep sleep, lost when power is removed.
struct Kept {
  uint32_t magic;
  uint32_t naps;
  char personality[12];
  bool wakeTest;  // this deep sleep was the second half of the wake test
};
constexpr uint32_t kMagic = 0x4E554432;  // "NUD2". Change it when Kept changes.
constexpr uint32_t kWakeTestMs = 30000;
constexpr uint32_t kSleepRetryMs = 60000;
constexpr uint8_t kMaxSleepFailures = 3;
constexpr uint8_t kLowBatteryReadings = 3;
RTC_DATA_ATTR Kept kept;

bool findPersonality(const char* name, Personality& out) {
  for (int i = 0; i < personalities::kCount; ++i) {
    const Personality p = personalities::byIndex(i);
    if (strcmp(p.name, name) == 0) {
      out = p;
      return true;
    }
  }
  return false;
}
}  // namespace

void NudglingApp::begin(const AppConfig& cfg) {
  cfg_ = cfg;
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  // On battery nobody reads the log. By default each line could then wait 100 ms for a computer,
  // which would make the eyes stutter.
  Serial.setTxTimeoutMs(5);
#endif
  const bool remembers = sleepcontrol::bootReason() != sleepcontrol::Boot::PowerOn && kept.magic == kMagic;
  const bool woke = remembers && sleepcontrol::wokeFromDeepSleep();
  Personality who = cfg_.personality;
  if (remembers) {
    ++kept.naps;
    // Keep a personality that was chosen over the console before the nap.
    if (strcmp(kept.personality, who.name) != 0) findPersonality(kept.personality, who);
  } else {
    kept = Kept{};
    kept.magic = kMagic;
  }
  strlcpy(kept.personality, who.name, sizeof(kept.personality));

  pet_ = new (petMemory_) Pet(esp_random(), cfg_.eyes, cfg_.motion, who);
  policy_.setConfig(cfg_.power);

  Wire.begin(cfg_.pinSda, cfg_.pinScl, cfg_.i2cHz);
  displayOk_ = display_.begin(cfg_.display);
  if (displayOk_)
    NUDGLING_LOG("display ok (%s)", display_.controller() == OledController::SH1106 ? "SH1106" : "SSD1306");
  else
    NUDGLING_LOG("no display at 0x%02X, check SDA/SCL/power", cfg_.display.address);

  sensorOk_ = sensor_.begin(cfg_.tapG);
  if (sensorOk_)
    NUDGLING_LOG("LIS3DH ok at 0x%02X", sensor_.address());
  else
    NUDGLING_LOG("no LIS3DH at 0x18 or 0x19, running without motion");

  if (sleepcontrol::canWakeFromLightSleep(cfg_.pinMotionInt)) {
    pinMode(uint8_t(cfg_.pinMotionInt), INPUT_PULLDOWN);
  } else if (cfg_.pinMotionInt >= 0) {
    NUDGLING_LOG("GPIO%d does not exist, so the pet will not sleep", cfg_.pinMotionInt);
    cfg_.pinMotionInt = -1;
  }
#ifdef CONFIG_IDF_TARGET_ESP32C3
  if (cfg_.pinBatterySense > 4) {  // GPIO5 is on ADC2, which does not work reliably on this chip
    NUDGLING_LOG("GPIO%d cannot measure the battery, use GPIO0 to GPIO4", cfg_.pinBatterySense);
    cfg_.pinBatterySense = -1;
  }
#endif
  if (!cfg_.mounting.valid()) {
    NUDGLING_LOG("mounting uses an axis twice, using the default");
    cfg_.mounting = Mounting();
  }
  if (cfg_.pinMotionInt >= 0 && cfg_.power.allowDeepSleep && !sleepcontrol::canWakeFromDeepSleep(cfg_.pinMotionInt))
    NUDGLING_LOG("GPIO%d cannot wake this chip from deep sleep, using light sleep only", cfg_.pinMotionInt);

  Preferences flash;
  flash.begin("nudgling", false);  // read-only would fail the first time, before it exists
  const uint32_t saved = flash.getUInt("waketest", 0);
  flash.end();
  // A result only counts for the pin it was measured on.
  tested_ = (saved >> 8) == uint32_t(cfg_.pinMotionInt + 1) ? uint8_t(saved & 0xFF) : 0;
  const bool testing = finishWakeTest();
  if (cfg_.requireWakeTest && cfg_.power.enabled && cfg_.pinMotionInt >= 0 && !tested_)
    NUDGLING_LOG("sleep is off until you run: waketest");

  frameGate_.setPeriod(policy_.framePeriodMs(PowerMode::Active));
  if (displayOk_) display_.setContrast(policy_.contrast(mode_));
  if (woke && !testing) {
    NUDGLING_LOG("woke from deep sleep, nap %lu", (unsigned long)kept.naps);
    pet_->onWake(millis());
  }
}

void NudglingApp::sampleMotion(uint32_t now) {
  Accel raw;
  if (!sensor_.read(raw)) {
    if (++sensorErrors_ > 20) {
      NUDGLING_LOG("lost the LIS3DH");
      sensorOk_ = false;
      sensorErrors_ = 0;
    }
    return;
  }
  sensorErrors_ = 0;
  if (sensor_.tapped()) pet_->onTap(now);
  const Accel a = cfg_.mounting.apply(raw);
  pet_->onAccel(now, a);
#ifndef NUDGLING_NO_CONSOLE
  if (stream_) Serial.printf("x:%.3f,y:%.3f,z:%.3f,intensity:%.3f\n", a.x, a.y, a.z, pet_->motion.intensity());
#endif
}

void NudglingApp::loop() {
  const uint32_t now = millis();
  if (sensorOk_ && sampleGate_.due(now)) sampleMotion(now);
#ifndef NUDGLING_NO_CONSOLE
  pollConsole(now);
#endif
  if ((!displayOk_ || !sensorOk_) && retryGate_.due(now)) {  // allows plugging parts in while running
    if (!displayOk_ && (displayOk_ = display_.begin(cfg_.display))) {
      display_.setContrast(policy_.contrast(mode_));
      if (mode_ == PowerMode::ScreenOff) display_.setPower(false);
    }
    if (!sensorOk_) sensorOk_ = sensor_.begin(cfg_.tapG);
  }
  if (cfg_.pinBatterySense >= 0 && batteryGate_.due(now)) checkBattery(now);

  if (frameGate_.due(now)) {
    pet_->update(now);
    logChanges();
    applyPower(now);
    if (displayOk_ && mode_ != PowerMode::ScreenOff) {
      pet_->render(canvas_);
      if (!display_.show(canvas_)) {
        NUDGLING_LOG("display stopped answering");
        displayOk_ = false;
      }
    }
  }
  const uint32_t a = sampleGate_.remaining(millis()), b = frameGate_.remaining(millis());
  const uint32_t idle = sensorOk_ && a < b ? a : b;
  if (idle) delay(idle);  // lets the idle task halt the CPU between samples
}

void NudglingApp::logChanges() {
  if (pet_->reactions() != loggedReactions_) {
    loggedReactions_ = pet_->reactions();
    NUDGLING_LOG("%s -> %s", toString(pet_->lastEvent()), pet_->eyes.expression().name);
  }
  if (pet_->behavior.mood() != loggedMood_) {
    loggedMood_ = pet_->behavior.mood();
    NUDGLING_LOG("mood: %s", toString(loggedMood_));
  }
}

SleepPermit NudglingApp::sleepPermit() const {
  SleepPermit p = SleepPermit::none();
  // Without the sensor nothing could switch the display on again. With a computer connected the
  // pet stays visible, so that you can see what you are working on.
  if (!sensorOk_ || usb_) return p;
  p.screenOff = true;
  if (cfg_.pinMotionInt < 0 || sleepFailures_ >= kMaxSleepFailures) return p;
  if (sleepFailures_ && elapsed(millis(), lastSleepFailure_) < kSleepRetryMs) return p;
  p.lightSleep = !cfg_.requireWakeTest || (tested_ & kLightTested);
  p.deepSleep =
      (!cfg_.requireWakeTest || (tested_ & kDeepTested)) && sleepcontrol::canWakeFromDeepSleep(cfg_.pinMotionInt);
  return p;
}

void NudglingApp::applyPower(uint32_t now) {
  usb_ = cfg_.stayAwakeOnUsb && sleepcontrol::usbHostPresent();
  const PowerMode want = policy_.decide(pet_->behavior.mood(), pet_->behavior.asleepFor(now), sleepPermit());
  if (want == PowerMode::DeepSleep) return goDeepSleep();
  if (want == PowerMode::LightSleep) return goLightSleep(now);
  if (want == mode_) return;
  const bool wasOff = mode_ == PowerMode::ScreenOff;
  mode_ = want;
  frameGate_.setPeriod(policy_.framePeriodMs(want));
  if (displayOk_) {
    if (want == PowerMode::ScreenOff) display_.setPower(false);
    if (wasOff) display_.setPower(true);
    display_.setContrast(policy_.contrast(want));
  }
  NUDGLING_LOG("power: %s", toString(want));
}

// Prepares the sensor to wake the chip, and proves as much of it as can be proved without moving:
// that the sensor accepts its settings, and that a signal on INT1 really arrives at the ESP32.
bool NudglingApp::armWakeUp() {
  const uint8_t pin = uint8_t(cfg_.pinMotionInt);
  bool wire = sensor_.driveInt1(true);
  delay(1);
  wire = wire && digitalRead(pin) == HIGH;
  wire = sensor_.driveInt1(false) && wire;
  delay(1);
  wire = wire && digitalRead(pin) == LOW;
  if (!wire) {
    sleepFailed("no signal from INT1, check the wire");
    return false;
  }
  if (!sensor_.armWake(cfg_.wakeG)) {
    sleepFailed("the sensor did not accept its wake-up settings");
    return false;
  }
  return true;
}

// Undoes everything that was switched off for sleeping.
void NudglingApp::backAwake(bool moved) {
  if (!sensor_.resume()) {
    NUDGLING_LOG("the LIS3DH did not come back");
    sensorOk_ = false;  // blocks sleep; loop() keeps trying to start it again
  }
  if (displayOk_) {
    display_.setPower(true);
    display_.setContrast(policy_.contrast(PowerMode::Dimmed));
  }
  mode_ = PowerMode::Dimmed;
  frameGate_.setPeriod(policy_.framePeriodMs(mode_));
  if (moved) pet_->onWake(millis());
}

void NudglingApp::sleepFailed(const char* why) {
  if (sleepFailures_ < kMaxSleepFailures) ++sleepFailures_;
  lastSleepFailure_ = millis();
  NUDGLING_LOG("cannot sleep: %s%s", why,
               sleepFailures_ >= kMaxSleepFailures ? ". Not trying again until restarted" : "");
}

void NudglingApp::goLightSleep(uint32_t now) {
  NUDGLING_LOG("power: light sleep");
  if (displayOk_) display_.setPower(false);
  if (!armWakeUp()) return backAwake(false);
  const uint32_t budget = policy_.lightSleepBudget(pet_->behavior.asleepFor(now), sleepPermit().deepSleep);
  const sleepcontrol::Result r = sleepcontrol::lightSleep(cfg_.pinMotionInt, budget);
  NUDGLING_LOG("%s", toString(r));
  switch (r) {
    case sleepcontrol::Result::WokeByPin: sleepFailures_ = 0; return backAwake(true);
    case sleepcontrol::Result::WokeByTimer:
      // Probably time for deep sleep, but only by the usual rules. The timer alone is no reason.
      sleepFailures_ = 0;
      if (sensor_.resume() && policy_.decide(pet_->behavior.mood(), pet_->behavior.asleepFor(millis()),
                                             sleepPermit()) == PowerMode::DeepSleep)
        return goDeepSleep();
      return backAwake(false);
    default: sleepFailed(toString(r)); return backAwake(false);
  }
}

void NudglingApp::goDeepSleep() {
  NUDGLING_LOG("power: deep sleep");
  if (displayOk_) display_.setPower(false);
  if (!armWakeUp()) return backAwake(false);
  strlcpy(kept.personality, pet_->behavior.personality().name, sizeof(kept.personality));
  const sleepcontrol::Result r = sleepcontrol::deepSleep(cfg_.pinMotionInt);
  const bool moved = r == sleepcontrol::Result::WokeByPin;
  if (!moved) sleepFailed(toString(r));
  backAwake(moved);
}

// ---------------------------------------------------------------- wake test
// Shows on the real pet that movement wakes it, first from light sleep and then from deep sleep.
// A timer ends each part after 30 s, so a failed test cannot leave the pet stuck.
void NudglingApp::wakeTest() {
  if (!sensorOk_ || cfg_.pinMotionInt < 0) {
    NUDGLING_LOG("wake test: needs a working LIS3DH and an INT1 pin");
    return;
  }
  saveWakeTest(0);
  sleepFailures_ = 0;
  NUDGLING_LOG("wake test 1 of 2: put the pet down. When the screen goes dark, count to three and pick it up");
  delay(4000);
  if (displayOk_) display_.setPower(false);
  if (!armWakeUp()) return backAwake(false);
  const uint32_t start = millis();
  sleepcontrol::Result r = sleepcontrol::lightSleep(cfg_.pinMotionInt, kWakeTestMs);
  const uint32_t slept = elapsed(millis(), start);
  const bool passed = r == sleepcontrol::Result::WokeByPin && slept >= 500;
  backAwake(passed);
  if (!passed) {
    NUDGLING_LOG("wake test FAILED: %s",
                 r == sleepcontrol::Result::WokeByPin ? "it woke by itself, raise wakeG" : toString(r));
    pet_->behavior.show(expressions::kSad, millis(), 5000);
    return;
  }
  saveWakeTest(kLightTested);
  if (!sleepcontrol::canWakeFromDeepSleep(cfg_.pinMotionInt)) {
    NUDGLING_LOG("wake test passed for light sleep. This pin cannot do deep sleep");
    return;
  }
  NUDGLING_LOG("light sleep passed. Part 2 of 2: put it down, wait for dark, count to three, pick it up");
  delay(6000);
  if (displayOk_) display_.setPower(false);
  if (!armWakeUp()) return backAwake(false);
  strlcpy(kept.personality, pet_->behavior.personality().name, sizeof(kept.personality));
  kept.wakeTest = true;
  r = sleepcontrol::deepSleep(cfg_.pinMotionInt, kWakeTestMs);  // continues in finishWakeTest() after the restart
  kept.wakeTest = false;
  sleepFailed(toString(r));
  backAwake(false);
}

/// True if this boot was the end of a wake test.
bool NudglingApp::finishWakeTest() {
  const bool testing = kept.wakeTest;
  kept.wakeTest = false;
  if (!testing) return false;
  const bool passed = sleepcontrol::wokeFromDeepSleep();
  if (passed) saveWakeTest(tested_ | kDeepTested);
  NUDGLING_LOG("wake test: deep sleep %s", passed ? "passed" : "FAILED, using light sleep only");
  pet_->behavior.show(passed ? expressions::kHappy : expressions::kSad, millis(), 5000);
  return true;
}

void NudglingApp::saveWakeTest(uint8_t passed) {
  tested_ = passed;
  Preferences flash;
  flash.begin("nudgling", false);
  flash.putUInt("waketest", uint32_t(cfg_.pinMotionInt + 1) << 8 | passed);
  flash.end();
}

int NudglingApp::batteryMillivolts() {
  if (cfg_.pinBatterySense < 0) return 0;
  uint32_t sum = 0;
  for (int i = 0; i < 8; ++i) sum += analogReadMilliVolts(uint8_t(cfg_.pinBatterySense));
  return int(float(sum) / 8.0f * cfg_.batteryDivider);
}

void NudglingApp::checkBattery(uint32_t now) {
  const int mv = batteryMillivolts();
  NUDGLING_LOG("battery %d mV, about %d%%", mv, batteryPercent(mv));
  // Below 2 V the divider is not connected. One low reading can be a dip, so wait for three.
  if (mv <= 2000 || mv >= cfg_.batteryEmptyMv) {
    lowBattery_ = 0;
  } else if (++lowBattery_ >= kLowBatteryReadings) {
    lowBattery_ = 0;
    NUDGLING_LOG("battery empty, going to sleep");
    pet_->behavior.sleep(now);
  }
}

#ifndef NUDGLING_NO_CONSOLE
void NudglingApp::pollConsole(uint32_t now) {
  while (Serial.available()) {
    const char c = char(Serial.read());
    if (c == '\n' || c == '\r') {
      line_[lineLen_] = 0;
      if (lineLen_) runCommand(line_, now);
      lineLen_ = 0;
    } else if (lineLen_ < sizeof(line_) - 1) {
      line_[lineLen_++] = c;
    }
  }
}

void NudglingApp::runCommand(char* line, uint32_t now) {
  char* arg = strchr(line, ' ');
  if (arg)
    *arg++ = 0;
  else
    arg = line + strlen(line);

  if (!strcmp(line, "face")) {
    if (const Expression* e = expressions::find(arg))
      pet_->behavior.show(*e, now, 5000);
    else
      for (int i = 0; i < expressions::kCount; ++i) Serial.println(expressions::kAll[i]->name);
  } else if (!strcmp(line, "event")) {
    for (int i = 0; i < kEventCount; ++i) {
      if (!*arg)
        Serial.println(toString(Event(i)));
      else if (!strcmp(arg, toString(Event(i))))
        pet_->onEvent(Event(i), now);
    }
  } else if (!strcmp(line, "be")) {
    Personality p;
    if (findPersonality(arg, p))
      pet_->behavior.setPersonality(p);
    else
      for (int i = 0; i < personalities::kCount; ++i) Serial.println(personalities::byIndex(i).name);
  } else if (!strcmp(line, "sleep")) {
    pet_->behavior.sleep(now);
  } else if (!strcmp(line, "waketest")) {
    wakeTest();
  } else if (!strcmp(line, "stream")) {
    stream_ = !stream_;
  } else if (!strcmp(line, "status")) {
    Serial.println("Nudgling " NUDGLING_VERSION ", not yet validated on hardware");
    Serial.printf("personality %s, mood %s, face %s, %s, %s, intensity %.3f g\n", pet_->behavior.personality().name,
                  toString(pet_->behavior.mood()), pet_->eyes.expression().name, toString(pet_->motion.orientation()),
                  pet_->motion.held() ? "held" : "resting", pet_->motion.intensity());
    Serial.printf("display %s, sensor %s, power %s, usb %s, battery %d mV, naps %lu, free heap %lu\n",
                  displayOk_ ? "ok" : "missing", sensorOk_ ? "ok" : "missing", toString(mode_), usb_ ? "yes" : "no",
                  batteryMillivolts(), (unsigned long)kept.naps, (unsigned long)ESP.getFreeHeap());
    Serial.printf("wake test: light sleep %s, deep sleep %s, failures %u\n",
                  tested_ & kLightTested ? "passed" : "not passed", tested_ & kDeepTested ? "passed" : "not passed",
                  unsigned(sleepFailures_));
    if (sleepcontrol::usbHostPresent())
      Serial.println("USB is connected: keep the battery power OFF until it is unplugged");
  } else {
    Serial.println("commands: face [name] | event [name] | be [personality] | sleep | waketest | stream | status");
  }
}
#endif

}  // namespace nudgling
#endif
