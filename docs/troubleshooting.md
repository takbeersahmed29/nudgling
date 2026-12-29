# Troubleshooting

Start with `status` in the serial console at 115200 baud. It shows what the pet has found.

> [!CAUTION]
> **Switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged.** The console and uploads work without battery power. [Why](../hardware/README.md#before-you-connect-usb-to-the-esp32).

## Uploading

| Problem | Try |
|---|---|
| No port appears | Another USB cable. Many only carry power. |
| Upload fails or stops | Hold BOOT, tap RESET, release BOOT, upload again. |
| Upload works but the monitor is empty | Set *USB CDC On Boot* to *Enabled* and upload again. |
| The port disappears after a while | The pet is asleep. Keep `stayAwakeOnUsb = true`, or hold BOOT and tap RESET. |
| Starts only after pressing RESET | Something is connected to GPIO2, 8 or 9. Move it. |

## Display

| Problem | Try |
|---|---|
| `no display at 0x3C` | Check SDA and SCL, then the power. Some modules use 0x3D: set `display.address`. A label of 0x78 means 0x3C, and 0x7A means 0x3D. |
| Shifted 2 pixels, noisy edge | Wrong controller. Set `display.controller` to `SH1106` or `SSD1306`. |
| Upside down | `display.rotate180 = true` |
| Top quarter yellow, rest blue | That is how two-colour displays are made. Make the eyes smaller, or use a white one. |
| Picture freezes at times | Shorter I2C wires, or `i2cHz = 100000`. |

## Motion

| Problem | Try |
|---|---|
| `no LIS3DH at 0x18 or 0x19` | Check the wiring. Connect CS to 3.3 V. Make sure it is a LIS3DH: the LIS3DSH and LIS2DH differ. |
| Eyes roll the wrong way, or it always looks scared | `mounting` does not match how the sensor sits. Type `stream` and see which axis reads +1. |
| Eyes always look a little up or down | Set `faceLeanDeg` to the angle at which the face leans back. |
| Taps are missed | Lower `tapG`. Check that the sensor is fixed firmly. |
| Typing on the desk counts as taps | Raise `tapG`, or put soft feet under it. |

## Power

| Problem | Try |
|---|---|
| Nothing happens on battery | With no USB in the ESP32, measure step by step: battery, LOAD, MiniBoost 5V, the ESP32's 5V pin, its 3.3 pin. The first wrong voltage shows where the fault is. |
| Works on USB, not on battery | Diode backwards, or the switch holds EN at ground (boost version: closed means off). |
| Cannot be switched off | Do **not** connect USB to the ESP32. Unplug the battery and the charger's cable. Boost version: the wire from EN to the switch, or from the switch to ground, is loose. |
| USB was connected with the battery power on | Pull USB out of the ESP32, then switch off. Feel the diode, the MiniBoost and the ESP32: warm means stop and check the wiring. |
| Restarts when the eyes move, or as the battery drains | Weak supply. Simple version: recharge, or change to the boost version. Both: check the 10 µF capacitor, and use short, thick power wires. |
| Red fault light on the charger | Unplug everything. Check the battery's polarity and voltage. |
| Battery empties during sleep | Type `status`: has the wake test passed? Until then it only switches its screen off. After that, the red LED on the SuperMini is the biggest consumer. See the [battery estimate](../hardware/power-budget.md). |
| `cannot sleep: ...` | The pet noticed that it might not wake up, and stays awake instead. The message names the cause, usually the INT1 wire. After three failures it stops trying until you restart it. |
| `sleep is off until you run: waketest` | Normal for a new pet. See [Unlock sleep](build-guide.md#10-unlock-sleep). |
| Charging stops early | The charger stops after 6 hours. Unplug its USB cable and plug it in again. |

**If anything smells, smokes, swells or gets too hot to touch, disconnect the battery if you safely can, move it away from things that burn, and keep your distance.**

Still stuck? [Open an issue](https://github.com/takbeersahmed29/nudgling/issues/new/choose) with the output of `status` and a photo of your wiring.
