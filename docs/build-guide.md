# Build guide

From a pile of parts to a finished pet, in small steps that you can check. No experience with ESP32 boards is assumed. Allow an afternoon, plus printing time.

> [!WARNING]
> **You would be one of the first.** This guide was written from datasheets, code and CAD, without a finished unit. Steps marked 🖥️ were verified on a computer. Steps marked 🔧 have not been tried on hardware. Please report what happens in a [build report](https://github.com/takbeersahmed29/nudgling/issues/new/choose).

**Contents:** [1 Parts](#1-gather-parts-and-tools) · [2 Which version](#2-choose-a-power-version) · [3 Computer](#3-set-up-your-computer) · [4 First upload](#4-test-the-esp32) · [5 Display](#5-connect-the-display) · [6 Sensor](#6-connect-the-motion-sensor) · [7 Whole pet](#7-run-the-whole-pet-on-usb) · [8 Charger](#8-prepare-the-charger) · [9 Power](#9-add-battery-power) · [10 Sleep](#10-unlock-sleep) · [11 Print](#11-print-the-enclosure) · [12 Assemble](#12-assemble-it) · [13 Final check](#13-final-check)

## 1. Gather parts and tools

The [parts list](../hardware/bom.md) has prices, shops and alternatives. Expect about $29 to $43 for the electronics of the boost version. You also need a soldering iron, a **multimeter** and a USB-C cable that carries data. A breadboard and jumper wires make steps 4 to 7 much easier.

## 2. Choose a power version

Choose the **boost** version. It adds one $4 board, and its supply stays steady until the battery is empty. The **simple** version leaves that board out. It is fine for a quick test on the bench, but its supply sags as the battery drains, which can cause random restarts. [Comparison and diagrams](../hardware/README.md).

Steps 3 to 7 are the same for both and run from USB alone. **Do not connect a battery before step 8.**

## 3. Set up your computer

### Arduino IDE

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software).
2. In *Tools > Board > Boards Manager*, install **esp32 by Espressif Systems**, version 3.3 or newer.
3. Download this repository with *Code > Download ZIP*. In the IDE, choose *Sketch > Include Library > Add .ZIP Library* and pick that file.
4. Under *Tools*, set:

| Setting | Value |
|---|---|
| Board | ESP32C3 Dev Module |
| USB CDC On Boot | **Enabled** |
| CPU Frequency | 160 MHz (the sketch lowers it) |
| Flash Size | 4MB |
| Port | The one that appears when you plug the board in |

"USB CDC On Boot" matters. Without it, the serial monitor stays empty.

### PlatformIO

Install [PlatformIO](https://platformio.org/install) and clone the repository. `platformio.ini` already has the right settings and pinned versions. 🖥️

| Example | Build and upload with |
|---|---|
| BasicEyes | `pio run -e basic_eyes -t upload` |
| MotionDetection | `pio run -e motion_detection -t upload` |
| PowerManagement | `pio run -e power_management -t upload` |
| NudglingPet | `pio run -e pet -t upload` |

Watch the output with `pio device monitor`.

## 4. Test the ESP32

Plug in the SuperMini by itself and upload **NudglingPet** (*File > Examples > Nudgling > NudglingPet*). Open the serial monitor at 115200 baud.

While it is plugged in, measure from **5V** to **G** and write it down. About 5.0 V or more is the usual board. About 4.7 V is a variant that also works. [Why it matters](../hardware/README.md#what-is-on-the-supermini).

**✅ Checkpoint** 🖥️ You should see this, because nothing is connected yet:

```text
[     193] no display at 0x3C, check SDA/SCL/power
[     294] no LIS3DH at 0x18 or 0x19, running without motion
```

Type `event shake` and press Enter. It answers `shake -> dizzy`. The pet is already running; it just has no face.

*Upload fails?* Hold **BOOT**, tap **RESET**, release **BOOT**, and upload again.

## 5. Connect the display

Unplug USB. Connect four wires:

| Display | ESP32-C3 |
|---|---|
| GND | G |
| VCC | **3.3** |
| SCL | 7 |
| SDA | 6 |

Read the labels on your display. On some modules, GND and VCC are swapped.

Upload **BasicEyes**.

**✅ Checkpoint** 🔧 The eyes step through all 13 expressions and the serial monitor prints their names.

*Picture shifted, with a noisy stripe at one edge?* The display type was guessed wrong. Most 0.96" displays use an SSD1306 and most 1.3" displays an SH1106. Set `controller` to match. [More display problems](troubleshooting.md#display).

## 6. Connect the motion sensor

Unplug USB. The sensor shares the display's wires:

| LIS3DH | ESP32-C3 |
|---|---|
| VCC or VIN | 3.3 |
| GND | G |
| SCL | 7 |
| SDA | 6 |
| INT1 | 3 |

Upload **MotionDetection**.

**✅ Checkpoint** 🔧 One line per second. With the sensor upright, one axis reads about +1.00 and the others about 0. Tap it, shake it and lift it. The monitor prints `tap`, `shake` and `pick up`.

Note which axis points up, right and towards you. You need it in the next step.

## 7. Run the whole pet on USB

Open **NudglingPet** again and look at `config.h`. On a breadboard, with the chip facing you and the Y arrow up, use:

```cpp
c.mounting.right = 1;
c.mounting.up = 2;
c.mounting.towardsUser = 3;
c.mounting.faceLeanDeg = 0;
```

The values already in the file are for the finished enclosure, so put them back in step 12.

**✅ Checkpoint** 🔧 Tilt the sensor to the right and the eyes roll to the right. Tap: curious. Shake: dizzy. Turn it upside down: scared.

Too sensitive, or not enough? See [tuning](customization.md#tune-the-motion).

## 8. Prepare the charger

The Adafruit 6091 charges at 500 mA by default. That is too fast for a 500 mAh cell. With **no battery and no USB** connected:

1. Cut the small **IS** trace on the front.
2. Solder the **250 mA** jumper on the back.

**✅ Checkpoint** 🔧 With the multimeter set to continuity, the IS jumper is open and the 250 mA jumper is closed. Compare with [Adafruit's guide](https://learn.adafruit.com/adafruit-bq25185-usb-dc-solar-lithium-ion-polymer-charger).

## 9. Add battery power

> [!CAUTION]
> **Check the battery's polarity with a multimeter before you plug it in.** Red to the positive contact, black to the negative one: the meter must show about +3.7 V. The positive contact must meet the side marked **+** on the charger. If it does not, stop. Have the plug rewired by someone who has done it before, or buy a battery made for Adafruit boards. Never let the two battery wires touch.

Plug the battery into **BATT**. Do not connect LOAD yet.

**✅ Checkpoint** 🔧 LOAD measures 3.0 to 4.2 V. With USB in the charger, it rises to about 4.5 V and the orange charge light comes on.

Unplug the battery and the charger's USB cable while you solder the rest.

> [!CAUTION]
> **From here on, one rule: switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged.** It applies to every port, whether the computer is on or off. Until your switch is wired and tested, unplug the battery *and* the charger's USB cable instead. [Why](../hardware/README.md#before-you-connect-usb-to-the-esp32).

Use 26 AWG wire for everything that carries power, and heat-shrink tubing around the diode and its joints.

### Boost version

On the MiniBoost, the four holes are in one row. Read the labels, not the diagram's positions.

1. Connect LOAD+ to **VIN** and LOAD− to **GND**. Leave the 5V hole open.
2. **✅ Checkpoint** 🔧 With the battery in, 5V to GND measures 4.8 to 5.3 V. Now touch **EN** to GND: it drops to nearly 0 V within a few seconds. If it does not, stop: the switch would not isolate anything. Unplug the battery.
3. Connect **EN** to the middle pin of the switch, and one outer pin of the switch to GND. The third pin stays free. The pet is **off** when the switch connects EN to GND.
4. Connect the MiniBoost's 5V → **1N4001 to 1N4007** diode → **5V** pin of the ESP32. The **stripe** points to the ESP32. Not a Schottky: [why](../hardware/README.md#why-these-diodes).
5. Connect GND to **G**. Solder the capacitor between 3.3 and G, close to the display's wires.
6. **✅ Checkpoint** 🔧 With **no USB cable in the ESP32**, plug in the battery and switch on. The ESP32's 5V pin measures 3.9 to 4.6 V, and its 3.3 pin 3.2 to 3.4 V. The eyes appear. Switch off: the 5V pin falls below 0.1 V.

### Simple version

LOAD+ → switch → **1N5817** diode → **5V** pin of the ESP32. The **stripe** points to the ESP32. LOAD− → G. Solder the capacitor between 3.3 and G.

**✅ Checkpoint** 🔧 With **no USB cable in the ESP32**, a full battery and the switch on, the 5V pin reads about 0.3 V less than LOAD, and the 3.3 pin 3.2 to 3.4 V. Switch off: the 5V pin falls below 0.1 V. Recharge when it starts to restart by itself.

### Both versions

Mark which switch position is off, now that you have measured it. Then get used to this order:

| To | Do |
|---|---|
| Upload or use the console | **Switch off.** Plug USB into the ESP32. The pet runs from USB. |
| Go back to battery | Unplug USB from the ESP32. **Then** switch on. |
| Charge | Plug USB into the *charger*. The switch may be on or off. |

A dark screen does not mean off, because the pet may be asleep. Go by the switch.

## 10. Unlock sleep

A new pet does not really sleep. It only switches its screen off, because a pet that cannot wake up again looks broken. Prove once that yours wakes up:

1. **Battery power off**, then connect USB. The pet runs from USB during the test. Open the serial monitor and type `waketest`.
2. Put the pet down. When the screen goes dark, count to three and pick it up.
3. It does this twice, first for light sleep and then for deep sleep. The serial monitor may disconnect in between.
4. Type `status`. It should say `light sleep passed, deep sleep passed`.

The result is stored and survives new uploads. If a part fails, the pet comes back by itself after 30 seconds and says why.

| It says | Try |
|---|---|
| `no signal from INT1` | Check the wire from INT1 to GPIO3 |
| `woken by the timer` | Pick it up more firmly, or lower `wakeG` |
| `it woke by itself` | Raise `wakeG` a little, and put it on a steadier table |

Now unplug USB, because the pet stays awake while a computer is connected. Switch the battery power on, and leave it alone.

| After | It should |
|---|---|
| 1 minute | Look sleepy and dim |
| 1½ minutes | Close its eyes and snore |
| 2 minutes | Turn the screen off (light sleep) |
| About 12 minutes | Enter deep sleep (you see no difference) |

**✅ Checkpoint** 🔧 Move it after 3 minutes, and again after 15. It wakes up both times.

## 11. Print the enclosure

**Measure your parts first**, then print the [fit tests](../enclosure/README.md#test-the-fit-first). They take less than two hours and show whether your modules fit. After that, print the five files listed in the [enclosure guide](../enclosure/README.md#files-to-print).

## 12. Assemble it

Follow the [assembly steps](../enclosure/README.md#assembly). Then restore the enclosure values in `config.h`:

```cpp
c.mounting.right = -1;
c.mounting.up = 2;
c.mounting.towardsUser = -3;
c.mounting.faceLeanDeg = 8;
```

**Battery power off**, connect USB to the port marked **>_**, and upload. Unplug USB before you switch on again.

## 13. Final check

- [ ] Standing on the desk, its eyes are level. Type `stream` in the console (battery power off, USB in): `y` is about +1, `x` and `z` about 0.
- [ ] Tap, double tap, shake, lift, tilt and turn it over. Each gives a different reaction.
- [ ] It charges through the port marked with a **lightning bolt**, and nothing gets hot. Stay with it for the first full charge.
- [ ] It falls asleep and wakes up on battery, with no USB cable in the ESP32.
- [ ] The off position of the switch is marked, and everyone who uses the pet knows the USB rule.

Building one of the first? The [validation checklist](validation-checklist.md) lists the measurements that would help everyone.

Now [make it yours](customization.md), and please [show us](https://github.com/takbeersahmed29/nudgling/issues/new/choose).

Something wrong? [Troubleshooting](troubleshooting.md).
