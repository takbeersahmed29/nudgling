# Hardware

> [!WARNING]
> These circuits were designed from datasheets and checked by software. **Nobody has built or measured them yet, and nothing here is certified.** Follow the checkpoints in the [build guide](../docs/build-guide.md), and measure voltages before you connect anything you care about.

## Two ways to power it

| | **Boost (reference design)** | Simple |
|---|---|---|
| How | A small booster makes 5 V, and the SuperMini turns that into 3.3 V | The battery feeds the SuperMini directly |
| Extra parts | [MiniBoost](https://www.adafruit.com/product/4654), $3.95, and a silicon diode | One Schottky diode |
| 3.3 V supply | Steady until the battery is empty | Sags from about 3.9 V of battery, and falls below the ESP32's minimum near 3.6 V |
| Run time | [Shorter](power-budget.md), because it converts twice | Longer on paper, but the last part is outside the ESP32's rating |
| Power switch carries | Microamps | The whole current |
| Choose it for | **Anything you want to rely on** | A quick test on the bench |

Both have the same protection built in: USB on the ESP32 cannot reach the charger or the battery, and there is never a second source of 3.3 V. That does not depend on where the switch is.

### Boost

![Boost wiring](diagrams/wiring-boost.svg)

[Schematic (PDF)](schematics/nudgling-boost.pdf) · [KiCad source](schematics/nudgling-boost.kicad_sch)

### Simple

![Simple wiring](diagrams/wiring-simple.svg)

[Schematic (PDF)](schematics/nudgling-simple.pdf) · [KiCad source](schematics/nudgling-simple.kicad_sch)

## Pins

| ESP32-C3 pin | Goes to | Why this pin |
|---|---|---|
| GPIO6 | SDA of the display and the sensor | No boot function |
| GPIO7 | SCL of the display and the sensor | No boot function |
| GPIO3 | INT1 of the LIS3DH | Only GPIO0 to GPIO5 can wake the C3 from deep sleep, and GPIO2 is a boot pin |
| GPIO0 | Battery divider (optional) | Analog input with factory calibration |
| GPIO2, 8, 9 | Nothing | Boot (strapping) pins. GPIO8 also drives the blue LED and GPIO9 is the BOOT button |

Many SuperMini examples put I2C on GPIO8 and GPIO9. Nudgling avoids them, because a module that pulls GPIO9 low at power-up starts the chip in download mode.

The display is at address 0x3C and the sensor at 0x18 or 0x19, so they can share the bus. Most modules include pull-up resistors. If neither device is found, check for them; you need about 4.7 kΩ from SDA and from SCL to 3.3 V.

**LIS3DH modules** need CS high for I2C. Most breakouts do this for you. If the sensor is not found, connect CS to 3.3 V.

## Power in detail

### What is on the SuperMini

On the [published schematic](https://deepbluembedded.com/esp32-c3-pinout-super-mini-datasheet-schematic/), the **5V pin is the USB socket's power contact**. From there a small Schottky diode (BAT60J) leads to the 3.3 V regulator (ME6211). Two things follow:

1. A battery on the 5V pin goes through *two* diodes in the simple version, ours and theirs. That costs about 0.6 V.
2. Whatever we put on the 5V pin also appears on the USB socket.

Clones differ. Some connect the 5V pin behind the diode instead, and some use a weaker regulator. Both circuits work with either layout. To see which one you have, plug the bare board into USB and measure 5V to G: about 5.0 V or more means directly connected, about 4.7 V means behind the diode.

### Current

Espressif asks for a 3.3 V supply of at least 500 mA, because Wi-Fi peaks at 335 mA by itself. Nudgling keeps the radio off, and we estimate 20 to 40 mA on average and less than 100 mA in peaks. **Nobody has measured the peaks, including at start-up.**

| In the boost version | Rated for | Source |
|---|---:|---|
| Battery output of the charger | 3 A | bq25185 datasheet |
| MiniBoost, from an almost empty 3.0 V battery | 800 mA at 5 V | Adafruit's measurement |
| 1N4001 to 1N4007 | 1 A | Datasheet |
| ME6211 on the SuperMini | 500 mA for the genuine part. A tiny board cannot shed the heat of that for long, and clones may use a weaker one. | Datasheet |

So the chain meets the 500 mA recommendation on paper, and the regulator on the ESP32 board is the weakest link. At a 335 mA peak the calculated supply stays at 3.3 V. If you add Wi-Fi, test it.

Use 26 AWG wire for power and ground. 28 to 30 AWG is enough for signals. The MiniBoost has its own capacitors (22 µF in, 2 x 22 µF out). C1 supports the display, whose charge pump draws current in bursts.

### Why these diodes

The two versions need **different** diodes. Do not swap them.

- **Boost: silicon, 1N4001 to 1N4007.** It loses about 0.7 V, which is free here, because the regulator would turn that voltage into heat anyway. The 5V pin then sits near 4.2 V, below any live USB port (4.75 V or more). So when you plug in a computer, the computer takes over and nothing flows into it. A Schottky would leave about 4.7 V, too close to call. (While the pet sleeps, the diode loses less and the pin rises to about 4.6 V, but then almost no current is involved.)
- **Simple: Schottky, 1N5817.** Here every tenth of a volt counts.

### Why the switch is on EN

EN has a 100 kΩ pull-up on the MiniBoost, so the pet is on when the switch is open and off when it connects EN to ground. The booster then disconnects its output completely. The switch carries microamps, any small one will do, and no position of it can short the battery. While off, the pull-up and the charger still draw about 40 µA. That empties a full 500 mAh cell in about a year, so unplug the battery for long storage.

### What the hardware does not protect against

- **A USB port without power.** A switched-off computer or an unplugged hub puts nothing on its side, so the pet would try to power it. USB devices should not do that. **Switch the pet off before you connect it to anything that is switched off.** The booster limits the current, but this has not been tested.
- **Reversed battery.** See below.
- **A shorted cell or a damaged one.** That is why the cell must have its own protection circuit.

### Rejected: TPS63900 on the 3.3 V pin

Earlier drafts used this very efficient regulator as the reference design. An independent review questioned it, and it was replaced:

- It delivers 400 mA, less than Espressif's 500 mA. It also has an input current limit set by resistors, and we could not confirm how the available breakout sets it.
- It feeds the 3.3 V pin, where the SuperMini's own regulator also ends. With USB connected, two sources would meet, unless you remembered to switch off first.
- The breakout was hard to buy.

Its advantage was sleep current. If you want months on a charge, a board designed for batteries is a better start than a SuperMini.

### Optional: measure the battery

The charger has BATT pads for this. Connect BATT+ to 1 MΩ to GPIO0, and GPIO0 to 1 MΩ to ground, with 100 nF from GPIO0 to ground. Then set `pinBatterySense = 0` in `config.h`.

- **Range.** 4.2 V becomes 2.1 V, inside the calibrated range of 0 to 2.5 V.
- **Accuracy.** ±35 mV from the converter and up to ±25 mV from pin leakage, both doubled by the divider: about ±0.12 V. Around 3.7 V that is a wide band of charge. To calibrate, measure the battery with a meter, compare with `status`, and scale `batteryDivider` by the ratio.
- **While switched off,** the divider still reaches the unpowered ESP32. The 1 MΩ resistor limits that to 4 µA. Do not use smaller resistors.
- **Drain:** about 2 µA.
- Use GPIO0 to GPIO4 only. GPIO5 belongs to a second converter that does not work reliably on this chip. The firmware refuses it.

The pet goes to sleep after three low readings in a row. Without the divider, it cannot know the battery level, and says so instead of guessing.

## Battery safety

- Use a cell **with a protection circuit**, 500 mAh or more, and set the charger to **250 mA** (0.5 C for 500 mAh).
- **Check polarity with a meter.** JST plugs have no standard polarity. Many batteries from general marketplaces are wired the opposite way round from Adafruit's boards, and connecting one can destroy the charger.
- Never solder to, bend, pierce or squeeze a cell. Stop using one that is swollen, hot or dented.
- Charge on a surface that does not burn, and stay nearby. Stay with it for the whole first charge.
- The charger sits above the cell, with 2 mm of plastic between them. It should get warm at most. If it is too hot to keep a finger on, unplug it. The charger has an input for a temperature sensor on the cell, which this design does not use.
- The charger ends a charge at 4.2 V and stops after 6 hours in any case. It disconnects the battery at 3.0 V.
- Disconnect the battery before you solder anything.

## Checks and regenerating

```sh
cd hardware
python check_design.py             # electrical rules: isolation, voltages, ratings
python make_schematics.py          # needs kicad-cli; compares KiCad's netlist with design.py
python make_schematics.py --check  # the same, without changing files
python make_wiring.py
python power_budget.py --write
python bom.py --write
```

GitHub runs the first and third on every change.

**Sources:** [ESP32-C3 datasheet](https://documentation.espressif.com/esp32-c3_datasheet_en.pdf) · [bq25185](https://www.ti.com/lit/ds/symlink/bq25185.pdf) · [TPS61023](https://www.ti.com/lit/ds/symlink/tps61023.pdf) · [MiniBoost page](https://www.adafruit.com/product/4654) and [board files](https://github.com/adafruit/Adafruit-TPS61023-PCB) · [1N5817](https://www.onsemi.com/pdf/datasheet/1n5817-d.pdf) · [Adafruit 6091 pinout](https://learn.adafruit.com/adafruit-bq25185-usb-dc-solar-lithium-ion-polymer-charger/pinouts)
