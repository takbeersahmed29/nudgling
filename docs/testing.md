# What is verified, and what is not

Version 0.1.0-alpha was developed without hardware. **No Nudgling has been built, powered, printed or measured.** This page keeps apart what was *tested by software*, what was *calculated*, and what is only *expected*.

## Tested by software

All of this runs on GitHub for every change, except where noted.

| What | How | Run it |
|---|---|---|
| Eyes, motion logic, behaviour, power decisions | 69 unit tests with address and undefined-behaviour sanitizers. The input is synthetic. | `./build/tests/nudgling_tests` |
| Falling asleep and waking up, including everything that can go wrong | 23 application tests: the real application and drivers on a simulated board that can lose its sensor, its INT1 wire or its wake-up sources, plus 1000 random combinations of faults | `./build/tests/nudgling_app_tests` |
| The tests themselves | The code was broken on purpose in 34 places. 30 were caught, three gaps got new tests, and one change had no effect. | by hand |
| Firmware and all examples compile without warnings | ESP32-C3, Arduino core 3.3.5 | `pio run -e pet`, and so on |
| Firmware boots, survives missing parts, obeys the console | Real binary in Espressif's QEMU | `python scripts/qemu_smoke_test.py <qemu>` |
| Simulator page | 63 checks in Chrome, at 30 to 240 frames per second, from 360 to 1920 pixels wide, and on emulated Android and Apple phones | `python tests/simulator/test_page.py` |
| Simulator and firmware core draw the same frames | Pixel comparison. Fails if one side is missing. | `node --test tests/simulator/*.mjs` |
| Both circuits follow the electrical rules: connections, voltages, ratings | Script, using datasheet values. It is not a test of isolation. | `python hardware/check_design.py` |
| Schematics match the connection table | Netlist read back from KiCad | `python hardware/make_schematics.py --check` |
| Wiring table matches the firmware's pins, links work, tables and prices are current | Script, which has its own tests | `python scripts/check_docs.py` |
| Enclosure parts do not collide, boards are held, wires have room, the sled slides out, meshes are closed | 112 CAD checks | `python enclosure/cad/build.py` |
| Every part can be sliced without supports | [PrusaSlicer](../enclosure/slicer-report.md) | `python enclosure/cad/slice_check.py` |

## Calculated

| What | From |
|---|---|
| [Battery life and supply voltage](../hardware/power-budget.md) | Datasheets, published measurements and assumptions, in three cases |
| [Current into a USB port](../hardware/README.md#before-you-connect-usb-to-the-esp32) if the battery power is left on | The same three cases |
| Time to draw a frame (26 ms) | I2C clock and number of bytes |
| Weight, balance, print time | CAD volumes, slicer |

## Not verified

| What | Risk | How to check |
|---|---|---|
| The display and LIS3DH drivers on real chips | Medium. Written from the datasheets. | Build guide, steps 5 and 6 |
| Automatic SSD1306 or SH1106 detection | Medium. Not documented by the makers. | Step 5. You can set it by hand. |
| Tap, shake, lift and wake thresholds | **High.** Chosen without recordings. | Steps 6, 7 and 10 |
| Waking from light and deep sleep | Medium. The simulated board is only as good as our reading of the datasheets. | The [wake test](build-guide.md#10-unlock-sleep), which the firmware insists on |
| Testing the INT1 wire by changing the sensor's polarity | Medium. If a real LIS3DH behaves differently, the pet never sleeps. | The same test |
| Both power circuits, above all start-up, current peaks and heat | Medium | Step 9, with a meter |
| Isolation between the battery side and the ESP32's USB socket | **High. Known to be missing in one direction.** The diode should stop USB from reaching the battery side. Nothing stops the battery side from reaching the USB socket. | Battery power off before USB, [always](../hardware/README.md#before-you-connect-usb-to-the-esp32). [Checklist, part E](validation-checklist.md#e-usb-isolation) |
| Differences between SuperMini clones | Medium | Step 4 |
| Battery life | **High.** The cases differ by a factor of five and more. | A current meter |
| Whether your modules fit | **High.** Module sizes vary. | [Fit tests](../enclosure/README.md#test-the-fit-first) |
| Printing without supports, tolerances | Medium | The same prints |

QEMU has no I2C devices, so it cannot test the drivers. The simulator's movements are invented. A pass in either says nothing about real hardware. Nor is anything here a safety or compliance certificate.

To help, follow the [validation checklist](validation-checklist.md). When someone verifies an item, it moves to a new table with their name and parts.
