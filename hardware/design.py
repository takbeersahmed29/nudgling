"""Single source of truth for the wiring. The schematics, wiring diagrams and tables are generated
from this file. check_design.py tests it against the power rules below, and scripts/check_docs.py
compares it with examples/NudglingPet/config.h.
"""

# The one rule about USB. Every guide, the sketch and both diagrams repeat it, and
# scripts/check_docs.py makes sure of that. It stays until a hardware change blocks the way from the
# battery to the ESP32's USB socket AND somebody has measured that it does. See hardware/README.md.
USB_RULE = "Switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged."
USB_RULE_SHORT = "Battery power OFF before USB"

# Part -> (title, pins on the left, pins on the right). Pin names match the board markings.
PARTS = {
    "BT1": ("LiPo 3.7 V 500 mAh", [], ["+", "-"]),
    "U1": ("Adafruit 6091 bq25185 charger", ["BATT+", "BATT-"], ["LOAD+", "LOAD-"]),
    "U2": ("Adafruit 4654 MiniBoost 5 V", ["VIN", "GND"], ["5V", "EN"]),
    "SW1": ("Power switch", ["COM"], ["T"]),
    "U3": ("ESP32-C3 SuperMini", ["5", "6", "7", "8", "9", "10", "20", "21"],
           ["5V", "G", "3.3", "4", "3", "2", "1", "0"]),
    "U4": ("OLED 128x64 I2C", ["GND", "VCC", "SCL", "SDA"], []),
    "U5": ("LIS3DH accelerometer", ["VCC", "GND", "SCL", "SDA", "INT1"], ["CS", "SDO"]),
    "C1": ("10 uF ceramic", ["1"], ["2"]),
    "D1": ("Silicon 1N4001 to 1N4007", ["A"], ["K"]),
    "D2": ("Schottky 1N5817", ["A"], ["K"]),
}

COMMON = {
    "BAT+": [("BT1", "+"), ("U1", "BATT+")],
    "+3V3": [("U3", "3.3"), ("U4", "VCC"), ("U5", "VCC"), ("C1", "1")],
    "SDA": [("U3", "6"), ("U4", "SDA"), ("U5", "SDA")],
    "SCL": [("U3", "7"), ("U4", "SCL"), ("U5", "SCL")],
    "INT1": [("U3", "3"), ("U5", "INT1")],
}
COMMON_GND = [("BT1", "-"), ("U1", "BATT-"), ("U1", "LOAD-"), ("U3", "G"), ("U4", "GND"), ("U5", "GND"), ("C1", "2")]

# Reference design. The switch only pulls the booster's EN pin to ground, so it carries microamps.
BOOST = {
    **COMMON,
    "LOAD": [("U1", "LOAD+"), ("U2", "VIN")],
    "BOOST_5V": [("U2", "5V"), ("D1", "A")],
    "+5V_IN": [("D1", "K"), ("U3", "5V")],
    "EN": [("U2", "EN"), ("SW1", "COM")],
    "GND": [*COMMON_GND, ("U2", "GND"), ("SW1", "T")],
}

# Fewer parts, for a quick test. The battery feeds the SuperMini's regulator through two diodes,
# so 3.3 V sags long before the battery is empty. See power-budget.md.
SIMPLE = {
    **COMMON,
    "LOAD": [("U1", "LOAD+"), ("SW1", "COM")],
    "SWITCHED": [("SW1", "T"), ("D2", "A")],
    "+5V_IN": [("D2", "K"), ("U3", "5V")],
    "GND": COMMON_GND,
}

VERSIONS = {"boost": BOOST, "simple": SIMPLE}
