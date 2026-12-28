# What is verified, and what is not

Version 0.1.0 was developed without hardware. This page keeps the difference clear.

## Verified on a computer

| What | How | Run it |
|---|---|---|
| Eyes, motion logic, behaviour, power decisions | 62 unit tests with address and undefined-behaviour sanitizers. The input is synthetic. | `./build/tests/nudgling_tests` |
| The tests themselves | Broken on purpose in 14 places. 12 were caught, one gap got a new test, and one change turned out to have no effect. | by hand |
| Firmware and all examples compile without warnings | ESP32-C3, Arduino core 3.3.5 | `pio run -e pet`, and so on |
| Firmware boots, survives missing parts, obeys the console | Real binary in Espressif's QEMU | `python scripts/qemu_smoke_test.py <qemu>` |
| Simulator page | 37 checks in Chrome, from 360 to 1920 pixels wide | `python tests/simulator/test_page.py` |
| Simulator and firmware core draw the same frames | Pixel comparison | `node --test tests/simulator/*.mjs` |
| Schematics match the connection table | Netlist read back from KiCad | `python hardware/make_schematics.py` |
| Wiring table matches the firmware's pins, links work, tables are current | Script | `python scripts/check_docs.py` |
| Enclosure parts do not collide, the sled slides out, meshes are closed, no supports needed | 94 CAD checks | `python enclosure/cad/build.py` |

## Not verified

| What | Risk | How to check |
|---|---|---|
| The display and LIS3DH drivers on real chips | Medium. Written from the datasheets. | Build guide, steps 5 and 6 |
| Automatic SSD1306 or SH1106 detection | Medium. Not documented by the makers. | Step 5. You can set it by hand. |
| Tap, shake, lift and wake thresholds | **High.** Chosen without recordings. | Steps 6, 7 and 10 |
| Waking from light and deep sleep | Medium | Step 10 |
| Both power circuits | Medium | Step 9, with a meter |
| Battery life | Medium. Calculated only. | [Battery estimate](../hardware/power-budget.md) |
| Whether your modules fit | **High.** Module sizes vary. | [Measure first](../enclosure/README.md#measure-before-you-print) |
| Print quality and tolerances | Medium | Print the carrier first |

QEMU has no I2C devices, so it cannot test the drivers. The simulator's movements are invented. A pass in either says nothing about real hardware.

When someone verifies an item, it moves to the first table with their name and parts.
