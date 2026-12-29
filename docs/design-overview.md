# Engineering overview

A short account of what was designed, why, and what remains open.

## Goal

A small desk companion that seems alive, that a beginner can build for about $45, and that others can reuse in parts.

| Requirement | Target | Status |
|---|---|---|
| Reacts to touch and movement | Six gestures | Works on synthetic signals |
| Smooth eyes | 30 fps or more | 40 fps set. A full frame takes 26 ms on the bus, by calculation. |
| Runs on a battery | A week of normal desk use | Not met on paper: 6 days in the typical case, 50 hours in the pessimistic one. [Estimate](../hardware/power-budget.md). |
| Wakes when moved | From deep sleep | Implemented and tested against a simulated board, not on hardware. Locked until each builder has tested it. |
| Printable without supports | 0.4 mm nozzle | PrusaSlicer finds no need for them. Not printed. |
| Fits in a hand | Under 60 mm | 54 x 49 x 53 mm |
| Developed without hardware | Same code everywhere | Done |

## Decisions

**Portable core.** The behaviour could have been written directly against Arduino libraries, which is quicker. Keeping it free of hardware code cost some structure, but it made unit tests and an exact browser simulator possible before any part was connected.

**Own eye engine.** RoboEyes is mature, but it is GPL-3.0, and it draws through Adafruit GFX. A new engine allowed an MIT license, asymmetric eyes defined as data, and a WebAssembly build. The cost is that it is new and unproven.

**Own small drivers.** The display driver handles both common controllers and sends only what changed. That matters because the I2C bus, not the CPU, limits the frame rate. The LIS3DH driver exposes exactly the click and wake features needed. The result has no library dependencies to break.

**Hardware tap detection.** A tap lasts a few milliseconds and would fall between 100 Hz samples. The sensor's own click engine runs at 400 Hz.

**5 V booster instead of a 3.3 V regulator.** Feeding the SuperMini's 5V pin costs battery life, because the voltage is converted twice. But then there is only one source of 3.3 V, and a diode is meant to keep USB out of the battery side. It does **not** isolate the other direction: with the battery power on, the pet can feed the USB port it is plugged into. No version of the design solves that in hardware yet, so all of them still rely on the builder to switch off first. [Details](../hardware/README.md#power-in-detail).

**Sleep has to be earned.** Sleeping is the one thing that can make the pet look dead. So the firmware checks the INT1 wire electrically before every sleep, refuses if anything cannot be confirmed, and stays out of hardware sleep until the builder has shown once that moving the pet wakes it.

**Boards in slots.** Slots with a constant cross-section print without supports, avoid screws above the battery, and accept boards without mounting holes. A keeper bar takes the push of a USB plug.

## What the checks caught

- The first enclosure put the ESP32 and the regulator in the same space. The body became 4 mm wider.
- The first shell needed about 300 mm² of support material. A sloped foot and corner bosses removed it.
- The screw holes broke through the plate's rounded corners.
- The battery could slide forward. It now has a stop.
- The engraved labels used an installed font, so the part differed between computers. GitHub's check failed, and the labels became drawn icons.
- A slicer still wanted supports under four 45 degree surfaces that the geometry check had accepted. They are steeper now.
- In the emulator, a missing sensor filled the log with driver errors. The firmware now asks politely first.

## What an outside review caught

An independent audit of the first version compiled and tested it, and still found real problems. All were reproduced before they were fixed, and each has a regression test.

- After an unexpected wake-up, the firmware went to deep sleep even when that was forbidden. With a loose INT1 wire, it could sleep with nothing able to wake it.
- A second tap could erase the first if samples arrived late.
- In the simulator, the phone's motion sensor switched itself back on. Fixing it uncovered another fault: on newer Android browsers, up and down were swapped.
- The power design was weaker than its description. The simple version loses voltage in two diodes, not one, and leaves the ESP32's range earlier than stated.
- The guide said that a powered USB port could be connected at any time. A closer calculation showed that a weak port could be fed by the pet. The rule is now the same for every port: battery power off first.
- The battery estimate gave single, hopeful numbers. The documentation check could pass without checking anything.

## Limits

No physical unit, no recordings, no measured current. Module dimensions come partly from listings. See [testing](testing.md).

## Prior work

Projects reviewed in December 2026. Please open an issue if something here is wrong or out of date.

| Project | Strength | Difference |
|---|---|---|
| [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes) | Mature, popular eye library with moods and animations | GPL-3.0. Eyes only, which is its purpose. |
| [esp32-eyes](https://github.com/playfultechnology/esp32-eyes) | Rich emotions, after Anki's Cozmo | GPL-3.0. Eyes only. |
| [ESP32 Pet Robot](https://github.com/SukunDev/ESP32-Pet-Robot) | Same idea: C3, OLED, motion, touch and sound, with a Wokwi simulation | Its repository has no enclosure or battery design. |
| [TN-24](https://www.instructables.com/TN-24-V20-Cute-Desktop-Companion-Robot) | Walks, has a printed body and a good tutorial | A different kind of robot |
| [Desk Eyes](https://www.electromaker.io/project/view/desk-eyes-animated-esp32-robot-eyes-no-soldering) | No soldering at all | Does not react to motion |

The idea of telling an SSD1306 from an SH1106 by its status register comes from Larry Bank's [ss_oled](https://github.com/bitbank2/ss_oled). The expressive rounded eyes go back to Anki's Cozmo and Vector. Nudgling copies no code or artwork from any of these.

## Sources

[ESP32-C3 datasheet](https://documentation.espressif.com/esp32-c3_datasheet_en.html) · [ESP32-C3 hardware design guidelines](https://documentation.espressif.com/esp-hardware-design-guidelines/en/latest/esp32c3/index.html) · [ESP-IDF sleep modes](https://docs.espressif.com/projects/esp-idf/en/v5.0.3/esp32c3/api-reference/system/sleep_modes.html) · [LIS3DH](https://www.st.com/en/mems-and-sensors/lis3dh.html) · [TPS61023](https://www.ti.com/product/TPS61023) · [BQ25185](https://www.ti.com/product/BQ25185) · [Adafruit 6091 guide](https://learn.adafruit.com/adafruit-bq25185-usb-dc-solar-lithium-ion-polymer-charger) and [board files](https://github.com/adafruit/Adafruit-bq25185-Charger-Breakout-PCB)
