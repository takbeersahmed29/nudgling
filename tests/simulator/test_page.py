#!/usr/bin/env python3
"""Drives the built simulator page in a real browser.

    pip install playwright==1.63.0 && playwright install chromium
    python tests/simulator/test_page.py            (set CHROME to use an installed browser)
    python tests/simulator/test_page.py --url https://...   tests a published page instead
"""
import functools
import http.server
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import threading

from playwright.sync_api import sync_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
passed = 0


def check(what, ok, detail=""):
    global passed
    print(("[ ok ] " if ok else "[FAIL] ") + what, detail if not ok else "")
    if not ok:
        sys.exit(1)
    passed += 1


def phone_sensor(browser, url, problems):
    """The motion sensor button, on emulated phones that send their own events."""
    iphone = "Mozilla/5.0 (iPhone; CPU iPhone OS 19_0 like Mac OS X) AppleWebKit/605.1.15 Mobile/15E148 Safari/604.1"
    for name, agent, sign in (("Android", None, 1), ("iPhone", iphone, -1)):
        context = browser.new_context(viewport={"width": 390, "height": 844}, has_touch=True, is_mobile=True, user_agent=agent)
        page = context.new_page()
        page.on("pageerror", lambda e: problems.append(str(e)))
        page.add_init_script("""
            window.live = 0;
            const add = window.addEventListener, remove = window.removeEventListener;
            window.addEventListener = function (t, ...a) { if (t === "devicemotion") live++; return add.call(this, t, ...a); };
            window.removeEventListener = function (t, ...a) { if (t === "devicemotion" && live) live--; return remove.call(this, t, ...a); };
            window.move = (g) => dispatchEvent(new DeviceMotionEvent("devicemotion", {accelerationIncludingGravity: {x: 0, y: g * 9.81, z: 0}}));
            DeviceMotionEvent.requestPermission = async () => "granted";
        """)
        page.goto(url)
        page.wait_for_selector("html[data-ready]")
        button = page.locator("#phone")
        for i in range(3):
            button.tap()
            page.wait_for_function("live > 0")
            page.evaluate(f"move({sign})")
            check(f"{name}: the pet feels the phone, round {i + 1}", page.evaluate("Math.abs(nudgling.external?.y - 1) < 1e-9 && live === 1"))
            button.tap()
            page.evaluate(f"move({sign})")
            check(f"{name}: off means off, round {i + 1}", page.evaluate("nudgling.external === null && live === 0"))
        check(f"{name}: the button shows its state", button.get_attribute("aria-pressed") == "false" and "Use this" in button.inner_text())
        page.evaluate("DeviceMotionEvent.requestPermission = async () => 'denied'")
        button.tap()
        page.wait_for_function("document.querySelector('#phoneNote').textContent.includes('refused')")
        check(f"{name}: a refusal is explained", page.evaluate("live === 0"))
        page.evaluate("DeviceMotionEvent.requestPermission = async () => 'granted'")
        button.tap()
        page.wait_for_function("document.querySelector('#phoneNote').textContent.includes('No readings')", timeout=8000)
        check(f"{name}: a silent sensor is noticed", page.evaluate("live === 0 && nudgling.external === null"))
        context.close()


def screen_rates(browser, url, problems):
    """The pet must live in real time, whatever the refresh rate of the screen."""
    for hz in (30, 60, 120, 240):
        page = browser.new_page()
        page.on("pageerror", lambda e: problems.append(str(e)))
        # Frames at an exact rate, whatever the test machine can draw. The page sees only the time stamps.
        page.add_init_script("""
            let frame = null, clock = performance.now();
            window.requestAnimationFrame = (f) => { frame = f; return 1; };
            window.play = (ms, hz) => { for (const end = clock + ms; clock < end; ) { clock += 1000 / hz; const f = frame; frame = null; f?.(clock); } };
        """)
        page.goto(url)
        page.wait_for_selector("html[data-ready]")
        page.evaluate(f"play(1000, {hz})")
        page.click("[data-do=shake]")
        took = page.evaluate(f"(() => {{ const from = nudgling.now; play(3000, {hz}); return nudgling.now - from; }})()")
        check(f"{hz} Hz screen: runs in real time", abs(took - 3000) <= 30, f"{took} ms simulated in 3000 ms")
        check(f"{hz} Hz screen: feels a shake", page.inner_text("#felt").startswith("shake,"), page.inner_text("#felt"))
        page.close()


def serve_build(folder):
    """Serves the local build from a sub-path, as GitHub Pages does. A link that starts with "/" would fail here."""
    shutil.copytree(ROOT / "simulator/dist", pathlib.Path(folder) / "nudgling")
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=folder)
    http.server.SimpleHTTPRequestHandler.log_message = lambda *a: None
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return f"http://127.0.0.1:{server.server_port}/nudgling/"


def main():
    site = tempfile.TemporaryDirectory()
    # A published page needs no local build.
    url = sys.argv[sys.argv.index("--url") + 1] if "--url" in sys.argv else serve_build(site.name)
    print("testing", url)

    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=os.environ.get("CHROME"), args=["--no-sandbox"])
        page = browser.new_page(viewport={"width": 1240, "height": 800})
        problems = []
        page.on("console", lambda m: problems.append(m.text) if m.type in ("error", "warning") else None)
        page.on("pageerror", lambda e: problems.append(str(e)))
        page.on("requestfailed", lambda r: problems.append(r.url))
        page.goto(url)
        page.wait_for_selector("html[data-ready]")

        def wait(expr, what, ms=9000):
            try:
                page.wait_for_function(expr, timeout=ms)
                check(what, True)
            except Exception:
                check(what, False, page.inner_text(".readout"))

        def reset():
            page.evaluate("nudgling.gesture=null; nudgling.core.init(9); nudgling.seen=0; nudgling.advance(3000)")

        wait("document.querySelector('#mood').textContent==='idle'", "starts idle")
        for button, event in (("shake", "shake"), ("pickup", "pick up"), ("flip", "upside down"),
                              ("tap", "tap"), ("double", "double tap")):
            reset()
            page.click(f"[data-do={button}]")
            wait(f"document.querySelector('#felt').textContent.startsWith('{event},')", f"button: {button}")
        reset()
        page.click("[data-do=sleep]")
        wait("document.querySelector('#mood').textContent==='asleep'", "sleep button")
        page.evaluate("nudgling.advance(26000)")
        wait("document.querySelector('#mood').textContent==='asleep, screen off'", "screen turns off while asleep")
        page.click("[data-do=sleep]")
        wait("document.querySelector('#mood').textContent==='reacting'", "wake button")

        reset()
        box = page.locator("#pet").bounding_box()
        cx, cy = box["x"] + box["width"] / 2, box["y"] + box["height"] / 2
        page.mouse.click(cx, cy)
        wait("document.querySelector('#felt').textContent.startsWith('tap,')", "tapping the pet itself")
        reset()
        page.mouse.move(cx, cy)
        page.mouse.down()
        for i in range(24):
            page.mouse.move(cx + (110 if i % 2 else -110), cy, steps=3)
            page.wait_for_timeout(45)
        page.mouse.up()
        wait("nudgling.core.reactions()>0", "dragging it around is felt")

        reset()
        page.evaluate("const t=document.querySelector('#tilt'); t.value=45; t.dispatchEvent(new Event('input'))")
        page.wait_for_timeout(1500)
        lit = """() => {const f=nudgling.frame(); let l=0,r=0;
                 for(let y=0;y<64;y++)for(let x=0;x<128;x++)if(f[x+(y>>3)*128]>>(y&7)&1)x<64?l++:r++; return [l,r]}"""
        left, right = page.evaluate(lit)
        check("tilting right moves the eyes right", right > left, f"{left} {right}")
        page.evaluate("const t=document.querySelector('#tilt'); t.value=0; t.dispatchEvent(new Event('input'))")

        for i, name in enumerate(("Sunny", "Grumpy", "Shy", "Zoomy")):
            page.click(f"[data-who='{i}']")
        check("personality buttons", page.get_attribute("[data-who='3']", "aria-checked") == "true")

        page.click("#t-faces")
        names = page.locator("#faces button").all_inner_texts()
        check("all faces listed", len(names) == 13, names)
        for i, n in enumerate(names):
            page.locator("#faces button").nth(i).click()
            page.wait_for_function(f"nudgling.face==='{n.strip()}'", timeout=3000)
        check("every face can be shown", True)
        page.locator("#faces button").nth(12).click()
        wait("nudgling.mood==='idle'", "releasing a face returns to normal behaviour")

        page.click("#t-eyes")
        before = sum(page.evaluate(lit))
        page.evaluate("const t=document.querySelector('#eyeSliders input'); t.value=16; t.dispatchEvent(new Event('input'))")
        page.wait_for_timeout(300)
        check("eye width slider", sum(page.evaluate(lit)) < before * 0.75)
        page.click("#eyeReset")

        page.click("#t-maker")
        page.select_option("#mFrom", label="angry")
        page.fill("#mName", "very cross")
        code = page.inner_text("#code")
        check("face maker writes code", "Expression kVeryCross{" in code and "0.52f" in code, code)
        if os.system("g++ --version > /dev/null 2>&1") == 0:
            with tempfile.TemporaryDirectory() as d:
                src = pathlib.Path(d) / "face.cpp"
                src.write_text(f'#include "NudglingCore.h"\n{code}\nconst char* n() {{ return kVeryCross.name; }}\n')
                r = subprocess.run(["g++", "-std=c++17", "-Wall", "-Werror", "-fsyntax-only", f"-I{ROOT / 'src'}", str(src)],
                                   capture_output=True, text=True)
                check("that code compiles", r.returncode == 0, r.stderr)

        for w, h in ((360, 740), (390, 844), (768, 1024), (1920, 1080)):
            page.set_viewport_size({"width": w, "height": h})
            for tab in ("t-play", "t-faces", "t-eyes", "t-maker"):
                page.click("#" + tab)
                over = page.evaluate("document.documentElement.scrollWidth - innerWidth")
                check(f"no sideways scrolling at {w} px, {tab}", over <= 0, str(over))

        phone_sensor(browser, url, problems)
        screen_rates(browser, url, problems)
        page.bring_to_front()

        fps = page.evaluate("""() => new Promise(r => {let n=0; const t=performance.now();
            const f=()=>{n++; performance.now()-t<2000?requestAnimationFrame(f):r(n/2)}; f()})""")
        check("animation keeps up (30+ fps)", fps >= 30, f"{fps} fps")
        check("no console errors or failed requests", not problems, str(problems))
        browser.close()
    print(f"\n{passed} page checks passed")


if __name__ == "__main__":
    main()
