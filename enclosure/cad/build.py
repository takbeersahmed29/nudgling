#!/usr/bin/env python3
"""Exports every enclosure file and runs the digital fit checks.

    pip install -r requirements.txt
    python build.py            all variants
    python build.py --check    checks only, writes nothing

The checks work on the CAD model. They cannot tell you whether YOUR parts match the assumed
dimensions: see "Measure before you print" in ../README.md.
"""
import itertools
import math
import pathlib
import sys

import cadquery as cq
import numpy as np
import trimesh

import nudgling as n
from params import VARIANTS

OUT = pathlib.Path(__file__).resolve().parent.parent
SHARED = ("back", "keeper")  # identical in every variant
# Largest overhang to accept, mm^2. What remains on the back plate are the 2 mm ledges inside the
# two USB pockets and the screw heads; on the shell, the lead-ins of the corner bosses.
OVERHANG_LIMIT = {"shell": 60, "back": 180, "carrier": 40, "keeper": 40, "visor": 10}
COUPON_OVERHANG = {"back": OVERHANG_LIMIT["back"]}  # the back coupon has the same ledges as the real back
TOL = dict(tolerance=0.04, angularTolerance=0.15)

rows, failed = [], []


def report(variant, what, ok, value):
    rows.append((variant, what, "pass" if ok else "FAIL", value))
    if not ok:
        failed.append((variant, what, value))
    print(f"[{'pass' if ok else 'FAIL'}] {variant}: {what}: {value}")


def overlap(a, b):
    i = a.intersect(b)
    return sum(s.Volume() for s in i.solids().vals()) if i.vals() else 0.0


def mesh(shape):
    verts, tris = shape.val().tessellate(TOL["tolerance"], TOL["angularTolerance"])
    m = trimesh.Trimesh([v.toTuple() for v in verts], tris, process=True)
    return m


def unsupported_area(m, limit_deg=50):
    """Area of downward faces that lean more than limit_deg from vertical and are off the bed, mm^2."""
    nz = m.face_normals[:, 2]
    low = m.triangles[:, :, 2].min(axis=1)
    mask = (nz < -math.sin(math.radians(limit_deg))) & (low > 0.05)
    return m.area_faces[mask].sum(), mask


def check(variant, p, parts, elec):
    L = n.Layout(p)
    every = {**parts, **elec}
    for name, s in parts.items():
        ok = s.solids().size() == 1 and s.val().isValid()
        report(variant, f"{name}: one valid solid", ok, f"{s.val().Volume() / 1000:.1f} cm3")
    clashes = [(a, b, round(v, 2)) for a, b in itertools.combinations(every, 2) if (v := overlap(every[a], every[b])) > 0.01]
    report(variant, f"no overlap among {len(every)} parts", not clashes, clashes or "0 mm3")

    # Slide the loaded sled out backwards and look for collisions on the way.
    sled = parts["back"].union(parts["keeper"])
    cargo = [elec[k] for k in ("charger", "esp32", "booster", "battery", "switch", "diode", "plugs", "battery_lead")]
    fixed = [parts["shell"], parts["carrier"], elec["sensor"], elec["display"]]
    worst = 0
    for dy in (1, 3, 6, 9, 12, 16, 20, 25, 30, 40, 50):
        for moving in [sled, *cargo]:
            m = moving.translate((0, dy, 0))
            worst = max(worst, *(overlap(m, f) for f in fixed))
    report(variant, "sled slides out without touching", worst < 0.01, f"{worst:.2f} mm3")

    # Each board must be stopped in every direction within 0.8 mm, or it would rattle or fall out.
    loose = [f"{k} {d}" for k in ("charger", "esp32", "booster") for d in ((.8, 0, 0), (-.8, 0, 0), (0, .8, 0), (0, -.8, 0), (0, 0, .8), (0, 0, -.8))
             if overlap(elec[k].translate(d), sled) < 0.02]
    report(variant, "boards are held on all six sides", not loose, "; ".join(loose) or "charger, esp32, booster")

    bend = elec["plugs"].val().BoundingBox().ymin - (L.carrier_y[1] + 0.3 + p.sensor.thickness + p.sensor.above)
    report(variant, "room left behind the plugs after their wires bend", bend >= 4, f"{bend:.1f} mm")
    gap = L.sled_front - 2.0 - (L.carrier_y[1] + 0.3 + p.sensor.thickness + p.sensor.above)
    report(variant, "wiring space between sensor and sled", gap >= 6, f"{gap:.1f} mm")
    over = L.batt_z[1] - L.batt_z[0] - p.battery_t
    report(variant, "battery free height for swelling", over >= 0.1 * p.battery_t, f"{over:.1f} mm")

    # Stand it on a desk.
    shell = parts["shell"]
    tilt = -p.lean_deg
    whole = mesh(shell.rotate((0, 0, 0), (1, 0, 0), tilt))
    base = whole.vertices[whole.vertices[:, 2] < whole.vertices[:, 2].min() + 0.15]
    flat = np.ptp(base[:, 1])
    report(variant, "foot is flat on the desk", flat > 30, f"{np.ptp(base[:, 0]):.0f} x {flat:.0f} mm contact")
    # Weights in grams: PLA with 3 walls and 15% infill is about 60% solid. Boards are estimates.
    grams = {"battery": 10, "charger": 4, "esp32": 3, "booster": 1, "sensor": 2, "display": 5}
    items = [(parts[k].val().Volume() / 1000 * 1.24 * 0.6, parts[k]) for k in parts] + [(g, elec[k]) for k, g in grams.items()]
    total = sum(w for w, _ in items)
    com = sum(np.array(cq.Shape.centerOfMass(s.val()).toTuple()) * w for w, s in items) / total
    a = math.radians(tilt)
    cy, cz = com[1] * math.cos(a) - com[2] * math.sin(a), com[1] * math.sin(a) + com[2] * math.cos(a)
    height = cz - whole.vertices[:, 2].min()
    back = math.degrees(math.atan2(base[:, 1].max() - cy, height))
    front = math.degrees(math.atan2(cy - base[:, 1].min(), height))
    report(variant, "tips over only beyond 20 degrees", min(back, front) > 20,
           f"{back:.0f} deg backwards, {front:.0f} deg forwards, about {total:.0f} g")

    for name, s in parts.items():
        m = mesh(n.for_printing(name, s))
        report(variant, f"{name}: mesh is watertight", m.is_watertight and m.is_winding_consistent,
               f"{len(m.faces)} triangles")
        area, _ = unsupported_area(m)
        size = m.extents
        report(variant, f"{name}: fits a 180 mm bed, overhang area", size.max() < 180 and area < OVERHANG_LIMIT[name],
               f"{size[0]:.0f} x {size[1]:.0f} x {size[2]:.0f} mm, {area:.0f} mm2 steeper than 50 deg")


def export(variant, p, parts, elec):
    for d in ("stl", "step"):
        (OUT / d).mkdir(exist_ok=True)
    for name, s in parts.items():
        if name in SHARED and variant != "classic":
            continue
        if name in ("carrier", "visor") and variant.startswith("cat"):
            continue  # same as the classic part for that display
        stem = f"nudgling-{name}" + ("" if name in SHARED else "-" + variant)
        if name in ("carrier", "visor"):
            stem = f"nudgling-{name}" + ("-1.3in" if "1.3" in variant else "-0.96in")
        flat = n.for_printing(name, s)
        cq.exporters.export(flat, str(OUT / "stl" / f"{stem}.stl"), **TOL)
        cq.exporters.export(flat, str(OUT / "step" / f"{stem}.step"))
    if variant in ("classic", "cat"):
        a = cq.Assembly(name=f"nudgling-{variant}")
        for name, s in {**parts, **elec}.items():
            a.add(s, name=name)
        a.export(str(OUT / "step" / f"assembly-{variant}.step"))


def coupons(only_check):
    for name, s in n.coupons().items():
        ok = s.solids().size() == 1 and s.val().isValid()
        m = mesh(s)
        area, _ = unsupported_area(m)
        size = m.extents
        report("fit test", name, ok and m.is_watertight and m.is_winding_consistent and area < COUPON_OVERHANG.get(name, 60),
               f"{size[0]:.0f} x {size[1]:.0f} x {size[2]:.0f} mm, {m.volume / 1000:.1f} cm3, {area:.0f} mm2 steeper than 50 deg")
        if not only_check:
            cq.exporters.export(s, str(OUT / "stl" / f"fit-test-{name}.stl"), **TOL)
            cq.exporters.export(s, str(OUT / "step" / f"fit-test-{name}.step"))


def main():
    only_check = "--check" in sys.argv
    for variant, p in VARIANTS.items():
        parts, elec = n.printed_parts(p), n.electronics(p)
        check(variant, p, parts, elec)
        if not only_check:
            export(variant, p, parts, elec)
    coupons(only_check)
    if not only_check:
        for f in sorted((OUT / "stl").glob("*.stl")):
            m = trimesh.load(f)
            step = cq.importers.importStep(str(OUT / "step" / f"{f.stem}.step"))
            solid = sum(s.Volume() for s in step.solids().vals())
            same = step.solids().size() == 1 and abs(solid - m.volume) < 0.01 * solid
            report("files", f"{f.name} is closed, and the STEP file has the same volume", m.is_watertight and same, f"{m.volume / 1000:.1f} cm3")
        lines = ["# Digital fit report", "", "Written by `cad/build.py`. These checks run on the CAD model, with stand-ins for the",
                 "bought parts. **Nothing here has been printed or test-fitted yet.**", "",
                 "| Variant | Check | Result | Value |", "|---|---|---|---|"]
        lines += [f"| {v} | {w} | {r} | {x} |" for v, w, r, x in rows]
        (OUT / "fit-report.md").write_text("\n".join(lines) + "\n")
    print(f"\n{len(rows)} checks, {len(failed)} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
