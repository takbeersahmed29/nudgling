# Changelog

This project follows [Semantic Versioning](https://semver.org). Before 1.0, minor versions may change the API.

## 0.1.0-alpha (unreleased)

First version. Developed and tested without physical hardware.

- Eye engine with 13 expressions, blinking, independent gaze and squint
- Motion events: tap, double tap, shake, pick up, put down, tilt, orientation
- Behaviour system with four personalities
- SSD1306 and SH1106 display driver, LIS3DH driver, light and deep sleep
- Complete pet for the ESP32-C3 SuperMini and six smaller examples
- Browser simulator that runs the firmware core, with a face maker that writes C++
- Parametric enclosure in classic and cat styles, for 0.96" and 1.3" displays
- Two power designs with KiCad schematics and wiring diagrams

### Known limitations

- No unit has been built. Tap, shake and wake thresholds are educated guesses.
- Enclosure fit depends on module sizes that vary between sellers.
