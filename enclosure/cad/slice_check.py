#!/usr/bin/env python3
"""Slices every STL with PrusaSlicer and reports what the slicer thinks about printing it.

    python slice_check.py            needs prusa-slicer (2.7 or newer)
    python slice_check.py --write    also updates ../slicer-report.md

For each part it asks two questions. Without supports: does the slicer find anything unstable or
floating? And with automatic supports: how much would it add, and how high above the bed?
A slicer's opinion is better than a geometry check, but only a real print settles it.
"""
import pathlib
import re
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
STL = HERE.parent / "stl"
SETTINGS = {
    "nozzle-diameter": "0.4", "layer-height": "0.2", "first-layer-height": "0.2", "perimeters": "3", "fill-density": "15%",
    "filament-diameter": "1.75", "bed-shape": "0x0,180x0,180x180,0x180", "gcode-comments": None, "center": "90,90",
}
AUTO = ["--support-material", "--support-material-auto", "--support-material-threshold", "0"]
# Supports up to this height only fill the shallow recesses for the USB plugs and screw heads in the
# back plate, which a printer can bridge.
RECESS = 1.2


def slice_(stl, *extra):
    with tempfile.TemporaryDirectory() as d:
        out = pathlib.Path(d) / "out.gcode"
        args = [a for k, v in SETTINGS.items() for a in ([f"--{k}"] if v is None else [f"--{k}", v])]
        r = subprocess.run(["prusa-slicer", *args, *extra, "-g", str(stl), "-o", str(out)], capture_output=True, text=True)
        if not out.exists():
            sys.exit(f"{stl.name}: {r.stdout}\n{r.stderr}")
        return r.stdout, out.read_text()


def problems(log):
    m = re.search(r"Detected print stability issues:\n(.*?)\n\s*Consider enabling", log, flags=re.S)
    if not m:
        return []
    return [ln.strip() for ln in m[1].splitlines() if ln.strip() and not ln.strip().endswith(".stl")]


def support_top(gcode):
    z = top = 0.0
    kind = ""
    for ln in gcode.splitlines():
        if ln.startswith(";Z:"):
            z = float(ln[3:])
        elif ln.startswith(";TYPE:"):
            kind = ln[6:]
        elif kind.startswith("Support") and ln.startswith("G1") and " E" in ln:
            top = max(top, z)
    return top


rows, failed = [], 0
for stl in sorted(STL.glob("*.stl")):
    log, plain = slice_(stl)
    issues = problems(log)
    top = support_top(slice_(stl, *AUTO)[1])
    grams = float(re.search(r"; filament used \[cm3\] = ([\d.]+)", plain)[1]) * 1.24
    time = re.search(r"estimated printing time \(normal mode\) = (.*)", plain)[1]
    time = re.sub(r" \d+s$", "", time)
    # Poor adhesion is solved by a brim. Anything else means the part needs supports or a new design.
    ok = not [i for i in issues if i != "Low bed adhesion"] and top <= RECESS
    failed += not ok
    wants = "none" if not top else f"up to {top:.1f} mm high" + (", inside shallow recesses" if top <= RECESS else "")
    rows.append((stl.name, "pass" if ok else "FAIL", "; ".join(issues) or "none", wants, f"{grams:.0f} g", time))
    print(f"[{rows[-1][1]}] " + " | ".join(rows[-1][:1] + rows[-1][2:]))

if "--write" in sys.argv:
    version = subprocess.run(["prusa-slicer", "--help"], capture_output=True, text=True).stdout.split()[0].split("+")[0]
    text = ["# Slicer report", "", f"Written by `cad/slice_check.py` with {version}: 0.4 mm nozzle, 0.2 mm layers, 3 walls, 15% infill, no supports.",
            "**This is a simulation. None of these parts has been printed.**", "",
            "| File | Result | Problems found without supports | Supports it would add if asked | PLA | Time |", "|---|---|---|---|---:|---:|"]
    text += ["| " + " | ".join(r) + " |" for r in rows]
    text += ["", "\"Low bed adhesion\" means the part is tall for its footprint. Print it with a 5 mm brim."]
    (HERE.parent / "slicer-report.md").write_text("\n".join(text) + "\n")
print(f"\n{len(rows)} files, {failed} failed")
sys.exit(bool(failed))
