#!/usr/bin/env python3
"""Collects the files for a GitHub release in build/release. Publishes nothing.

    python scripts/build_simulator.py && python scripts/make_release.py

The files are the same, byte for byte, for the same sources. There is no ready-made firmware among
them on purpose: every build needs its own config.h, and the build guide belongs with it.
"""
import hashlib
import pathlib
import re
import shutil
import sys
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "build/release"
VERSION = re.search(r'NUDGLING_VERSION "([^"]+)"', (ROOT / "src/core/Version.h").read_text())[1]
NOTES = ROOT / f"docs/releases/v{VERSION}.md"

sys.path.insert(0, str(ROOT / "hardware"))
import design  # noqa: E402

READ_ME = f"""Nudgling {VERSION}. Designed and simulated, NOT yet built, printed or measured by anyone.

{design.USB_RULE}
This applies to every USB port, powered or not.

Build guide, sources and what is verified:
https://github.com/takbeersahmed29/nudgling/tree/v{VERSION}

Hardware and enclosure: CERN-OHL-P-2.0, see the license file. Provided without any warranty.
"""


def pack(name, patterns):
    files = sorted({f for p in patterns for f in ROOT.glob(p)})
    if not files:
        sys.exit(f"{name}: nothing to pack")
    with zipfile.ZipFile(OUT / name, "w", zipfile.ZIP_DEFLATED) as z:
        entries = [("READ-ME-FIRST.txt", READ_ME.encode()), ("CERN-OHL-P-2.0.txt", (ROOT / "LICENSES/CERN-OHL-P-2.0.txt").read_bytes())]
        for path, data in entries + [(f.relative_to(ROOT).as_posix(), f.read_bytes()) for f in files]:
            info = zipfile.ZipInfo(path, (2026, 1, 1, 0, 0, 0))      # a fixed date keeps the file reproducible
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            z.writestr(info, data)
    return len(files)


page = ROOT / "simulator/dist/index.html"
if not page.exists():
    sys.exit("Build the simulator first: python scripts/build_simulator.py")
if not NOTES.exists():
    sys.exit(f"{NOTES.relative_to(ROOT)} is missing")
shutil.rmtree(OUT, ignore_errors=True)
OUT.mkdir(parents=True)
shutil.copy(page, OUT / f"nudgling-{VERSION}-simulator.html")
pack(f"nudgling-{VERSION}-enclosure.zip", ["enclosure/stl/*.stl", "enclosure/step/*.step", "enclosure/drawings/*.svg", "enclosure/*.md"])
pack(f"nudgling-{VERSION}-hardware.zip", ["hardware/schematics/*", "hardware/diagrams/*.svg", "hardware/*.md", "docs/validation-checklist.md"])
sums = "".join(f"{hashlib.sha256(f.read_bytes()).hexdigest()}  {f.name}\n" for f in sorted(OUT.iterdir()))
(OUT / "SHA256SUMS.txt").write_text(sums)
for f in sorted(OUT.iterdir()):
    print(f"{f.stat().st_size / 1000:8.0f} kB  {f.name}")
