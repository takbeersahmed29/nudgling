#!/usr/bin/env python3
"""Prices for one pet. Writes the tables in bom.md, so that the parts always add up to the total.

    python bom.py            print
    python bom.py --write    update bom.md
"""
import pathlib
import re
import sys

LISTED, ESTIMATE = "listed", "estimate"
A6091, A4654 = "https://www.adafruit.com/product/6091", "https://www.adafruit.com/product/4654"
# ref, part, low, high, kind, note, versions
PARTS = [
    ("U3", "ESP32-C3 SuperMini, USB-C", 3, 5, ESTIMATE, "The standard version, marked 5V, G, 3.3. The \"Plus\" has an RGB LED that raises sleep current.", "both"),
    ("U4", "128 x 64 I2C OLED, 0.96\" SSD1306 **or** 1.3\" SH1106", 3, 6, ESTIMATE, "Four pins. White looks best.", "both"),
    ("U5", "LIS3DH breakout **with an INT1 pin**", 2, 6, ESTIMATE, "Up to 29 x 20 mm. [Adafruit 2809](https://www.adafruit.com/product/2809) fits.", "both"),
    ("U1", f"[Adafruit 6091]({A6091}) bq25185 charger", 6.95, 6.95, LISTED, "Set it to 250 mA.", "both"),
    ("BT1", "LiPo cell, 3.7 V 500 mAh, **with protection circuit**, size 503035", 6, 9, ESTIMATE, "At most 5 x 30 x 35 mm, with JST-PH plug.", "both"),
    ("SW1", "Slide switch, 8.5 x 3.7 mm body, 4 mm lever, 3 pins", 0.5, 1, ESTIMATE, "Rated 0.3 A or more. The common SS-12D00 is 0.5 A.", "both"),
    ("C1", "10 µF ceramic capacitor, 10 V or more", 0.5, 1, ESTIMATE, "Close to the display's supply pins.", "both"),
    ("", "JST-PH 2-pin lead for LOAD", 1, 1, ESTIMATE, "", "both"),
    ("", "Stranded wire", 2, 3, ESTIMATE, "Silicone, 26 AWG for power and ground, 28 to 30 AWG for signals.", "both"),
    ("U2", f"[Adafruit 4654]({A4654}) MiniBoost 5 V", 3.95, 3.95, LISTED, "TPS61023, 17.8 x 11.4 mm.", "boost"),
    ("D1", "Silicon diode, any of 1N4001 to 1N4007", 0.2, 0.5, ESTIMATE, "**Not** a Schottky. [Why](README.md#why-these-diodes).", "boost"),
    ("D2", "Schottky diode, 1N5817", 0.2, 0.5, ESTIMATE, "**Not** a 1N400x. [Why](README.md#why-these-diodes).", "simple"),
]


def money(low, high):
    f = lambda v: f"${v:.2f}".replace(".00", "")
    return f(low) if low == high else f"{f(low)} to {f(high)}"


def total(version):
    low, high = (sum(p[i] for p in PARTS if p[6] in ("both", version)) for i in (2, 3))
    return f"${round(low)} to ${round(high)}"


def tables():
    out = []
    for title, who in (("Both versions", "both"), ("Boost version, add", "boost"), ("Simple version, add", "simple")):
        out += [f"**{title}:**", "", "| Ref | Part | Price | Notes |", "|---|---|---:|---|"]
        out += [f"| {r} | {n} | {money(lo, hi)} {k} | {note} |" for r, n, lo, hi, k, note, w in PARTS if w == who]
        out.append("")
    out += ["| Version | Electronics in total |", "|---|---:|",
            f"| Boost | {total('boost')} |", f"| Simple | {total('simple')} |"]
    return "\n".join(out)


if __name__ == "__main__":
    if "--write" in sys.argv:
        f = pathlib.Path(__file__).with_name("bom.md")
        f.write_text(re.sub(r"(<!-- tables -->).*?(<!-- /tables -->)", lambda m: f"{m[1]}\n{tables()}\n{m[2]}", f.read_text(), flags=re.S))
    print(tables())
