# Changelog

This project follows [Semantic Versioning](https://semver.org). Before 1.0, minor versions may change the API.

## 0.1.0-alpha

First version. Developed and tested without physical hardware.

- Eye engine with 13 expressions, blinking, independent gaze and squint
- Motion events: tap, double tap, shake, pick up, put down, tilt, orientation
- Behaviour system with four personalities
- SSD1306 and SH1106 display driver, LIS3DH driver, light and deep sleep
- Complete pet for the ESP32-C3 SuperMini and six smaller examples
- Browser simulator that runs the firmware core, with a face maker that writes C++
- Parametric enclosure in classic and cat styles, for 0.96" and 1.3" displays
- Two power designs with KiCad schematics and wiring diagrams

### Changed after an independent review

- **Sleep:** the firmware only sleeps when it has confirmed that it can wake up. New console command `waketest`, new setting `requireWakeTest`, new mode *Screen off*. `sleepcontrol::lightSleep()` and `deepSleep()` now report what happened.
- **Power:** the TPS63900 design is gone. The reference design now uses an Adafruit MiniBoost.
- **Motion:** a late sample no longer swallows a tap.
- **Simulator:** it runs in real time on every screen. On 120 Hz screens it used to stand still. The phone's motion sensor can be switched off, and is the right way up on Android browsers that ask for permission.
- **Enclosure:** a slot for the MiniBoost, room for soldered headers on the SuperMini, steeper corner bosses, and five fit tests. The outside is unchanged.
- **Battery estimates** now show three cases for both designs, and are shorter than before.
- **Checks:** application tests on a simulated board, electrical rules, KiCad netlists and slicing, all in CI.
- **USB:** one rule for every port, in every guide and on both diagrams. Switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged.

### Known limitations

- Nothing in the hardware stops the battery side from feeding the ESP32's USB socket. [Details](hardware/README.md#before-you-connect-usb-to-the-esp32).
- No unit has been built. Tap, shake and wake thresholds are educated guesses.
- Enclosure fit depends on module sizes that vary between sellers.
