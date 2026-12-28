#!/usr/bin/env python3
"""Makes the README images from the real engine. Build tests/ first.

    pip install pillow playwright
    python scripts/make_images.py       (set CHROME to use an installed browser)
"""
import asyncio
import os
import pathlib
import re
import subprocess

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
RENDER = ROOT / "build/tests/render_frames"
SCREEN, LIT = (11, 12, 20), (240, 246, 255)


def frame_image(fb, cell, gap=1):
    im = Image.new("RGB", (128 * cell, 64 * cell), SCREEN)
    for y in range(64):
        for x in range(128):
            if fb[x + (y // 8) * 128] >> (y & 7) & 1:
                im.paste(LIT, (x * cell, y * cell, (x + 1) * cell - gap, (y + 1) * cell - gap))
    return im


def svg_pixels(fb):
    """The lit pixels as merged horizontal runs."""
    d = []
    for y in range(64):
        x = 0
        while x < 128:
            if fb[x + (y // 8) * 128] >> (y & 7) & 1:
                x0 = x
                while x < 128 and fb[x + (y // 8) * 128] >> (y & 7) & 1:
                    x += 1
                d.append(f"M{x0} {y}h{x - x0}v1h{x0 - x}z")
            x += 1
    return "".join(d)


def still(name):
    return subprocess.run([RENDER, "still", name], capture_output=True, check=True).stdout


def logo():
    (ASSETS / "logo.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 48"><title>Nudgling</title>'
        '<rect x="2" y="3" width="44" height="42" rx="13" fill="#f2ab27"/><rect x="7" y="11" width="34" height="24" rx="7" fill="#0b0c14"/>'
        '<rect x="13" y="19" width="8" height="9" rx="2.5" fill="#fff"/><rect x="26" y="15" width="9" height="15" rx="3.2" fill="#fff"/></svg>\n')


def expressions():
    names = re.findall(r'Expression k\w+\{\s*"(\w+)",', (ROOT / "src/core/Expression.cpp").read_text())
    cols, w, h = 5, 256, 170
    rows = -(-len(names) // cols)
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {cols * w} {rows * h}" font-family="Inter, Helvetica, Arial, sans-serif">'
           "<title>All built-in expressions</title>"]
    for i, n in enumerate(names):
        x, y = i % cols * w + 8, i // cols * h + 8
        out.append(f'<rect x="{x}" y="{y}" width="240" height="126" rx="16" fill="#0b0c14"/>'
                   f'<path transform="translate({x + 6} {y + 6}) scale(1.78)" fill="#f0f6ff" d="{svg_pixels(still(n))}"/>'
                   f'<text x="{x + 120}" y="{y + 148}" text-anchor="middle" font-size="18" fill="#767ca0">{n}</text>')
    (ASSETS / "expressions.svg").write_text("\n".join(out) + "</svg>\n")
    print(len(names), "expressions")


def demo():
    raw = subprocess.run([RENDER, "demo"], capture_output=True, check=True).stdout
    frames = [frame_image(raw[i:i + 1024], 4).quantize(4) for i in range(0, len(raw), 1024)]
    frames[0].save(ASSETS / "demo.gif", save_all=True, append_images=frames[1:], duration=40, loop=0, optimize=False)
    print(len(frames), "frames,", (ASSETS / "demo.gif").stat().st_size // 1024, "kB")


BANNER = """<style>*{margin:0;box-sizing:border-box}body{width:1280px;height:%(h)dpx;background:#e3e6f1;overflow:hidden;position:relative;
font-family:Quicksand,Nunito,Inter,system-ui,sans-serif;color:#1c1f36}
.desk{position:absolute;left:0;right:0;bottom:0;height:%(d)dpx;background:#b9bfd8}
.t{position:absolute;left:84px;top:%(t)dpx;width:600px}h1{font-size:112px;letter-spacing:-3px;line-height:1;font-weight:700}
p{font-size:33px;line-height:1.3;margin-top:22px;font-weight:500}
.pet{position:absolute;right:120px;bottom:%(b)dpx;width:380px;height:330px;border-radius:92px 92px 78px 78px;background:#f2ab27;border-bottom:16px solid #cf8a10;display:grid;place-items:center}
.v{width:322px;height:196px;border-radius:42px;background:#0b0c14;display:grid;place-items:center}
.s{position:absolute;right:140px;bottom:%(sb)dpx;width:340px;height:24px;border-radius:50%%;background:#0b0c14;opacity:.25}</style>
<div class=desk></div><div class=t><h1>Nudgling</h1><p>A little desk companion that notices when you nudge it.</p></div>
<div class=s></div><div class=pet><div class=v><svg width=300 height=150 viewBox="0 0 128 64"><path fill="#f0f6ff" d="%(eyes)s"/></svg></div></div>"""


async def banners():
    from playwright.async_api import async_playwright
    async with async_playwright() as p:
        b = await p.chromium.launch(executable_path=os.environ.get("CHROME"), args=["--no-sandbox"])
        for name, h in (("banner", 480), ("social-preview", 640)):
            pg = await b.new_page(viewport={"width": 1280, "height": h})
            pad = (h - 480) // 2
            await pg.set_content(BANNER % dict(h=h, d=110 + pad, t=118 + pad, b=66 + pad, sb=56 + pad, eyes=svg_pixels(still("curious"))))
            await pg.screenshot(path=ASSETS / f"{name}.png")
        # Simulator preview for the README.
        pg = await b.new_page(viewport={"width": 1240, "height": 760})
        await pg.goto((ROOT / "simulator/dist/index.html").as_uri())
        await pg.wait_for_selector("html[data-ready]")
        await pg.wait_for_timeout(1500)
        await pg.click("[data-do=shake]")
        await pg.wait_for_timeout(1900)
        await pg.screenshot(path=ASSETS / "simulator.png")
        await b.close()


if __name__ == "__main__":
    ASSETS.mkdir(exist_ok=True)
    logo()
    expressions()
    demo()
    asyncio.run(banners())
