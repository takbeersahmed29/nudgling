# Parts list

Prices are for one unit in US dollars, without shipping or tax, in December 2026. **Listed** prices were seen on the maker's own page. **Estimates** are typical marketplace prices and vary a lot, and many shops only sell small parts in packs. The table comes from [`bom.py`](bom.py), so the totals always match the parts.

## Electronics

<!-- tables -->
**Both versions:**

| Ref | Part | Price | Notes |
|---|---|---:|---|
| U3 | ESP32-C3 SuperMini, USB-C | $3 to $5 estimate | The standard version, marked 5V, G, 3.3. The "Plus" has an RGB LED that raises sleep current. |
| U4 | 128 x 64 I2C OLED, 0.96" SSD1306 **or** 1.3" SH1106 | $3 to $6 estimate | Four pins. White looks best. |
| U5 | LIS3DH breakout **with an INT1 pin** | $2 to $6 estimate | Up to 29 x 20 mm. [Adafruit 2809](https://www.adafruit.com/product/2809) fits. |
| U1 | [Adafruit 6091](https://www.adafruit.com/product/6091) bq25185 charger | $6.95 listed | Set it to 250 mA. |
| BT1 | LiPo cell, 3.7 V 500 mAh, **with protection circuit**, size 503035 | $6 to $9 estimate | At most 5 x 30 x 35 mm, with JST-PH plug. |
| SW1 | Slide switch, 8.5 x 3.7 mm body, 4 mm lever, 3 pins | $0.50 to $1 estimate | Rated 0.3 A or more. The common SS-12D00 is 0.5 A. |
| C1 | 10 µF ceramic capacitor, 10 V or more | $0.50 to $1 estimate | Close to the display's supply pins. |
|  | JST-PH 2-pin lead for LOAD | $1 estimate |  |
|  | Stranded wire | $2 to $3 estimate | Silicone, 26 AWG for power and ground, 28 to 30 AWG for signals. |

**Boost version, add:**

| Ref | Part | Price | Notes |
|---|---|---:|---|
| U2 | [Adafruit 4654](https://www.adafruit.com/product/4654) MiniBoost 5 V | $3.95 listed | TPS61023, 17.8 x 11.4 mm. |
| D1 | Silicon diode, any of 1N4001 to 1N4007 | $0.20 to $0.50 estimate | **Not** a Schottky. [Why](README.md#why-these-diodes). |

**Simple version, add:**

| Ref | Part | Price | Notes |
|---|---|---:|---|
| D2 | Schottky diode, 1N5817 | $0.20 to $0.50 estimate | **Not** a 1N400x. [Why](README.md#why-these-diodes). |

| Version | Electronics in total |
|---|---:|
| Boost | $29 to $43 |
| Simple | $25 to $39 |
<!-- /tables -->

[Which version?](README.md#two-ways-to-power-it) The boost version, unless you only want a quick test.

## Enclosure

| Part | Amount | Notes |
|---|---|---|
| PLA or PETG, body colour | about 30 g | |
| PLA or PETG, dark | about 18 g | Visor, back, carrier and keeper |
| M2 x 8 self-tapping screws | 4 | Back plate |
| M2 x 6 self-tapping screws | 6 | Display carrier (4) and keeper (2) |
| Foam tape, 1 mm | a small piece | Battery |
| Zip tie, 2.5 mm | 1 | Motion sensor |
| Glue suitable for your plastic | a drop | Visor |

If you own a printer, the plastic for one pet costs about a dollar.

Tools: soldering iron, multimeter, wire strippers, small Phillips screwdriver, 3D printer or printing service.
