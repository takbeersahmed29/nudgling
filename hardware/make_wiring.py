#!/usr/bin/env python3
"""Draws the beginner wiring diagrams from design.py. Every wire is taken from the connection
table, so the picture cannot disagree with the schematic."""
import pathlib

from design import USB_RULE_SHORT, VERSIONS

OUT = pathlib.Path(__file__).resolve().parent / "diagrams"
W, H = 1500, 960
RED, ORANGE, BLACK, BLUE, YELLOW, GREEN, GREY = "#d3341a", "#e8820c", "#23263d", "#2f62d9", "#c99a00", "#1d8a5b", "#7a5bb5"
STYLE = {"BAT+": (ORANGE, "battery +"), "LOAD": (ORANGE, "3.0 to 4.5 V"), "SWITCHED": (ORANGE, "3.0 to 4.5 V, switched"),
         "BOOST_5V": (ORANGE, "about 5 V"), "+5V_IN": (ORANGE, ""), "EN": (GREY, "EN"), "+3V3": (RED, "3.3 V"), "GND": (BLACK, "ground"),
         "SDA": (BLUE, "SDA"), "SCL": (YELLOW, "SCL"), "INT1": (GREEN, "INT1")}
RAIL_3V3, RAIL_GND, BUS_SDA, BUS_SCL, BUS_INT = 350, 395, 440, 480, 520


def boards(version):
    """ref -> (x, y, w, h, fill, title lines, {pin: (x, y, label side)})"""
    b = {
        "BT1": (30, 90, 170, 110, "#aeb4c6", ["LiPo battery", "500 mAh"], {"+": (200, 125, "l"), "-": (200, 165, "l")}),
        "U1": (290, 70, 250, 190, "#2a2d45", ["bq25185 charger", "Adafruit 6091"],
               {"BATT+": (290, 125, "r"), "BATT-": (290, 165, "r"), "LOAD+": (540, 125, "l"), "LOAD-": (540, 165, "l")}),
        "U4": (60, 590, 330, 250, "#1f3f9e", ["OLED 128 x 64", "GND and VCC may be swapped", "on yours. Read the labels!"],
               {"GND": (115, 590, "b"), "VCC": (185, 590, "b"), "SCL": (255, 590, "b"), "SDA": (325, 590, "b")}),
        "U3": (590, 580, 280, 340, "#141a3c", ["ESP32-C3", "SuperMini"],
               {**{n: (590, 620 + i * 38, "r") for i, n in enumerate(["5", "6", "7", "8", "9", "10", "20", "21"])},
                **{n: (870, 620 + i * 38, "l") for i, n in enumerate(["5V", "G", "3.3", "4", "3", "2", "1", "0"])}}),
        "U5": (1080, 590, 380, 230, "#1f3f9e", ["LIS3DH", "motion sensor"],
               {n: (1125 + i * 65, 590, "b") for i, n in enumerate(["VCC", "GND", "SCL", "SDA", "INT1"])}),
    }
    if version == "boost":
        b["U2"] = (640, 70, 230, 190, "#6b2166", ["MiniBoost 5 V", "Adafruit 4654"],
                   {"VIN": (640, 125, "r"), "GND": (640, 165, "r"), "5V": (870, 125, "l"), "EN": (870, 195, "l")})
        b["D1"] = (950, 100, 130, 50, "#3a3d52", ["1N4007"], {"A": (950, 125, "r"), "K": (1080, 125, "l")})
        b["SW1"] = (950, 200, 150, 80, "#5c6079", ["power switch"], {"COM": (950, 240, "r"), "T": (1100, 240, "l")})
    else:
        b["SW1"] = (680, 85, 150, 80, "#5c6079", ["power switch"], {"COM": (680, 125, "r"), "T": (830, 125, "l")})
        b["D2"] = (930, 100, 130, 50, "#3a3d52", ["1N5817"], {"A": (930, 125, "r"), "K": (1060, 125, "l")})
    return b


def draw(version, nets):
    b = boards(version)
    where = {(r, p): (x, y) for r, v in b.items() for p, (x, y, _) in v[6].items()}
    s, wires, done = [], [], set()

    def path(pts, net, dots=()):
        c = STYLE[net][0]
        d = "M" + " L".join(f"{x} {y}" for x, y in pts)
        wires.append(f'<path d="{d}" fill="none" stroke="#f5f6fb" stroke-width="11" stroke-linejoin="round"/>')
        wires.append(f'<path d="{d}" fill="none" stroke="{c}" stroke-width="5.5" stroke-linejoin="round" stroke-linecap="round"/>')
        wires.extend(f'<circle cx="{x}" cy="{y}" r="7" fill="{c}"/>' for x, y in dots)

    def text(x, y, t, size=20, fill="#1c1f36", anchor="start", weight=400):
        s.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{weight}">{t}</text>')

    # Straight runs between neighbouring parts.
    for net in ("BAT+", "LOAD", "BOOST_5V", "SWITCHED"):
        if net in nets:
            a, z = (where[e] for e in nets[net])
            path([a, z], net)
            done.update((net, *e) for e in nets[net])
            if a[0] + 95 < z[0]:
                text((a[0] + z[0]) / 2, a[1] - 14, STYLE[net][1] if len(STYLE[net][1]) < 14 else "", 16, STYLE[net][0], "middle", 700)
    if "+5V_IN" in nets:
        a, z = where[nets["+5V_IN"][0]], where[("U3", "5V")]
        x, y = (1190, 312) if version == "boost" else (1100, 300)
        path([a, (x, a[1]), (x, y), (1040, y), (1040, z[1]), z], "+5V_IN")
        done.update(("+5V_IN", *e) for e in nets["+5V_IN"])
    if "EN" in nets:
        a, z = where[("U2", "EN")], where[("SW1", "COM")]
        path([a, (910, a[1]), (910, z[1]), z], "EN")
        done.update(("EN", *e) for e in nets["EN"])

    # Rails and buses.
    def rail(net, y, taps, x0=None, x1=None):
        xs = [t[-1][0] for t in taps]
        path([(x0 or min(xs), y), (x1 or max(xs), y)], net)
        for t in taps:
            path(t, net, [t[-1]])

    route = {  # pins on the sides of the ESP32 leave sideways first; x of the vertical part
        ("U3", "6"): 520, ("U3", "7"): 555, ("U3", "3"): 1015, ("U3", "3.3"): 940, ("U3", "G"): 975}
    levels = {"+3V3": RAIL_3V3, "GND": RAIL_GND, "SDA": BUS_SDA, "SCL": BUS_SCL, "INT1": BUS_INT}
    for net, y in levels.items():
        taps = []
        for e in nets[net]:
            done.add((net, *e))
            if e[0] == "C1":
                continue
            px, py = where[e]
            if e in route:
                taps.append([(px, py), (route[e], py), (route[e], y)])
            elif e == ("SW1", "T"):
                taps.append([(px, py), (1140, py), (1140, y)])
            elif py < RAIL_3V3 and e[0] != "SW1":           # ground pins of the power parts
                side = 1 if e in (("BT1", "-"), ("U1", "LOAD-")) else -1
                off = 24 if e != ("BT1", "-") else 30
                taps.append([(px, py), (px + side * off, py), (px + side * off, y)])
            else:
                taps.append([(px, py), (px, y)])
        rail(net, y, taps, None, 1430 if net in ("+3V3", "GND") else None)
        if net in ("+3V3", "GND"):
            text(1438, y + 7, "3V3" if net == "+3V3" else "GND", 18, STYLE[net][0], "start", 700)
        else:
            text(430, y - 10, STYLE[net][1], 17, STYLE[net][0], "start", 700) if net != "INT1" else text(1060, y - 10, "INT1", 17, GREEN, "start", 700)
    # Capacitor across the rails.
    wires.append(f'<g stroke="{BLACK}" stroke-width="4"><path d="M1350 {RAIL_3V3}V366M1350 {RAIL_GND}V379" /><path d="M1334 366H1366M1334 379H1366"/></g>')
    text(1376, 379, "10 µF", 16)

    missing = {(n, *e) for n, es in nets.items() for e in es} - done
    assert not missing, missing

    # Boards on top of the wires.
    top = []
    for ref, (x, y, w, h, fill, title, pins) in b.items():
        dark = ref != "BT1"
        ink = "#ffffff" if dark else "#1c1f36"
        top.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="14" fill="{fill}"/>')
        cy = {"U3": y + 165, "U4": y + 130, "U5": y + 135, "SW1": y + 72, "D1": y + 31, "D2": y + 31, "BT1": y + 45, "U1": y + 135, "U2": y + 152}[ref]
        cx = x + w / 2 - (14 if ref == "BT1" else 0)
        for i, t in enumerate(title):
            size = {"SW1": 16, "D1": 17, "D2": 17}.get(ref, 21 if i == 0 or ref in ("U3", "U2", "U5", "BT1") else 16)
            top.append(f'<text x="{cx}" y="{cy + i * 25}" font-size="{size}" fill="{ink}" text-anchor="middle" font-weight="{700 if i == 0 else 400}">{t}</text>')
        for p, (px, py, side) in pins.items():
            used = any((ref, p) in e for e in nets.values())
            top.append(f'<circle cx="{px}" cy="{py}" r="8" fill="{"#f2ab27" if used else "#8d92ab"}" stroke="#fff" stroke-width="2"/>')
            lab = {"COM": "", "T": "", "A": "", "K": ""}.get(p, p)
            if lab:
                dx, dy, an = {"l": (-16, 6, "end"), "r": (16, 6, "start"), "b": (0, 32, "middle")}[side]
                top.append(f'<text x="{px + dx}" y="{py + dy}" font-size="17" fill="{ink}" fill-opacity="{1 if used else .55}" text-anchor="{an}" font-weight="700">{lab}</text>')
    top.append('<rect x="375" y="58" width="80" height="26" rx="8" fill="#c9cddd"/><text x="415" y="77" font-size="15" text-anchor="middle" fill="#1c1f36">USB-C</text>')
    top.append(f'<rect x="690" y="562" width="80" height="26" rx="8" fill="{RED}"/><text x="730" y="581" font-size="15" text-anchor="middle" fill="#fff" font-weight="700">USB-C</text>')
    top.append(f'<rect x="910" y="846" width="560" height="98" rx="12" fill="#fff" stroke="{RED}" stroke-width="4"/>'
               f'<text x="1190" y="880" font-size="24" text-anchor="middle" fill="{RED}" font-weight="700">{USB_RULE_SHORT} on the ESP32</text>'
               '<text x="1190" y="905" font-size="16" text-anchor="middle" fill="#1c1f36">For every port, powered or not. Keep it off until USB is out again.</text>'
               '<text x="1190" y="929" font-size="16" text-anchor="middle" fill="#1c1f36">Go by the switch: a sleeping pet has a dark screen too.</text>')
    sx, sy = b["SW1"][0], b["SW1"][1] + 27
    top.append(f'<path d="M{sx + 45} {sy}H{sx + 105}" stroke="#23263d" stroke-width="16" stroke-linecap="round"/><circle cx="{sx + 100}" cy="{sy}" r="11" fill="#f2ab27"/>')
    dx, dy = next(b[r] for r in ("D1", "D2") if r in b)[:2]
    top.append(f'<rect x="{dx + 100}" y="{dy}" width="9" height="50" fill="#d5d8e6"/><text x="{dx + 65}" y="{dy + 76}" font-size="16" text-anchor="middle" fill="#1c1f36">stripe towards the ESP32</text>')
    if version == "boost":
        top.append('<text x="1025" y="302" font-size="15" text-anchor="middle" fill="#1c1f36">closed = off</text>')

    head = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" font-family="Inter, Helvetica, Arial, sans-serif">'
            f'<title>Nudgling wiring, {version} version</title><rect width="{W}" height="{H}" fill="#f5f6fb"/>'
            f'<text x="30" y="40" font-size="26" font-weight="700" fill="#1c1f36">Wiring, {version} version</text>'
            f'<text x="1470" y="40" font-size="17" text-anchor="end" fill="{RED}" font-weight="700">Checked on paper, not yet built</text>')
    (OUT / f"wiring-{version}.svg").write_text("\n".join([head, *wires, *top, *s, "</svg>\n"]))


for v, n in VERSIONS.items():
    draw(v, n)
print("wrote", *sorted(p.name for p in OUT.glob("*.svg")))
