# Parts list

Prices are for one unit in US dollars, before shipping, in December 2026. **Listed** prices were seen on the seller's page. **Estimates** are typical marketplace prices and vary a lot.

## Electronics

| Ref | Part | Price | Notes |
|---|---|---:|---|
| U3 | ESP32-C3 SuperMini, USB-C | $3 to $5 estimate | The standard version. The "Plus" has an RGB LED that raises sleep current. |
| U4 | 128 x 64 I2C OLED, 0.96" SSD1306 **or** 1.3" SH1106 | $3 to $6 estimate | Four pins. White looks best. |
| U5 | LIS3DH breakout **with an INT1 pin** | $2 to $6 estimate | Up to 29 x 20 mm. [Adafruit 2809](https://www.adafruit.com/product/2809) fits. |
| U1 | [Adafruit 6091](https://www.adafruit.com/product/6091) bq25185 charger | $6.95 listed | Set it to 250 mA. |
| BT1 | LiPo cell, 3.7 V 500 mAh, protected, size 503035 | $6 to $9 estimate | At most 5 x 30 x 35 mm, with JST-PH plug. |
| SW1 | Slide switch, 8.5 x 3.7 mm body, 4 mm lever, 3 pins | under $1 estimate | Rated 300 mA or more. |
| C1 | 10 µF ceramic capacitor | under $1 estimate | Close to the ESP32. |
| | JST-PH 2-pin lead for LOAD | $1 estimate | |
| | Thin stranded wire, 28 to 30 AWG | $2 estimate | Silicone insulation bends best. |

**Regulated version, add:** U2, a TPS63900 breakout, 25 x 25 mm, from aceinnolab on [Tindie](https://www.tindie.com/products/aceinnolab/high-efficiency-lipo-to-33v5v-converter/) ($9 listed) or [Lectronz](https://www.lectronz.com/products/high-efficiency-lipo-to-33v5v-converter) ($14.27 listed, not available when checked).

**Simple version, add:** D1, a 1N5817 Schottky diode, under $1.

## Enclosure

| Part | Amount | Notes |
|---|---|---|
| PLA or PETG, body colour | about 25 g | |
| PLA or PETG, black | about 12 g | Visor and back |
| M2 x 8 self-tapping screws | 4 | Back plate |
| M2 x 6 self-tapping screws | 6 | Display carrier (4) and keeper (2) |
| Foam tape, 1 mm | a small piece | Battery |
| Zip tie, 2.5 mm | 1 | Motion sensor |
| Glue suitable for your plastic | a drop | Visor |

## Total

| Version | Electronics and small parts |
|---|---:|
| Simple | about $25 to $38 |
| Regulated | about $34 to $52 |

Tools: soldering iron, multimeter, wire strippers, small Phillips screwdriver, 3D printer or printing service.
