#!/usr/bin/env python3
"""Battery life estimate. Prints the tables that appear in power-budget.md.

    python power_budget.py            print
    python power_budget.py --write    update power-budget.md

Every number is a datasheet value, a published measurement or an assumption, and is marked so.
None of them were measured on a Nudgling.
"""
import pathlib
import re
import sys

CAPACITY_MAH = 500
USABLE = 0.85            # assumption: ageing, cut-off before empty
V_BATT, V_RAIL = 3.7, 3.3
EFFICIENCY = 0.90        # TPS63900, from about 10 uA to 400 mA (datasheet)
LIT = 0.30               # share of lit pixels, neutral face (counted from the eye engine)

# mA at 3.3 V
ESP_ACTIVE = 20.0        # C3 at 80 MHz, radio off: 18 idle to 22 busy (datasheet, all peripherals clocked)
OLED_FULL, OLED_BLACK = 22.8, 2.0   # 0.96" module, all pixels lit / none lit (DFRobot specifications)
OLED_DIM = 0.4           # assumption: contrast 0x10 cuts pixel current to 40%
SENSOR_ACTIVE = 0.073    # LIS3DH, 400 Hz normal mode (datasheet)
SENSOR_WAKE = 0.004      # LIS3DH, 25 Hz low-power mode (datasheet)
OLED_OFF = 0.010         # SSD1306 sleep mode, typical. Modules with their own regulator draw more.
LIGHT_SLEEP = 0.130      # C3 light sleep (datasheet)
BOARD_DEEP = 0.043       # whole SuperMini in deep sleep (published measurement, not ours)
# straight from the battery
CHARGER_Q = 0.004        # bq25185, battery only (datasheet)
POWER_LED = 1.5          # assumption: red LED on many SuperMini boards, if it stays lit


def oled(scale=1.0):
    return OLED_BLACK + (OLED_FULL - OLED_BLACK) * LIT * scale


MODES = {
    "Awake": ESP_ACTIVE + oled() + SENSOR_ACTIVE,
    "Drowsy or just asleep (dimmed)": ESP_ACTIVE + oled(OLED_DIM) + SENSOR_ACTIVE,
    "Light sleep": LIGHT_SLEEP + OLED_OFF + SENSOR_WAKE + (BOARD_DEEP - 0.005),
    "Deep sleep": BOARD_DEEP + OLED_OFF + SENSOR_WAKE,
}


def battery_ma(rail_ma, led=False):
    return rail_ma * V_RAIL / (V_BATT * EFFICIENCY) + CHARGER_Q + (POWER_LED if led else 0)


def life(ma):
    h = CAPACITY_MAH * USABLE / ma
    return f"{h:.0f} hours" if h < 72 else f"{h / 24:.0f} days"


# Hours per day in each mode. One "visit" costs about 2 minutes awake and 1 dimmed.
SCENARIOS = {
    "Never sleeps (`power.enabled = false`)": (24, 0, 0, 0),
    "Played with all day: 4 h awake": (4, 0.5, 1.5, 18),
    "On a desk: 20 short visits a day": (20 * 2 / 60, 20 * 1 / 60, 20 * 10 / 60, 24 - 20 * 13 / 60),
    "Forgotten in a drawer": (0, 0, 0, 24),
}


def tables():
    out = ["| Mode | At 3.3 V | From the battery | Full charge lasts |", "|---|---:|---:|---:|"]
    for m, ma in MODES.items():
        b = battery_ma(ma)
        out.append(f"| {m} | {ma:.2f} mA | {b:.2f} mA | {life(b)} |")
    out += ["", "| How it is used | Average | Estimated life | If the red power LED stays lit |", "|---|---:|---:|---:|"]
    for s, hours in SCENARIOS.items():
        avg = sum(h * battery_ma(ma) for h, ma in zip(hours, MODES.values())) / 24
        out.append(f"| {s} | {avg:.2f} mA | {life(avg)} | {life(avg + POWER_LED)} |")
    return "\n".join(out)


if __name__ == "__main__":
    t = tables()
    if "--write" in sys.argv:
        f = pathlib.Path(__file__).with_name("power-budget.md")
        f.write_text(re.sub(r"(<!-- tables -->\n).*?(\n<!-- /tables -->)", lambda m: m[1] + t + m[2], f.read_text(), flags=re.S))
    print(t)
