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
import bom  # noqa: E402
import design  # noqa: E402
import power_budget  # noqa: E402

errors = []


def check(ok, message):
    if not ok:
        errors.append(message)


def read(p):
    return (ROOT / p).read_text(encoding="utf-8")


VERSION = re.search(r'NUDGLING_VERSION "([^"]+)"', read("src/core/Version.h"))[1]
RELEASE_NOTES = f"docs/releases/v{VERSION}.md"
GENERATED = {".git", ".pio", "build", "dist", "__pycache__", ".venv", "venv", "node_modules", ".vscode", ".idea"}


def list_files():
    """Files of the project. Asks git, or walks the folder if this is a downloaded ZIP."""
    try:
        top = subprocess.run(["git", "rev-parse", "--show-toplevel"], cwd=ROOT, capture_output=True, text=True)
        # A ZIP unpacked inside some other repository must not be mistaken for that repository.
        if top.returncode == 0 and pathlib.Path(top.stdout.strip()).resolve() == ROOT:
            out = subprocess.run(["git", "ls-files", "-co", "--exclude-standard"], cwd=ROOT, capture_output=True, text=True, check=True)
            return [f for f in out.stdout.split("\n") if f and (ROOT / f).is_file()], "git"
    except (OSError, subprocess.CalledProcessError):
        pass  # git is not installed, or refuses to work here
    found = (p.relative_to(ROOT) for p in sorted(ROOT.rglob("*")) if p.is_file())
    return [p.as_posix() for p in found if not GENERATED & set(p.parts)], "folder"


files, source = list_files()
pages = [f for f in files if f.endswith(".md")]
# A check that looked at nothing must not pass.
for must in ("README.md", "docs/build-guide.md", "hardware/README.md", "enclosure/README.md"):
    check(must in pages, f"{must} was not found, so this check cannot be trusted")
check(len(pages) >= 15 and len(files) >= 100, f"only {len(pages)} pages in {len(files)} files were found")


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

# The USB rule. It protects people's computers, so no page may drop it, weaken it or contradict it.
def flat(f):
    text = read(f).replace("\\n", " ")                                   # line breaks inside schematics
    text = re.sub(r"^\s*(//|>|#)+ ?", " ", text, flags=re.M).replace("*", "")
    return re.sub(r"\s+", " ", text)


SHORT = design.USB_RULE_SHORT.lower()
for f in ("README.md", "SECURITY.md", "CHANGELOG.md", "hardware/README.md", "enclosure/README.md", "docs/build-guide.md",
          "docs/troubleshooting.md", "docs/validation-checklist.md", RELEASE_NOTES, "examples/NudglingPet/config.h",
          "hardware/schematics/nudgling-boost.kicad_sch", "hardware/schematics/nudgling-simple.kicad_sch"):
    check(design.USB_RULE.lower() in flat(f).lower(), f"{f}: the USB rule from hardware/design.py is missing or worded differently")
for f in ("hardware/diagrams/wiring-boost.svg", "hardware/diagrams/wiring-simple.svg", "hardware/schematics/nudgling-boost.kicad_sch",
          "hardware/schematics/nudgling-simple.kicad_sch", "examples/PowerManagement/PowerManagement.ino", "docs/roadmap.md"):
    check(SHORT in flat(f).lower(), f"{f}: should say '{design.USB_RULE_SHORT}'")
# Phrases from earlier versions that made an exception for powered ports, or promised isolation.
for bad in (r"(plug|connect)[^.|]{0,40}usb[^.|]{0,40}at any time", r"live usb port[^.|]{0,40}(wins|safe)", r"nothing flows into it",
            r"usb[^.|]{0,60}cannot reach the (charger|battery)", r"keep usb and battery apart", r"whatever the switch does",
            r"before you connect it to (anything|a computer)[^.|]{0,20}switched off", r"usb port that has no power of its own"):
    for f in files:
        if f.endswith((".md", ".py", ".h", ".cpp", ".ino", ".svg", ".kicad_sch", ".yml", ".html")) and f not in ("scripts/check_docs.py", "tests/test_scripts.py"):
            m = re.search(bad, flat(f), re.I)
            check(not m, f"{f}: contradicts the USB rule: '{m and m[0]}'")

# One version number everywhere.
check(f"version={VERSION}\n" in read("library.properties"), f"library.properties: the version should be {VERSION}")
check(f"\n## {VERSION}\n" in read("CHANGELOG.md"), f"CHANGELOG.md: no section for {VERSION}")
check(f"v{VERSION}" in read(RELEASE_NOTES), f"{RELEASE_NOTES}: should name v{VERSION}")
if "alpha" in VERSION:
    for f in ("README.md", "docs/testing.md", "docs/build-guide.md", "hardware/README.md", RELEASE_NOTES):
        check(re.search(r"nobody has (built|printed)|has been built|without a finished unit", flat(f), re.I), f"{f}: should say that nobody has built one")

# Generated tables, and settings that exist in two places.
check(power_budget.usb_table() in read("hardware/README.md"), "hardware/README.md: the USB table is out of date: run power_budget.py --write")
check(power_budget.tables() in read("hardware/power-budget.md"), "power-budget.md is out of date: run power_budget.py --write")
check(bom.tables() in read("hardware/bom.md"), "bom.md is out of date: run bom.py --write")
for f in ("README.md", "docs/build-guide.md"):
    check(bom.total("boost") in read(f), f"{f}: the parts for the boost version cost {bom.total('boost')}")
for f in pages:
    for low, high in re.findall(r"\$(\d+) to \$(\d+)", read(f)):
        if int(high) > 20:
            check(f"${low} to ${high}" in (bom.total("boost"), bom.total("simple")), f"{f}: ${low} to ${high} is not a total from bom.py")
lean = re.search(r"lean_deg: float = ([\d.]+)", read("enclosure/cad/params.py"))[1]
sketch = re.search(r"faceLeanDeg = ([\d.]+)", read("examples/NudglingPet/config.h"))[1]
check(float(lean) == float(sketch), f"faceLeanDeg is {sketch} in the sketch, but the enclosure leans {lean}")

# Numbers quoted in the text.
names = re.findall(r'Expression k\w+\{\s*"(\w+)",', read("src/core/Expression.cpp"))
for f in ("README.md", "docs/build-guide.md", "CHANGELOG.md"):
    check(f"{len(names)} " in read(f), f"{f}: should mention {len(names)} expressions")
unit = sum(read(f"tests/{n}").count("\nTEST(") for n in ("test_eyes.cpp", "test_motion.cpp", "test_behavior.cpp"))
check(f"{unit} unit tests" in read("docs/testing.md"), f"testing.md: there are {unit} unit tests")
app = read("tests/test_app.cpp").count("\nTEST(")
check(f"{app} application tests" in read("docs/testing.md"), f"testing.md: there are {app} application tests")
fit = read("enclosure/fit-report.md")
check("FAIL" not in fit, "fit-report.md contains a failed check")
sliced = read("enclosure/slicer-report.md")
check("FAIL" not in sliced, "slicer-report.md contains a failed check")
for f in files:
    if f.startswith("enclosure/stl/"):
        check(f"| {pathlib.Path(f).name} |" in sliced, f"slicer-report.md is out of date: {f} is missing. Run slice_check.py --write")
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

print("\n".join(f"[FAIL] {e}" for e in errors) or f"[pass] {len(pages)} pages, {len(external)} external links, pins, tables and examples agree ({len(files)} files, from {source})")
sys.exit(bool(errors))
