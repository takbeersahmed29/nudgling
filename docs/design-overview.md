# Engineering overview

A short account of what was designed, why, and what remains open.

## Goal

A small desk companion that seems alive, that a beginner can build for about $40, and that others can reuse in parts.

| Requirement | Target | Status |
|---|---|---|
| Reacts to touch and movement | Six gestures | Works on synthetic signals |
| Smooth eyes | 30 fps or more | 40 fps set. A full frame takes 26 ms on the bus, by calculation. |
| Runs on a battery | A week of normal desk use | 15 days estimated, not measured |
| Wakes when moved | From deep sleep | Implemented, not tested |
| Printable without supports | 0.4 mm nozzle | Digital overhang check passes |
| Fits in a hand | Under 60 mm | 54 x 49 x 53 mm |
| Developed without hardware | Same code everywhere | Done |

## Decisions

**Portable core.** The behaviour could have been written directly against Arduino libraries, which is quicker. Keeping it free of hardware code cost some structure, but it made unit tests and an exact browser simulator possible before any part was connected.

**Own eye engine.** RoboEyes is mature, but it is GPL-3.0, and it draws through Adafruit GFX. A new engine allowed an MIT license, asymmetric eyes defined as data, and a WebAssembly build. The cost is that it is new and unproven.

**Own small drivers.** The display driver handles both common controllers and sends only what changed. That matters because the I2C bus, not the CPU, limits the frame rate. The LIS3DH driver exposes exactly the click and wake features needed. The result has no library dependencies to break.

**Hardware tap detection.** A tap lasts a few milliseconds and would fall between 100 Hz samples. The sensor's own click engine runs at 400 Hz.

**Switch after the regulator.** Moving it prevented back-feeding while programming. [Details](../hardware/README.md#design-notes).

**Two power designs.** The TPS63900 suits the sleep current, but its breakout is hard to buy, and its 400 mA is below Espressif's guidance for radio use. The diode version is cheaper and more forgiving, but it leaves some of the battery unused.

**Boards in slots.** Slots with a constant cross-section print without supports, avoid screws above the battery, and accept boards without mounting holes. A keeper bar takes the push of a USB plug.

## What the checks caught

- The first enclosure put the ESP32 and the regulator in the same space. The body became 4 mm wider.
- The first shell needed about 300 mm² of support material. A sloped foot and corner bosses removed it.
- The screw holes broke through the plate's rounded corners.
- The battery could slide forward. It now has a stop.
- The engraved labels used an installed font, so the part differed between computers. GitHub's check failed, and the labels became drawn icons.
- In the emulator, a missing sensor filled the log with driver errors. The firmware now asks politely first.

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

[ESP32-C3 datasheet](https://documentation.espressif.com/esp32-c3_datasheet_en.html) · [ESP32-C3 hardware design guidelines](https://documentation.espressif.com/esp-hardware-design-guidelines/en/latest/esp32c3/index.html) · [ESP-IDF sleep modes](https://docs.espressif.com/projects/esp-idf/en/v5.0.3/esp32c3/api-reference/system/sleep_modes.html) · [LIS3DH](https://www.st.com/en/mems-and-sensors/lis3dh.html) · [TPS63900](https://www.ti.com/product/TPS63900) · [BQ25185](https://www.ti.com/product/BQ25185) · [Adafruit 6091 guide](https://learn.adafruit.com/adafruit-bq25185-usb-dc-solar-lithium-ion-polymer-charger) and [board files](https://github.com/adafruit/Adafruit-bq25185-Charger-Breakout-PCB)
