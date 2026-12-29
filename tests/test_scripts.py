#!/usr/bin/env python3
"""Tests of the checking scripts themselves: a check that cannot fail is worth nothing.

    python tests/test_scripts.py
"""
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
SKIP = shutil.ignore_patterns(".git", ".pio", "build", "dist", "__pycache__")


def run(folder, **env):
    r = subprocess.run([sys.executable, "scripts/check_docs.py"], cwd=folder, capture_output=True, text=True, env={**os.environ, **env})
    return r.returncode, r.stdout + r.stderr


class CheckDocs(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.zip = pathlib.Path(self.tmp.name) / "nudgling-main"      # what "Download ZIP" gives you
        shutil.copytree(ROOT, self.zip, ignore=SKIP)

    def tearDown(self):
        self.tmp.cleanup()

    def test_passes_in_a_downloaded_zip(self):
        code, out = run(self.zip)
        self.assertEqual(code, 0, out)
        self.assertIn("from folder", out)
        self.assertNotIn("[pass] 0 pages", out)

    def test_finds_a_broken_link_in_a_zip(self):
        with open(self.zip / "docs/roadmap.md", "a") as f:
            f.write("\n[gone](nowhere.md)\n")
        code, out = run(self.zip)
        self.assertEqual(code, 1)
        self.assertIn("broken link nowhere.md", out)

    def test_works_without_git(self):
        code, out = run(self.zip, PATH=str(self.zip))
        self.assertEqual(code, 0, out)

    def test_zip_inside_another_repository(self):
        subprocess.run(["git", "init", "-q", self.tmp.name], check=True)
        code, out = run(self.zip)
        self.assertEqual(code, 0, out)
        self.assertIn("from folder", out)

    def test_fails_when_the_pages_are_missing(self):
        for f in self.zip.rglob("*.md"):
            if f.name != "power-budget.md":
                f.unlink()
        code, _ = run(self.zip)
        self.assertNotEqual(code, 0)

    def change(self, page, old, new):
        """Changes one file, and expects the check to fail."""
        p = self.zip / page
        text = p.read_text()
        self.assertIn(old, text, page)
        p.write_text(text.replace(old, new, 1))
        code, out = run(self.zip)
        self.assertEqual(code, 1, f"{page} was changed and nobody noticed")
        p.write_text(text)
        return out

    def test_the_usb_rule_cannot_be_weakened(self):
        rule = "Switch the battery power OFF before you connect USB to the ESP32"
        for page in ("README.md", "hardware/README.md", "docs/troubleshooting.md", "docs/validation-checklist.md", "SECURITY.md",
                     "hardware/schematics/nudgling-boost.kicad_sch", "examples/NudglingPet/config.h"):
            self.assertIn("USB rule", self.change(page, rule, "Be careful with USB"))
        self.assertIn("contradicts", self.change("docs/build-guide.md", "### Both versions", "You can plug in USB at any time.\n\n### Both versions"))

    def test_the_version_is_the_same_everywhere(self):
        self.change("library.properties", "0.1.0-alpha", "0.2.0")
        self.change("CHANGELOG.md", "## 0.1.0-alpha", "## 0.0.9")

    def test_the_alpha_cannot_claim_to_be_built(self):
        self.change("docs/releases/v0.1.0-alpha.md", "Nobody has built one yet.", "It works.")

    def test_notices_a_wrong_price_and_a_wrong_pin(self):
        for page, old, new in (("README.md", "$29 to $43", "$30 to $45"), ("docs/build-guide.md", "| INT1 | 3 |", "| INT1 | 4 |")):
            p = self.zip / page
            text = p.read_text()
            self.assertIn(old, text)
            p.write_text(text.replace(old, new))
            code, _ = run(self.zip)
            self.assertEqual(code, 1, f"{page} was changed and nobody noticed")
            p.write_text(text)


if __name__ == "__main__":
    unittest.main()
