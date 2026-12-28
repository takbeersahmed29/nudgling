# Hardware

> [!WARNING]
> These circuits were designed from datasheets and checked by software. **Nobody has built them yet.** Follow the checkpoints in the [build guide](../docs/build-guide.md), and measure voltages before you connect anything you care about.

## Two ways to power it

| | Regulated (reference design) | Simple |
|---|---|---|
| 3.3 V comes from | TPS63900 buck-boost breakout | The SuperMini's own regulator |
| Extra parts | Regulator breakout, about $9 to $15, sometimes out of stock | One Schottky diode, under $1 |
| Battery used | All of it, down to the charger's cut-off | Until roughly 3.4 to 3.6 V, so most of it |
| USB on the ESP32 | **Only with the power switch off** | Safe in either switch position |
| Can go wrong | Breakout set to 5 V destroys the electronics | Diode fitted backwards: it does not start |
| Choose it for | Longest battery life | **Your first build** |

### Regulated

![Regulated wiring](diagrams/wiring-regulated.svg)

[Schematic (PDF)](schematics/nudgling-regulated.pdf) · [KiCad source](schematics/nudgling-regulated.kicad_sch)

### Simple

![Simple wiring](diagrams/wiring-simple.svg)

[Schematic (PDF)](schematics/nudgling-simple.pdf) · [KiCad source](schematics/nudgling-simple.kicad_sch)

## Pins

| ESP32-C3 pin | Goes to | Why this pin |
|---|---|---|
| GPIO6 | SDA of the display and the sensor | No boot function |
| GPIO7 | SCL of the display and the sensor | No boot function |
| GPIO3 | INT1 of the LIS3DH | Only GPIO0 to GPIO5 can wake the C3 from deep sleep, and GPIO2 is a boot pin |
| GPIO0 | Battery divider (optional) | Analog input |
| GPIO2, 8, 9 | Nothing | Boot (strapping) pins. GPIO8 also drives the blue LED and GPIO9 is the BOOT button |

Many SuperMini examples put I2C on GPIO8 and GPIO9. Nudgling avoids them, because a module that pulls GPIO9 low at power-up starts the chip in download mode.

The display is at address 0x3C and the sensor at 0x18 or 0x19, so they can share the bus. Most modules include pull-up resistors. If neither device is found, check for them; you need about 4.7 kΩ from SDA and from SCL to 3.3 V.

**LIS3DH modules** need CS high for I2C. Most breakouts do this for you. If the sensor is not found, connect CS to 3.3 V.

## Design notes

**The power switch comes after the regulator.** The first plan had it between the charger and the regulator. In that position, plugging USB into the ESP32 with the switch off would push 3.3 V backwards into the output of an unpowered regulator. After the regulator, "off" isolates the ESP32 completely, and leaving the TPS63900 running costs only about 75 nA.

**Never run two 3.3 V sources together.** In the regulated version, USB on the ESP32 starts the SuperMini's own regulator. Switch the pet off first.

**The regulator is sized for a pet without radio.** The TPS63900 delivers up to 400 mA. Espressif recommends a supply of at least 500 mA for the C3, because Wi-Fi transmission peaks at about 335 mA on its own. Nudgling keeps the radio off and should need under 60 mA, but that is an estimate. If you want Wi-Fi, use a stronger regulator, such as a TPS63802 breakout.

**The charger's LOAD output is not 3.3 V.** It follows the battery down to 3.0 V and rises to 4.5 V on USB. That is fine for the regulator (up to 5.5 V) and for the SuperMini's 5V pin, but it would damage a 3.3 V pin.

**Diode in the simple version.** The SuperMini's 5V pin is connected to its USB socket. Without D1, plugging in USB would feed 5 V into the charger's output.

**Low battery.** The bq25185 disconnects the battery when it gets too low. The firmware can also put the pet to sleep earlier if you build the divider below.

### Optional: measure the battery

The charger board has BAT pads. Connect BAT to 1 MΩ to GPIO0, and GPIO0 to 1 MΩ to ground, with 100 nF from GPIO0 to ground. Then set `pinBatterySense = 0` in `config.h`. The divider drains about 2 µA. Without it, the firmware cannot know the battery level, and it says so instead of guessing.

## Battery safety

- Use a **protected** cell of 500 mAh or more, and set the charger to **250 mA** (0.5 C for a 500 mAh cell).
- **Check polarity with a meter.** JST plugs have no standard polarity. Many batteries from general marketplaces are wired the opposite way round from Adafruit's boards, and connecting one can destroy the charger.
- Never solder to, bend, pierce or squeeze a cell. Stop using one that is swollen, hot or dented.
- Do not charge unattended or under a pillow. The charger stops after 6 hours by itself.
- Disconnect the battery before you solder anything.

## Regenerating the files

```sh
cd hardware
python make_schematics.py          # needs kicad-cli; compares KiCad's netlist with design.py
python make_wiring.py
python power_budget.py --write
```
