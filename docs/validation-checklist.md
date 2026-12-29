# Physical validation checklist

Nudgling has only been tested on computers. This page lists what a first builder should measure, in an order that catches problems before they cost anything. Allow an evening for A to D. Part E is only for people who know what they are doing. Copy your results into a [build report](https://github.com/takbeersahmed29/nudgling/issues/new/choose), including what failed.

**Stop at the first result outside its range,** and unplug the battery and the charger's USB cable.

> [!CAUTION]
> **Switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged.** Every measurement on battery is made with no USB cable in the ESP32. [Why](../hardware/README.md#before-you-connect-usb-to-the-esp32).

## A. Parts, with calipers

| Measure | Design assumes | Yours |
|---|---:|---|
| OLED board, width x height | 27.3 x 27.8 mm (0.96") or 35.4 x 33.5 mm (1.3") | |
| Lit area, top edge to top of the board | see [drawing](../enclosure/drawings/measure.svg) | |
| SuperMini, width x length x board thickness | 18.0 x 22.5 x 1.2 mm | |
| Header plastic under the SuperMini | 2.5 mm, pins cut flush | |
| MiniBoost, width x length | 11.4 x 17.8 mm | |
| Charger, width x length | 31.75 x 25.4 mm | |
| Cell, at its thickest point | 5.0 mm, at most 5.5 mm | |
| Switch body | 8.5 x 3.7 x 3.5 mm | |

## B. Fit tests

Print the [five coupons](../enclosure/README.md#test-the-fit-first) without supports.

- [ ] Display drops into its frame without force, and moves less than 0.5 mm
- [ ] Charger and SuperMini slide in by hand and do not rattle. Both USB plugs go in **all the way**
- [ ] MiniBoost slides in and stops with its holes at the open end
- [ ] Switch sits in its pocket, and its lever moves freely
- [ ] An M2 screw holds in one of the four pilot holes: which? (1.6, 1.7, 1.8 or 1.9 mm, counted by the notches)
- [ ] No supports were needed. If the printer struggled, note where

## C. Power, without the ESP32

| Measure | Expect | Yours |
|---|---:|---|
| Battery, polarity checked | +3.0 to 4.2 V | |
| LOAD on battery | within 0.05 V of the battery | |
| LOAD with USB in the charger | 4.4 to 4.6 V | |
| MiniBoost 5V, switched on | 4.8 to 5.3 V | |
| MiniBoost 5V, switched off | below 0.1 V | |
| Battery current, switched off | below 0.1 mA | |

## D. Power, with everything connected

No USB cable in the ESP32.

| Measure | Expect | Yours |
|---|---:|---|
| 5V pin of the ESP32, on battery | 3.9 to 4.6 V (boost) | |
| 3.3 pin, awake | 3.2 to 3.4 V | |
| 3.3 pin, lowest value at switch-on and during a shake. Needs an oscilloscope | above 3.0 V | |
| Battery current, awake | 45 mA (boost), 29 mA (simple) | |
| Same, light sleep and deep sleep | 1.4 and 1.2 mA with the red LED (boost) | |
| 5V pin of the ESP32, switched off | below 0.1 V | |

- [ ] Restarts: none in ten switch-ons, with a full battery and with one near 3.5 V

## E. USB isolation

Skip this unless you are used to power electronics. **Never use a computer for it.** These results decide what has to change before the USB rule can be lifted. They cannot lift it for the present design, because row 3 describes a path that is there by design.

| | Setup | Measure | Expect | Yours |
|---:|---|---|---:|---|
| 1 | Switch **off**, 5 V phone charger in the ESP32 | Voltage at the diode's end without the stripe | below 0.5 V | |
| 2 | Same | Voltage at LOAD, battery and charger cable unplugged | below 0.1 V | |
| 3 | Switch **on**, nothing in the ESP32's USB socket | Voltage on the 5V pin, which is what a port would see | 3.9 to 4.6 V awake, up to 4.9 V asleep | |
| 4 | Switch **on**, a source that can also take in current, held at 5.0, 4.75 and 4.4 V, on the 5V pin through a current meter. Limit 300 mA | Current from the pet into the source | [calculated](../hardware/README.md#before-you-connect-usb-to-the-esp32) | |

After a hardware change that blocks this direction, row 3 must read below 0.1 V **at the USB socket** with the pet on, and row 4 must show no current.

## F. Behaviour

- [ ] Tap, double tap, shake, lift and tilt: 9 out of 10 are recognised
- [ ] No events in ten minutes of typing on the same desk
- [ ] `waketest` passes twice in a row
- [ ] After a night asleep it wakes at the first lift

## G. First charge. Stay with it

- [ ] Charging current is about 250 mA
- [ ] Charger, booster and cell can all be touched comfortably after 30 minutes. With a thermometer: cell below 45 °C
- [ ] It finishes within 4 hours, and the cell then reads 4.15 to 4.2 V
- [ ] The cell is as flat as before
