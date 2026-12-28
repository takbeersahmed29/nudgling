#!/usr/bin/env python3
"""Builds the browser simulator into one self-contained file: simulator/dist/index.html

    pip install ziglang==0.13.0      (provides the C++ to WebAssembly compiler)
    python scripts/build_simulator.py
"""
import base64
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC, DIST = ROOT / "simulator/src", ROOT / "simulator/dist"


def build_wasm():
    DIST.mkdir(parents=True, exist_ok=True)
    out = DIST / "nudgling.wasm"
    cmd = [sys.executable, "-m", "ziglang", "c++", "-target", "wasm32-wasi", "-mexec-model=reactor", "-O2",
           "-std=c++17", "-fno-exceptions", "-fno-rtti",
           "-nostdlib++", "-nostdinc++", "-Wno-invalid-offsetof", "-Wall", "-Wextra", "-s", f"-I{ROOT / 'src'}",
           "-o", str(out), str(SRC / "bindings.cpp"), *map(str, sorted((ROOT / "src/core").glob("*.cpp")))]
    subprocess.run(cmd, check=True)
    return out.read_bytes()


def bundle(wasm):
    html = (SRC / "index.html").read_text()
    css = (SRC / "style.css").read_text()
    modules = "\n".join(re.sub(r"^export ", "", (SRC / f).read_text(), flags=re.M) for f in ("engine.js", "motion-sensor.js"))
    ui = re.sub(r"^import .*?;\n", "", (SRC / "ui.js").read_text(), flags=re.M | re.S)
    js = f'const WASM = "{base64.b64encode(wasm).decode()}";\n{modules}\n{ui}'
    for old, new in (("/*CSS*/", css), ("/*JS*/", js)):
        assert html.count(old) == 1, old
        html = html.replace(old, new)
    (DIST / "index.html").write_text(html)


if __name__ == "__main__":
    wasm = build_wasm()
    if (SRC / "ui.js").exists():
        bundle(wasm)
    print(f"wasm {len(wasm) / 1024:.0f} kB, page {(DIST / 'index.html').stat().st_size / 1024:.0f} kB"
          if (DIST / "index.html").exists() else f"wasm {len(wasm) / 1024:.0f} kB")
