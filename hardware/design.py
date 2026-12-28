"""Single source of truth for the wiring. The schematics, wiring diagrams and tables are generated
from this file, and scripts/check_docs.py compares it with examples/NudglingPet/config.h.
"""

# Part -> (title, pins on the left, pins on the right). Pin names match the board markings.
PARTS = {
    "BT1": ("LiPo 3.7 V 500 mAh", [], ["+", "-"]),
    "U1": ("Adafruit 6091 bq25185 charger", ["BATT+", "BATT-"], ["LOAD+", "LOAD-"]),
    "U2": ("TPS63900 breakout, set to 3.3 V", ["VIN", "GND"], ["VOUT", "GND2"]),
    "SW1": ("Power switch SPDT", ["COM"], ["ON"]),
    "U3": ("ESP32-C3 SuperMini", ["5", "6", "7", "8", "9", "10", "20", "21"],
           ["5V", "G", "3.3", "4", "3", "2", "1", "0"]),
    "U4": ("OLED 128x64 I2C", ["GND", "VCC", "SCL", "SDA"], []),
    "U5": ("LIS3DH accelerometer", ["VCC", "GND", "SCL", "SDA", "INT1"], ["CS", "SDO"]),
    "C1": ("10 uF ceramic", ["1"], ["2"]),
    "D1": ("Schottky 1N5817", ["A"], ["K"]),
}

COMMON = {
    "BAT+": [("BT1", "+"), ("U1", "BATT+")],
    "SDA": [("U3", "6"), ("U4", "SDA"), ("U5", "SDA")],
    "SCL": [("U3", "7"), ("U4", "SCL"), ("U5", "SCL")],
    "INT1": [("U3", "3"), ("U5", "INT1")],
}

# Reference design: regulated 3.3 V. The switch sits AFTER the regulator on purpose.
REGULATED = {
    **COMMON,
    "LOAD": [("U1", "LOAD+"), ("U2", "VIN")],
    "3V3_REG": [("U2", "VOUT"), ("SW1", "COM")],
    "+3V3": [("SW1", "ON"), ("U3", "3.3"), ("U4", "VCC"), ("U5", "VCC"), ("C1", "1")],
    "GND": [("BT1", "-"), ("U1", "BATT-"), ("U1", "LOAD-"), ("U2", "GND"), ("U2", "GND2"), ("U3", "G"),
            ("U4", "GND"), ("U5", "GND"), ("C1", "2")],
}

# Simple alternative: the SuperMini's own regulator does the work. No TPS63900.
SIMPLE = {
    **COMMON,
    "LOAD": [("U1", "LOAD+"), ("SW1", "COM")],
    "SWITCHED": [("SW1", "ON"), ("D1", "A")],
    "+5V_IN": [("D1", "K"), ("U3", "5V")],
    "+3V3": [("U3", "3.3"), ("U4", "VCC"), ("U5", "VCC"), ("C1", "1")],
    "GND": [("BT1", "-"), ("U1", "BATT-"), ("U1", "LOAD-"), ("U3", "G"), ("U4", "GND"), ("U5", "GND"), ("C1", "2")],
}

VERSIONS = {"regulated": REGULATED, "simple": SIMPLE}
