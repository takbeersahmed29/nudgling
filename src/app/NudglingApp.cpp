// SPDX-License-Identifier: MIT
#ifdef ARDUINO_ARCH_ESP32
#include "NudglingApp.h"

#include <esp_random.h>

namespace nudgling {

namespace {
// Survives deep sleep, lost when power is removed.
struct Kept {
  uint32_t magic;
  uint32_t naps;
  char personality[12];
};
constexpr uint32_t kMagic = 0x4E554447;  // "NUDG"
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
  const bool woke = sleepcontrol::wokeFromDeepSleep() && kept.magic == kMagic;
  Personality who = cfg_.personality;
  if (woke) {
    ++kept.naps;
    // Keep a personality that was chosen over the console before the nap.
    if (strcmp(kept.personality, who.name) != 0) findPersonality(kept.personality, who);
  } else {
    kept = Kept{};
    kept.magic = kMagic;
  }
  strlcpy(kept.personality, who.name, sizeof(kept.personality));

  static Pet pet(esp_random(), cfg_.eyes, cfg_.motion, who);
  pet_ = &pet;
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

  if (cfg_.pinMotionInt >= 0) pinMode(cfg_.pinMotionInt, INPUT_PULLDOWN);
  if (!cfg_.mounting.valid()) {
    NUDGLING_LOG("mounting uses an axis twice, using the default");
    cfg_.mounting = Mounting();
  }
  if (cfg_.power.allowDeepSleep && !sleepcontrol::canWakeFromDeepSleep(cfg_.pinMotionInt)) {
    NUDGLING_LOG("GPIO%d cannot wake this chip from deep sleep, using light sleep only", cfg_.pinMotionInt);
    PowerConfig p = cfg_.power;
    p.allowDeepSleep = false;
    policy_.setConfig(p);
  }

  frameGate_.setPeriod(policy_.framePeriodMs(PowerMode::Active));
  if (displayOk_) display_.setContrast(policy_.contrast(mode_));
  if (woke) {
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
    if (!displayOk_ && (displayOk_ = display_.begin(cfg_.display))) display_.setContrast(policy_.contrast(mode_));
    if (!sensorOk_) sensorOk_ = sensor_.begin(cfg_.tapG);
  }
  if (cfg_.pinBatterySense >= 0 && batteryGate_.due(now)) checkBattery(now);

  if (frameGate_.due(now)) {
    pet_->update(now);
    logChanges();
    applyPower(now);
    if (displayOk_) {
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

void NudglingApp::applyPower(uint32_t now) {
  usb_ = cfg_.stayAwakeOnUsb && sleepcontrol::usbHostPresent();
  // Without a working wake-up signal, sleeping would be a one-way trip.
  const bool inhibit = usb_ || !sensorOk_ || cfg_.pinMotionInt < 0;
  const PowerMode want = policy_.decide(pet_->behavior.mood(), pet_->behavior.asleepFor(now), inhibit);
  if (want == PowerMode::DeepSleep) goDeepSleep();
  if (want == PowerMode::LightSleep) {
    goLightSleep(now);
    return;
  }
  if (want != mode_) {
    mode_ = want;
    frameGate_.setPeriod(policy_.framePeriodMs(want));
    if (displayOk_) display_.setContrast(policy_.contrast(want));
    NUDGLING_LOG("power: %s", toString(want));
  }
}

void NudglingApp::goLightSleep(uint32_t now) {
  NUDGLING_LOG("power: light sleep");
  if (displayOk_) display_.setPower(false);
  sensor_.armWake(cfg_.wakeG);
  const bool moved =
      sleepcontrol::lightSleep(cfg_.pinMotionInt, policy_.lightSleepBudget(pet_->behavior.asleepFor(now)));
  if (!moved) goDeepSleep();  // the time budget ran out
  sensor_.resume();
  if (displayOk_) display_.setPower(true);
  NUDGLING_LOG("woke from light sleep");
  mode_ = PowerMode::Dimmed;  // makes the next frame restore full brightness
  pet_->onWake(millis());
}

void NudglingApp::goDeepSleep() {
  NUDGLING_LOG("power: deep sleep");
  if (displayOk_) display_.setPower(false);
  sensor_.armWake(cfg_.wakeG);
  strlcpy(kept.personality, pet_->behavior.personality().name, sizeof(kept.personality));
  sleepcontrol::deepSleep(cfg_.pinMotionInt);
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
  if (mv > 2000 && mv < cfg_.batteryEmptyMv) {  // below 2 V the divider is not connected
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
  } else if (!strcmp(line, "stream")) {
    stream_ = !stream_;
  } else if (!strcmp(line, "status")) {
    Serial.printf("personality %s, mood %s, face %s, %s, %s, intensity %.3f g\n", pet_->behavior.personality().name,
                  toString(pet_->behavior.mood()), pet_->eyes.expression().name, toString(pet_->motion.orientation()),
                  pet_->motion.held() ? "held" : "resting", pet_->motion.intensity());
    Serial.printf("display %s, sensor %s, power %s, usb %s, battery %d mV, naps %lu, free heap %lu\n",
                  displayOk_ ? "ok" : "missing", sensorOk_ ? "ok" : "missing", toString(mode_), usb_ ? "yes" : "no",
                  batteryMillivolts(), (unsigned long)kept.naps, (unsigned long)ESP.getFreeHeap());
  } else {
    Serial.println("commands: face [name] | event [name] | be [personality] | sleep | stream | status");
  }
}
#endif

}  // namespace nudgling
#endif
