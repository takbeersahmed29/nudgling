// Everything you are likely to change is in this file.
// The defaults match docs/build-guide.md and hardware/README.md.
//
// Uploading to a pet that has a battery?
// Switch the battery power OFF before you connect USB to the ESP32,
// and keep it off until USB is unplugged.
#pragma once
#include <Nudgling.h>

inline nudgling::AppConfig nudglingConfig() {
  using namespace nudgling;
  AppConfig c;

  // ---- Wiring -------------------------------------------------------------------------
  c.pinSda = 6;
  c.pinScl = 7;
  c.pinMotionInt = 3;      // LIS3DH INT1. Must be GPIO0..5 to wake from deep sleep.
  c.pinBatterySense = -1;  // set to 0 if you built the optional battery divider

  // ---- Display ------------------------------------------------------------------------
  c.display.address = 0x3C;
  // If the picture is shifted by 2 pixels with noise at one edge, set SSD1306 or SH1106.
  c.display.controller = OledController::Auto;
  c.display.rotate180 = false;

  // ---- Sensor mounting ----------------------------------------------------------------
  // Which sensor axis points right / up / at you: 1 = X, 2 = Y, 3 = Z, minus = reversed.
  // These values suit the enclosure: board behind the display, Y arrow up, chip facing the back.
  // Type "stream" in the serial monitor to check. Standing still, y should read about +1.
  // On a breadboard with the chip facing you and the Y arrow up, use 1, 2, 3.
  c.mounting.right = -1;
  c.mounting.up = 2;
  c.mounting.towardsUser = -3;
  c.mounting.faceLeanDeg = 8;  // the enclosure tips the face back by 8 degrees
  c.tapG = 1.1f;               // lower = more sensitive
  c.wakeG = 0.10f;             // lower = wakes more easily

  // ---- Looks --------------------------------------------------------------------------
  c.eyes.width = 36;
  c.eyes.height = 36;
  c.eyes.spacing = 12;
  c.eyes.radius = 9;
  c.eyes.speed = 1.0f;

  // ---- Character ----------------------------------------------------------------------
  c.personality = personalities::sunny();  // sunny, grumpy, shy or zoomy
  c.personality.drowsyAfterMs = 60 * 1000;
  c.personality.sleepAfterMs = 90 * 1000;

  // ---- Motion -------------------------------------------------------------------------
  c.motion.shakeG = 0.75f;  // lower = easier to make dizzy
  c.motion.pickupTiltDeg = 14;

  // ---- Power --------------------------------------------------------------------------
  c.power.displayOffAfterMs = 25 * 1000;      // after falling asleep
  c.power.deepSleepAfterMs = 10 * 60 * 1000;  // after falling asleep
  c.stayAwakeOnUsb = true;                    // keeps the serial port alive during development
  // The pet does not really sleep until you have typed "waketest" and it has woken up when you
  // moved it. Until then only the screen switches off. Leave this on unless you know why not.
  c.requireWakeTest = true;
  return c;
}
