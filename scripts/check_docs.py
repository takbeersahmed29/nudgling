#!/usr/bin/env python3
"""Checks that the documentation agrees with the code. Needs only Python.

    python scripts/check_docs.py              local checks
    python scripts/check_docs.py --external   also tries every web link
"""
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "hardware"))
import design  # noqa: E402
import power_budget  # noqa: E402

errors = []


def check(ok, message):
    if not ok:
        errors.append(message)


def read(p):
    return (ROOT / p).read_text(encoding="utf-8")


files = subprocess.run(["git", "ls-files", "-co", "--exclude-standard"], cwd=ROOT, capture_output=True, text=True).stdout.split("\n")
pages = [f for f in files if f.endswith(".md")]


def anchors(text):
    out = set()
    for h in re.findall(r"^#+\s+(.*)$", re.sub(r"```.*?```", "", text, flags=re.S), flags=re.M):
        h = re.sub(r"\[([^\]]*)\]\([^)]*\)|[`*]", lambda m: m[1] or "", h).strip().lower()
        out.add(re.sub(r"[^\w\- ]", "", h).replace(" ", "-"))
    return out


# Links between files, and to headings.
external = set()
for page in pages:
    text = re.sub(r"```.*?```", "", read(page), flags=re.S)
    for link in re.findall(r"\]\(([^)\s]+)\)", text) + re.findall(r'(?:src|href)="([^"]+)"', text):
        if link.startswith(("http:", "https:")):
            external.add(link)
            continue
        path, _, anchor = link.partition("#")
        target = (ROOT / page).parent / path if path else ROOT / page
        check(target.exists(), f"{page}: broken link {link}")
        if anchor and target.exists() and target.suffix == ".md":
            check(anchor in anchors(target.read_text()), f"{page}: no heading for {link}")

# Pins: connection table, sketch, header defaults, guides and examples.
want = {"pinSda": "SDA", "pinScl": "SCL", "pinMotionInt": "INT1"}
for version, nets in design.VERSIONS.items():
    for field, net in want.items():
        pin = next(p for r, p in nets[net] if r == "U3")
        for f in ("examples/NudglingPet/config.h", "src/app/NudglingApp.h"):
            m = re.search(rf"{field} = (\d+)", read(f))
            check(m and m[1] == pin, f"{f}: {field} should be {pin} ({version} version)")
        check(f"| GPIO{pin} |" in read("hardware/README.md"), f"hardware/README.md: GPIO{pin} is missing from the pin table")
        check(re.search(rf"^\| {net} \| {pin} \|$", read("docs/build-guide.md"), re.M), f"build-guide.md: {net} should go to {pin}")
for f in files:
    if f.endswith(".ino"):
        for sda, scl in re.findall(r"Wire\.begin\((\d+), (\d+)", read(f)):
            check((sda, scl) == ("6", "7"), f"{f}: uses pins {sda} and {scl}")

# Generated tables, and settings that exist in two places.
check(power_budget.tables() in read("hardware/power-budget.md"), "power-budget.md is out of date: run power_budget.py --write")
lean = re.search(r"lean_deg: float = ([\d.]+)", read("enclosure/cad/params.py"))[1]
sketch = re.search(r"faceLeanDeg = ([\d.]+)", read("examples/NudglingPet/config.h"))[1]
check(float(lean) == float(sketch), f"faceLeanDeg is {sketch} in the sketch, but the enclosure leans {lean}")

# Numbers quoted in the text.
names = re.findall(r'Expression k\w+\{\s*"(\w+)",', read("src/core/Expression.cpp"))
for f in ("README.md", "docs/build-guide.md", "CHANGELOG.md"):
    check(f"{len(names)} " in read(f), f"{f}: should mention {len(names)} expressions")
unit = sum(read(f"tests/{n}").count("\nTEST(") for n in ("test_eyes.cpp", "test_motion.cpp", "test_behavior.cpp"))
check(f"{unit} unit tests" in read("docs/testing.md"), f"testing.md: there are {unit} unit tests")
fit = read("enclosure/fit-report.md")
check("FAIL" not in fit, "fit-report.md contains a failed check")
check(f"{fit.count('| pass |')} CAD checks" in read("docs/testing.md"), f"testing.md: there are {fit.count('| pass |')} CAD checks")

# Every example is documented, built and in CI.
for d in sorted((ROOT / "examples").iterdir()):
    env = re.search(rf"\[env:(\w+)\]\ncustom_example = {d.name}\n", read("platformio.ini"))
    check(env, f"platformio.ini does not build {d.name}")
    if env:
        check(f"-e {env[1]}" in read(".github/workflows/ci.yml"), f"CI does not build {env[1]}")

# Nothing private or oversized.
secret = re.compile(r"ghp_\w{20}|github_pat_\w{20}|AKIA[0-9A-Z]{16}|\bsk-[A-Za-z0-9-]{24}|-----BEGIN [A-Z ]*PRIVATE KEY|/Users/\w+|/home/claude")
for f in filter(None, files):
    p = ROOT / f
    if p.is_file():
        check(p.stat().st_size < 5_000_000, f"{f} is larger than 5 MB")
        if f != "scripts/check_docs.py" and p.suffix not in (".png", ".gif", ".pdf", ".stl"):
            check(not secret.search(p.read_text(encoding="utf-8", errors="ignore")), f"{f} may contain something private")

if "--external" in sys.argv:
    for link in sorted(external):
        code = subprocess.run(["curl", "-sL", "-o", "/dev/null", "-m", "20", "-A", "Mozilla/5.0", "-w", "%{http_code}", link],
                              capture_output=True, text=True).stdout
        print(code, link)

print("\n".join(f"[FAIL] {e}" for e in errors) or f"[pass] {len(pages)} pages, {len(external)} external links, pins, tables and examples agree")
sys.exit(bool(errors))
