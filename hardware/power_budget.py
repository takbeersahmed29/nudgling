#!/usr/bin/env python3
"""Battery life and voltage estimates for both circuits. Prints the tables in power-budget.md.

    python power_budget.py            print
    python power_budget.py --write    update power-budget.md

Everything here is CALCULATED. Nothing was measured on a Nudgling. The source of each figure:
  [D] datasheet   [S] published schematic or somebody else's measurement   [A] assumption
"""
import math
import pathlib
import re
import sys
from copy import copy
from types import SimpleNamespace as Case

CAPACITY = 0.500          # Ah
V_CELL = 3.7              # average while discharging
OLED_BLACK = 0.002        # A, 0.96" module with nothing lit [S, DFRobot]
DIM = 0.4                 # share of the pixel current at contrast 0x10 [A]
SENSOR_ON, SENSOR_WAKE = 73e-6, 4e-6            # LIS3DH at 400 Hz, and 25 Hz low power [D]
LIGHT_SLEEP = 130e-6      # ESP32-C3 [D]
ESP_SCREEN_OFF = 0.018    # CPU at 80 MHz, mostly idle, all peripheral clocks on [D]
BATFET = 0.115            # ohm, battery to LOAD inside the bq25185 [D]
CHARGER_UVLO = 3.0        # V, the bq25185 cuts the battery off [D]
BOOST_IQ = 20e-6          # TPS61023, drawn from its output [D]

# LiPo voltage -> share of charge left. Same table as batteryPercent() in the firmware [A].
LIPO = [(3.0, 0.0), (3.3, 0.0), (3.6, .08), (3.7, .18), (3.75, .30), (3.8, .45), (3.85, .55), (3.92, .68), (4.0, .80), (4.1, .92), (4.18, 1.0)]

CASES = {
    "optimistic": Case(
        cell=0.95,            # share of the printed capacity that the cell really has [A]
        esp=0.018,            # awake [D: 18 idle to 22 busy at 80 MHz with all peripheral clocks]
        lit=0.20, oled=0.0228,   # share of pixels lit [A]; all lit [S, DFRobot]
        oled_off=10e-6,       # SSD1306 in sleep mode [D]
        ldo=30e-6,            # ME6211 quiescent [D]
        led=0.0,              # the red power LED has been removed
        eta=0.90, eta_sleep=0.80,   # MiniBoost [S, Adafruit: 88% at 100 mA]; at microamps [A]
        esp_deep=5e-6,        # [D]
        v5=5.2, slope=1.1,    # booster output [S, product page]; LDO dropout, ohm [D: 110 mV at 100 mA]
        schottky=-0.03, silicon=0.05,   # part spread around the typical curve, V [A]
        self_month=0.01, protect=3e-6),  # self-discharge a month, protection circuit [A]
    "typical": Case(cell=0.85, esp=0.020, lit=0.30, oled=0.0228, oled_off=20e-6, ldo=40e-6, led=0.5e-3,
                    eta=0.86, eta_sleep=0.70, esp_deep=5e-6, v5=5.0, slope=1.2, schottky=0.0, silicon=0.0,
                    self_month=0.02, protect=5e-6),
    "pessimistic": Case(cell=0.70, esp=0.025, lit=0.40, oled=0.028, oled_off=150e-6, ldo=60e-6, led=1.5e-3,
                        eta=0.80, eta_sleep=0.50, esp_deep=10e-6, v5=4.9, slope=2.0, schottky=0.05, silicon=0.10,
                        self_month=0.05, protect=10e-6),
}


# ---------------------------------------------------------------- voltages
def onboard_diode(i, c):   # BAT60J on the SuperMini, USB side to regulator: 0.28 V at 10 mA, 0.35 V at 100 mA [D]
    return 0.35 + 0.07 * math.log10(max(i, 1e-5) / 0.1) + c.schottky


def d2(i, c):              # 1N5817: at most 0.32 V at 100 mA, so 0.29 V typical [D, A]
    return 0.29 + 0.07 * math.log10(max(i, 1e-5) / 0.1) + c.schottky


def d1(i, c):              # 1N4001 to 1N4007: 0.93 V at 1 A, about 0.79 V at 100 mA, read off the curve [D]
    return 0.93 + 0.14 * math.log10(max(i, 1e-5)) - c.silicon


def on_5v_pin(version, v_batt, i, c):
    """Voltage on the ESP32's 5V pin, which is also the power contact of its USB socket."""
    if version == "simple":
        return v_batt - BATFET * i - d2(i, c)
    return max(c.v5, v_batt) - d1(i, c)          # above 5 V in, the booster passes its input through


def into_port(version, port, v_batt, c):
    """Current that the battery side pushes into a USB port held at `port` volts, if the pet is on.

    Only our diode limits it here. The converter's own limit comes later and is higher.
    """
    if version == "simple":
        return 0.1 * 10 ** ((v_batt - port - 0.29 - c.schottky) / 0.07)
    return 10 ** ((max(c.v5, v_batt) - port + c.silicon - 0.93) / 0.14)


def usb_table():
    """What a USB port would see if somebody forgot to switch the pet off."""
    def show(a):
        return "under 0.1 mA" if a < 1e-4 else f"{a * 1000:.1f} mA" if a < 0.01 else f"{a * 1000:.0f} mA"

    out = ["| Port at the other end | Boost | Simple, on battery | Simple, while charging |", "|---|---:|---:|---:|"]
    for name, volts in (("Live, 5.0 V", 5.0), ("Live, 4.75 V", 4.75), ("Live, 4.4 V, the least that USB 2.0 allows at a device", 4.4)):
        cells = [max(into_port(v, volts, b, c) for c in CASES.values()) for v, b in (("boost", 3.7), ("simple", 4.2), ("simple", 4.5))]
        out.append(f"| {name} | " + " | ".join(map(show, cells)) + " |")
    out.append("| Switched off or unpowered | " + " | ".join(["**not limited by our diode**"] * 3) + " |")
    return "\n".join(out)


def rail(version, v_batt, i, c):
    """The 3.3 V rail when the ESP32 board draws i amps."""
    return min(3.3, on_5v_pin(version, v_batt, i, c) - onboard_diode(i, c) - c.slope * i)


def charge(v):
    for (v0, p0), (v1, p1) in zip(LIPO, LIPO[1:]):
        if v <= v1:
            return p0 + (p1 - p0) * max(0, v - v0) / (v1 - v0)
    return 1.0


def cutoff(version, i, c, minimum=3.0):
    """Battery voltage at which the rail leaves the ESP32's range of 3.0 to 3.6 V [D]."""
    v = 4.2
    while v > CHARGER_UVLO and rail(version, v, i, c) >= minimum:
        v -= 0.005
    return v


# ---------------------------------------------------------------- currents
def modes(c):
    """What the ESP32 board draws from its 5V pin in each mode, in amps."""
    pixels = (c.oled - OLED_BLACK) * c.lit
    on = c.ldo + c.led
    return {
        "Awake": c.esp + OLED_BLACK + pixels + SENSOR_ON + on,
        "Dimmed": c.esp + OLED_BLACK + pixels * DIM + SENSOR_ON + on,
        "Screen off, not asleep": ESP_SCREEN_OFF * c.esp / 0.020 + c.oled_off + SENSOR_ON + on,
        "Light sleep": LIGHT_SLEEP + c.oled_off + SENSOR_WAKE + on,
        "Deep sleep": c.esp_deep + c.oled_off + SENSOR_WAKE + on,
    }


def battery_amps(version, i, c, v=V_CELL):
    extra = 4e-6 + c.protect + CAPACITY * c.self_month / 730     # charger, protection, self-discharge
    if version == "simple":
        return i + extra                                         # a linear regulator passes current through
    eta = c.eta if i > 0.005 else c.eta_sleep
    return (i + BOOST_IQ) * c.v5 / (v * eta) + extra


# Hours a day: awake, dimmed, screen off, light sleep, deep sleep.
# A visit is 2 minutes awake, 1 minute dimmed and 10 minutes of light sleep.
VISITS = 20
USES = {
    "Always awake": (24, 0, 0, 0, 0),
    f"On a desk, {VISITS} visits a day, sleep not unlocked yet": (VISITS * 2 / 60, VISITS / 60, 24 - VISITS * 3 / 60, 0, 0),
    f"On a desk, {VISITS} visits a day": (VISITS * 2 / 60, VISITS / 60, 0, VISITS * 10 / 60, 24 - VISITS * 13 / 60),
    "Left alone, asleep": (0, 0, 0, 0, 24),
}


def life_hours(version, use, c):
    m = modes(c)
    amps = sum(h * battery_amps(version, i, c) for h, i in zip(USES[use], m.values())) / 24
    left = charge(cutoff(version, m["Awake"], c))                # it must still be able to wake up
    return CAPACITY * c.cell * (1 - left) / amps


def spell(h):
    return f"{h:.0f} hours" if h < 72 else f"{h / 24:.0f} days"


NAMES = {"boost": "Boost", "simple": "Simple"}


def tables():
    t = CASES["typical"]
    out = ["| How it is used | Version | Pessimistic | **Typical** | Optimistic |", "|---|---|---:|---:|---:|"]
    for use in USES:
        for v, name in NAMES.items():
            low, mid, high = (spell(life_hours(v, use, CASES[k])) for k in ("pessimistic", "typical", "optimistic"))
            out.append(f"| {use} | {name} | {low} | **{mid}** | {high} |")
    out += ["", "| Typical case | Board draws | Boost, from the battery | Simple, from the battery |", "|---|---:|---:|---:|"]
    for mode, i in modes(t).items():
        out.append(f"| {mode} | {i * 1000:.2f} mA | {battery_amps('boost', i, t) * 1000:.2f} mA | {battery_amps('simple', i, t) * 1000:.2f} mA |")
    out += ["", "| Battery | Charge left | Simple, 30 mA | Simple, 100 mA | Boost, 100 mA |", "|---:|---:|---:|---:|---:|"]
    for v in (4.2, 4.0, 3.9, 3.8, 3.7, 3.6, 3.5, 3.3, 3.0):
        cells = [rail(a, v, i, t) for a, i in (("simple", .03), ("simple", .1), ("boost", .1))]
        out.append(f"| {v:.1f} V | {charge(v):.0%} | " + " | ".join(f"{x:.2f} V" + (" ⚠️" if x < 3.0 else "") for x in cells) + " |")
    out.append("")
    aw = modes(t)["Awake"]
    lo, hi = (charge(cutoff("simple", modes(CASES[k])["Awake"], CASES[k])) for k in ("optimistic", "pessimistic"))
    out.append(f"The simple version leaves the ESP32's 3.0 V minimum at about {cutoff('simple', aw, t):.2f} V of battery, "
               f"with roughly {charge(cutoff('simple', aw, t)):.0%} of the charge left ({lo:.0%} to {hi:.0%} across the three cases).")
    bare = copy(t)
    bare.led = 0.0
    desk = list(USES)[2]
    out.append("")
    out.append("While the pet sleeps, most of the current goes into the red power LED of the SuperMini. Removing it takes the typical desk case from "
               + " and ".join(f"{spell(life_hours(v, desk, t))} to {spell(life_hours(v, desk, bare))} ({name.lower()})" for v, name in NAMES.items()) + ".")
    return "\n".join(out)


if __name__ == "__main__":
    text = tables()
    if "--write" in sys.argv:
        f = pathlib.Path(__file__).with_name("power-budget.md")
        f.write_text(re.sub(r"(<!-- tables -->).*?(<!-- /tables -->)", lambda m: f"{m[1]}\n{text}\n{m[2]}", f.read_text(), flags=re.S))
        g = f.with_name("README.md")
        g.write_text(re.sub(r"(<!-- usb -->).*?(<!-- /usb -->)", lambda m: f"{m[1]}\n{usb_table()}\n{m[2]}", g.read_text(), flags=re.S))
    print(text, usb_table(), sep="\n\n")
