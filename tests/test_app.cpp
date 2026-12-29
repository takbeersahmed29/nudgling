// The real NudglingApp, SleepControl and drivers, running on a pretend board that can fail in the
// ways that matter for sleep. SPDX-License-Identifier: MIT
#include <esp_sleep.h>

#include <memory>

#include "Nudgling.h"
#include "check.h"
using namespace nudgling;
using fake::board;

namespace {
enum class End { Awake, Deep, Forever };

struct Rig {
  std::unique_ptr<NudglingApp> app;
  AppConfig cfg;
  uint64_t wakeMask = 0, timerUs = 0;

  Rig() {
    board = fake::Board();
    cfg.requireWakeTest = false;         // most tests are about what happens once sleep is allowed
    cfg.power.displayOffAfterMs = 2000;  // shorter than the defaults, to keep the tests fast
    cfg.power.deepSleepAfterMs = 60000;
  }
  void boot(int cause = ESP_SLEEP_WAKEUP_UNDEFINED) {
    board.reboot(cause);
    board.log.clear();
    app.reset(new NudglingApp);
    app->begin(cfg);
  }
  End run(uint32_t ms) {
    try {
      for (const uint32_t end = millis() + ms; int32_t(end - millis()) > 0;) app->loop();
    } catch (const fake::DeepSleep& d) {
      wakeMask = d.pinMask;
      timerUs = d.timerUs;
      return End::Deep;
    } catch (const fake::SleptForever&) {
      return End::Forever;
    }
    return End::Awake;
  }
  End nap(uint32_t ms = 60000) {
    app->pet().behavior.sleep(millis());
    return run(ms);
  }
  End type(const char* line) {
    board.input += line;
    board.input += "\n";
    return run(200);
  }
  Mood mood() { return app->pet().behavior.mood(); }
};
constexpr uint32_t kLongNap = 70000;
}  // namespace

TEST("app: moving the pet wakes it from light sleep") {
  Rig r;
  r.boot();
  board.movesInMs = 5000;
  CHECK(r.nap(2500) == End::Awake);
  CHECK(board.lightSleeps == 1);
  CHECK(r.mood() == Mood::Reacting);
  CHECK(board.displayOn);
}

TEST("app: left alone, it goes from light sleep to deep sleep with only INT1 armed") {
  Rig r;
  r.boot();
  CHECK(r.nap(kLongNap) == End::Deep);
  CHECK(board.lightSleeps == 1);
  CHECK(r.wakeMask == 1ULL << 3 && r.timerUs == 0);
  CHECK(!board.displayOn);
  CHECK(millis() >= 60000);
  r.boot(ESP_SLEEP_WAKEUP_GPIO);
  CHECK(board.said("woke from deep sleep"));
  CHECK(r.mood() == Mood::Reacting);
}

TEST("app: deep sleep is never used when it is not allowed") {
  for (int cause : {int(ESP_SLEEP_WAKEUP_UART), int(ESP_SLEEP_WAKEUP_TIMER), int(ESP_SLEEP_WAKEUP_UNDEFINED)}) {
    Rig r;
    r.cfg.power.allowDeepSleep = false;
    r.boot();
    board.oddWakeCause = cause;
    CHECK(r.nap(kLongNap) == End::Awake);
  }
}

TEST("app: light sleep is never used when it is not allowed") {
  Rig r;
  r.cfg.power.allowLightSleep = false;
  r.boot();
  CHECK(r.nap(30000) == End::Awake);
  CHECK(board.lightSleeps == 0);
  CHECK(r.app->powerMode() == PowerMode::ScreenOff && !board.displayOn);
  CHECK(r.run(kLongNap) == End::Deep);
}

TEST("app: power management can be switched off completely") {
  Rig r;
  r.cfg.power.enabled = false;
  r.boot();
  CHECK(r.nap(kLongNap) == End::Awake);
  CHECK(board.lightSleeps == 0 && board.displayOn);
}

TEST("app: an unexpected wake-up or a refusal does not lead to deep sleep") {
  for (int i = 0; i < 2; ++i) {
    Rig r;
    r.boot();
    if (i)
      board.lightSleepStart = ESP_ERR_INVALID_STATE;
    else
      board.oddWakeCause = ESP_SLEEP_WAKEUP_UART;
    CHECK(r.nap(10000) == End::Awake);
    CHECK(board.said("cannot sleep"));
    CHECK(r.app->powerMode() == PowerMode::ScreenOff);
  }
}

TEST("app: no sleep if a wake-up source cannot be set up") {
  for (int i = 0; i < 3; ++i) {
    Rig r;
    r.boot();
    (i == 0 ? board.gpioWakeEnable : i == 1 ? board.gpioWakeSource : board.timerWake) = ESP_FAIL;
    CHECK(r.nap(10000) == End::Awake);
    CHECK(board.lightSleeps == 0);
    CHECK(board.said("no working wake-up source"));
  }
  Rig r;
  r.cfg.power.allowLightSleep = false;
  r.boot();
  board.deepSleepWake = ESP_FAIL;
  CHECK(r.nap(kLongNap) == End::Awake);
  CHECK(board.said("no working wake-up source"));
}

TEST("app: a refused deep sleep leaves a working pet") {
  Rig r;
  r.boot();
  board.deepSleepStart = ESP_ERR_INVALID_STATE;
  CHECK(r.nap(kLongNap) == End::Awake);
  CHECK(board.said("the chip refused to sleep"));
  CHECK(r.app->hasSensor());
  r.type("event tap");
  r.run(200);
  CHECK(r.mood() == Mood::Reacting && board.displayOn);
}

TEST("app: a broken or shorted INT1 wire is noticed before sleeping") {
  for (int i = 0; i < 2; ++i) {
    Rig r;
    r.boot();
    (i ? board.intStuckHigh : board.intWireConnected) = i;
    CHECK(r.nap(kLongNap) == End::Awake);
    CHECK(board.lightSleeps == 0);
    CHECK(board.said("no signal from INT1"));
    CHECK(r.app->hasSensor());  // it still feels taps while awake
  }
}

TEST("app: it gives up after three failures, and says so once") {
  Rig r;
  r.boot();
  board.intWireConnected = false;
  CHECK(r.nap(200000) == End::Awake);
  size_t n = 0;
  for (size_t at = 0; (at = board.log.find("cannot sleep", at)) != std::string::npos; ++at) ++n;
  CHECK(n == 3);
  CHECK(board.said("Not trying again until restarted"));
  CHECK(!r.app->sleepPermit().lightSleep && !r.app->sleepPermit().deepSleep && r.app->sleepPermit().screenOff);
}

TEST("app: a sensor that dies while being armed keeps the pet awake and visible") {
  Rig r;
  r.boot();
  board.dieInWakeMode = true;
  CHECK(r.nap(3000) == End::Awake);
  CHECK(board.lightSleeps == 0);
  CHECK(board.said("did not accept its wake-up settings"));
  CHECK(!r.app->hasSensor() && board.displayOn);  // nothing could switch a dark display on again
  board.dieInWakeMode = false;                    // plugged in again
  r.run(4000);
  CHECK(r.app->hasSensor());
}

TEST("app: it never sleeps without a sensor") {
  Rig r;
  board.sensorPresent = false;
  r.boot();
  CHECK(r.nap(kLongNap) == End::Awake);
  CHECK(board.lightSleeps == 0 && board.displayOn);
}

TEST("app: pins that cannot wake the chip") {
  for (int pin : {-1, 25, 99}) {
    Rig r;
    r.cfg.pinMotionInt = int8_t(pin);
    r.boot();
    CHECK(r.nap(kLongNap) == End::Awake);
    CHECK(board.lightSleeps == 0);
    CHECK(r.app->powerMode() == PowerMode::ScreenOff);
  }
  Rig r;
  r.cfg.pinMotionInt = 10;  // fine for light sleep on the C3, useless for deep sleep
  r.boot();
  CHECK(board.said("using light sleep only"));
  CHECK(r.app->sleepPermit().lightSleep && !r.app->sleepPermit().deepSleep);
}

TEST("app: stays awake and visible while a computer is connected") {
  Rig r;
  r.boot();
  board.usbHost = true;
  CHECK(r.nap(kLongNap) == End::Awake);
  CHECK(board.lightSleeps == 0 && board.displayOn);
}

TEST("app: status names the version, and repeats the USB rule while USB is connected") {
  Rig r;
  r.boot();
  r.type("status");
  CHECK(board.said("Nudgling " NUDGLING_VERSION));
  CHECK(!board.said("battery power OFF"));
  board.usbHost = true;
  r.type("status");
  CHECK(board.said("keep the battery power OFF"));
}

TEST("app: movement while falling asleep counts as movement") {
  Rig r;
  r.boot();
  board.selfTriggers = true;  // INT1 is already high when the chip tries to sleep
  board.lightSleepStart = ESP_ERR_INVALID_STATE;
  CHECK(r.nap(2500) == End::Awake);
  CHECK(!board.said("cannot sleep"));
  CHECK(r.mood() == Mood::Reacting);
}

TEST("app: movement counts even if the timer fires at the same moment") {
  Rig r;
  r.boot();
  board.movesInMs = 1000;
  board.timerHidesPin = true;
  CHECK(r.nap(2500) == End::Awake);
  CHECK(r.mood() == Mood::Reacting);
}

TEST("app: a refusal is not mistaken for the previous wake-up") {
  Rig r;
  r.boot();
  board.movesInMs = 1000;
  r.nap(2500);  // woken by movement
  r.run(5000);
  board.lightSleepStart = ESP_ERR_INVALID_STATE;
  CHECK(r.nap(5000) == End::Awake);
  CHECK(board.said("the chip refused to sleep"));
  CHECK(r.mood() == Mood::Asleep);
}

TEST("app: by default it does not sleep until the wake test has passed") {
  Rig r;
  r.cfg.requireWakeTest = true;
  r.boot();
  CHECK(board.said("sleep is off until you run: waketest"));
  CHECK(r.nap(kLongNap) == End::Awake);
  CHECK(board.lightSleeps == 0);
  CHECK(!board.displayOn && r.app->powerMode() == PowerMode::ScreenOff);
  r.type("event tap");
  r.run(200);
  CHECK(board.displayOn);
}

TEST("app: a passed wake test unlocks sleep, and is remembered") {
  Rig r;
  r.cfg.requireWakeTest = true;
  r.boot();
  board.movesInMs = 3000;
  CHECK(r.type("waketest") == End::Deep);
  CHECK(r.timerUs == 30000000ULL);  // the test can never leave the pet stuck
  CHECK(!r.app->sleepPermit().deepSleep);
  r.boot(ESP_SLEEP_WAKEUP_GPIO);
  CHECK(board.said("deep sleep passed"));
  CHECK(r.app->sleepPermit().lightSleep && r.app->sleepPermit().deepSleep);
  r.boot();  // power switched off and on
  CHECK(r.app->sleepPermit().lightSleep && r.app->sleepPermit().deepSleep);
  r.cfg.pinMotionInt = 4;  // rewired: the old result means nothing
  r.boot();
  CHECK(!r.app->sleepPermit().lightSleep);
}

TEST("app: failed wake tests") {
  Rig r;
  r.cfg.requireWakeTest = true;
  r.boot();
  CHECK(r.type("waketest") == End::Awake);  // nobody moved it
  CHECK(board.said("wake test FAILED"));
  CHECK(!r.app->sleepPermit().lightSleep);

  board.selfTriggers = true;  // wakes at once by itself: too sensitive to be useful
  board.movesInMs = 0;
  CHECK(r.type("waketest") == End::Awake);
  CHECK(board.said("raise wakeG"));
  CHECK(!r.app->sleepPermit().lightSleep);

  board.selfTriggers = false;
  board.movesInMs = 3000;
  CHECK(r.type("waketest") == End::Deep);
  r.boot(ESP_SLEEP_WAKEUP_TIMER);  // light sleep worked, deep sleep did not
  CHECK(board.said("FAILED, using light sleep only"));
  CHECK(r.app->sleepPermit().lightSleep && !r.app->sleepPermit().deepSleep);
}

TEST("app: random faults never strand the pet") {
  Rng rng{2026};
  auto maybe = [&](float p) { return rng.range(0.0f, 1.0f) < p; };
  for (int i = 0; i < 1000; ++i) {
    Rig r;
    r.cfg.power.allowDeepSleep = maybe(0.6f);
    r.cfg.power.allowLightSleep = maybe(0.7f);
    r.cfg.pinMotionInt = maybe(0.8f) ? 3 : int8_t(rng.range(-1.0f, 40.0f));
    board.intWireConnected = maybe(0.8f);
    board.intStuckHigh = maybe(0.1f);
    board.dieInWakeMode = maybe(0.1f);
    board.selfTriggers = maybe(0.1f);
    if (maybe(0.1f)) board.gpioWakeEnable = ESP_FAIL;
    if (maybe(0.1f)) board.gpioWakeSource = ESP_FAIL;
    if (maybe(0.1f)) board.timerWake = ESP_FAIL;
    if (maybe(0.1f)) board.deepSleepWake = ESP_FAIL;
    if (maybe(0.1f)) board.lightSleepStart = ESP_ERR_INVALID_STATE;
    if (maybe(0.1f)) board.deepSleepStart = ESP_ERR_INVALID_STATE;
    if (maybe(0.2f)) board.oddWakeCause = int(rng.range(0.0f, 8.0f));
    r.cfg.power.displayOffAfterMs = 300;
    r.cfg.power.deepSleepAfterMs = 2000;
    r.boot();
    // Awake is fine. Light sleep without end is fine only if a movement really would end it.
    const End end = r.nap(5000);
    const bool wakeable = board.intWireConnected && !board.intStuckHigh && !board.dieInWakeMode;
    if (end == End::Deep) CHECK(r.cfg.power.allowDeepSleep && r.wakeMask == 1ULL << 3 && wakeable);
    if (end == End::Forever) CHECK(!r.cfg.power.allowDeepSleep && wakeable && board.gpioArmed && board.gpioSource);
  }
}

TEST("app: the battery must be low three times in a row, and the pin must be able to measure") {
  Rig r;
  r.cfg.pinBatterySense = 0;
  r.boot();
  board.adcMilliVolts = 1600;  // 3.2 V behind the divider
  r.run(35000);
  CHECK(!board.said("battery empty"));
  r.run(30000);
  CHECK(board.said("battery empty"));
  r.cfg.pinBatterySense = 5;
  r.boot();
  CHECK(board.said("cannot measure the battery"));
  CHECK(r.app->batteryMillivolts() == 0);
}
