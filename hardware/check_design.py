#!/usr/bin/env python3
"""Checks both circuits in design.py against electrical rules. Needs only Python.

These are rules about connections and ratings. They do not show that a circuit works.
"""
import sys

import power_budget as pb
from design import PARTS, VERSIONS

failed = 0


def check(version, what, ok, detail=""):
    global failed
    failed += not ok
    print(f"[{'pass' if ok else 'FAIL'}] {version}: {what}" + (f": {detail}" if detail else ""))


for version, nets in VERSIONS.items():
    ends = [e for n in nets.values() for e in n]
    net_of = {e: n for n, es in nets.items() for e in es}
    check(version, "every pin exists and is used once",
          len(ends) == len(set(ends)) and all(p in PARTS[r][1] + PARTS[r][2] for r, p in ends))
    refs = {r for r, _ in ends}
    check(version, "no net has a single end", all(len(e) > 1 for e in nets.values()))
    check(version, "every part has a ground or two pins", all(
        any(net_of.get((r, p)) == "GND" for p in PARTS[r][1] + PARTS[r][2]) or sum(e[0] == r for e in ends) == 2 for r in refs))
    check(version, "boot pins GPIO2, 8 and 9 are free", not any(("U3", p) in net_of for p in "289"))
    check(version, "the wake-up pin can end deep sleep", net_of.get(("U3", "3")) == "INT1")

    # Two sources must never meet. USB arrives on the ESP32's 5V pin, 3.3 V is made on its board.
    feeders = [e for e in nets["+5V_IN"] if e != ("U3", "5V")]
    check(version, "USB on the ESP32 cannot flow into the battery side: only a diode's cathode touches 5V",
          [(r[0], p) for r, p in feeders] == [("D", "K")])
    makers = {("U1", "LOAD+"), ("U1", "BATT+"), ("U2", "5V"), ("BT1", "+")}
    check(version, "nothing but the SuperMini's own regulator makes 3.3 V", not makers & set(nets["+3V3"]))
    fives = {n for n in nets if n in ("LOAD", "SWITCHED", "BOOST_5V", "+5V_IN", "BAT+")}
    check(version, "no more than 3.3 V reaches the display, the sensor or a GPIO",
          not any(net_of.get(e) in fives for e in ends if e[0] in ("U4", "U5") or (e[0] == "U3" and e[1] != "5V")))
    check(version, "the switch cannot short the supply", {net_of[("SW1", "COM")], net_of[("SW1", "T")]} in (
        {"EN", "GND"}, {"LOAD", "SWITCHED"}))

# Ratings, from the same figures as the battery estimate.
b = pb.CASES["pessimistic"]
low = pb.rail("boost", 3.0, 0.100, b)
check("boost", "3.3 V holds down to an empty battery at 100 mA, worst case", low >= 3.25, f"{low:.2f} V")
wifi = pb.rail("boost", 3.0, 0.335, pb.CASES["typical"])
check("boost", "the ESP32's 3.0 V minimum holds at Espressif's 335 mA radio peak", wifi >= 3.0, f"{wifi:.2f} V")
usb = max(pb.on_5v_pin("boost", v, i, c) for v in (3.0, 3.7, 4.5) for i in (0.02, 0.1) for c in pb.CASES.values())
check("boost", "a live USB port (4.75 V or more) wins over the battery", usb < 4.75, f"5V pin at most {usb:.2f} V while awake")
usb = max(pb.on_5v_pin("simple", v, 0.02, c) for v in (3.0, 4.5) for c in pb.CASES.values())
check("simple", "a live USB port wins over the battery", usb < 4.4, f"5V pin at most {usb:.2f} V")
amps = pb.battery_amps("simple", 0.100, pb.CASES["pessimistic"], v=3.7)
check("simple", "power switch rated 0.3 A or more is enough", amps < 0.3 * 0.5, f"{amps * 1000:.0f} mA")
print(f"\n{failed} failed")
sys.exit(bool(failed))
