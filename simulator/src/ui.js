import { loadCore, Simulator, pixel, SHAPE_FIELDS, EXTRA_FIELDS, toCpp } from "./engine.js";
// Page behaviour: draws the framebuffer, turns pointer movement into acceleration, wires up controls.
// SPDX-License-Identifier: MIT

const $ = (id) => document.getElementById(id);
const core = await loadCore(Uint8Array.from(atob(WASM), (c) => c.charCodeAt(0)));
const sim = new Simulator(core);
globalThis.nudgling = sim; // handy in the browser console, used by the page tests

// ---------------------------------------------------------------- OLED
const TINTS = { white: () => "#f4f8ff", blue: () => "#58b7ff", split: (y) => (y < 16 ? "#ffd23c" : "#4fb0ff") };
const oled = $("oled").getContext("2d");
let tint = "white";
const DISPLAY_OFF_MS = 25000; // PowerConfig::displayOffAfterMs

function paint(ctx, fb, cell, colour, gap) {
  ctx.clearRect(0, 0, 128 * cell, 64 * cell);
  for (let y = 0; y < 64; y++) {
    ctx.fillStyle = colour(y);
    for (let x = 0; x < 128; x++) if (pixel(fb, x, y)) ctx.fillRect(x * cell, y * cell, cell - gap, cell - gap);
  }
}
const screenOff = () => core.asleepFor(sim.now) >= DISPLAY_OFF_MS;

function drawOled() {
  if (screenOff()) return oled.clearRect(0, 0, 640, 320);
  oled.globalAlpha = sim.mood === "asleep" || sim.mood === "drowsy" ? 0.55 : 1;
  paint(oled, sim.frame(), 5, TINTS[tint], $("grid").checked ? 1 : 0);
}

// ---------------------------------------------------------------- accelerometer trace
const trace = $("trace").getContext("2d");
const history = [];
function drawTrace() {
  const { width: w, height: h } = trace.canvas, css = getComputedStyle(document.documentElement);
  trace.clearRect(0, 0, w, h);
  trace.strokeStyle = css.getPropertyValue("--line");
  trace.lineWidth = 1;
  trace.beginPath(); trace.moveTo(0, h / 2); trace.lineTo(w, h / 2); trace.stroke();
  trace.lineWidth = 2.5;
  trace.lineJoin = "round";
  for (const axis of ["x", "y", "z"]) {
    trace.strokeStyle = css.getPropertyValue(`--${axis}`);
    trace.beginPath();
    history.forEach((a, i) => trace.lineTo((i / 299) * w, h / 2 - (Math.max(-2.5, Math.min(2.5, a[axis])) / 2.5) * (h / 2 - 4)));
    trace.stroke();
  }
}

// ---------------------------------------------------------------- holding and dragging
const petEl = $("pet"), deskEl = $("desk");
const METRES_PER_PX = 0.0004, STANDARD_G = 9.81;
const hand = { down: false, x: 0, y: 0, tx: 0, ty: 0, vx: 0, vy: 0, t: 0, far: 0, roll: 0 };

petEl.addEventListener("pointerdown", (e) => {
  petEl.setPointerCapture(e.pointerId);
  Object.assign(hand, { down: true, sx: e.clientX - hand.x, sy: e.clientY - hand.y, tx: hand.x, ty: hand.y, t: performance.now(), far: 0 });
});
petEl.addEventListener("pointermove", (e) => {
  if (!hand.down) return;
  const w = deskEl.clientWidth / 2;
  hand.tx = Math.max(-w, Math.min(w, e.clientX - hand.sx));
  hand.ty = Math.max(-130, Math.min(40, e.clientY - hand.sy));
  hand.far = Math.max(hand.far, Math.hypot(hand.tx - hand.x, hand.ty - hand.y));
});
const drop = (e) => {
  if (!hand.down) return;
  hand.down = false;
  hand.tx = hand.ty = 0;
  if (e.type === "pointerup" && hand.far < 6 && performance.now() - hand.t < 350) nudge("tap");
};
petEl.addEventListener("pointerup", drop);
petEl.addEventListener("pointercancel", drop);

/** Moves the pet towards the pointer and reports the acceleration that this takes. */
function moveHand(dt) {
  const k = 1 - Math.exp(-dt / (hand.down ? 28 : 110));
  const nx = hand.x + (hand.tx - hand.x) * k, ny = hand.y + (hand.ty - hand.y) * k;
  const vx = (nx - hand.x) / dt, vy = (ny - hand.y) / dt; // px per ms
  const toG = (METRES_PER_PX * 1e6) / STANDARD_G; // px/ms^2 -> g
  const cap = (v) => Math.max(-4, Math.min(4, v));
  const ax = cap(((vx - hand.vx) / dt) * toG), ay = cap((-(vy - hand.vy) / dt) * toG);
  Object.assign(hand, { x: nx, y: ny, vx, vy });
  sim.push = hand.down || Math.hypot(vx, vy) > 0.02 ? { x: ax, y: ay, z: 0 } : { x: 0, y: 0, z: 0 };
  hand.roll += (Math.max(-25, Math.min(25, vx * 14)) - hand.roll) * k;
}

// ---------------------------------------------------------------- actions
function nudge(what) {
  $("hint").hidden = true;
  if (what === "sleep") return sim.mood === "asleep" ? core.wake(sim.now) : core.sleepNow(sim.now);
  if (screenOff()) return core.wake(sim.now); // motion wakes the chip before anything else happens
  if (what === "tap") sim.tap();
  else if (what === "double") { sim.tap(); setTimeout(() => sim.tap(), 170); }
  else sim.play(what);
}
$("actions").addEventListener("click", (e) => e.target.dataset.do && nudge(e.target.dataset.do));
document.addEventListener("click", (e) => e.target.dataset?.blink && core.blink(+e.target.dataset.blink));

function radio(id, key, fn) {
  const box = $(id), all = [...box.querySelectorAll("[role=radio]")];
  const pick = (b) => {
    all.forEach((o) => { o.setAttribute("aria-checked", o === b); o.tabIndex = o === b ? 0 : -1; });
    fn(b.dataset[key]);
  };
  all.forEach((b, i) => {
    b.tabIndex = i ? -1 : 0;
    b.addEventListener("click", () => pick(b));
    b.addEventListener("keydown", (e) => {
      const d = { ArrowRight: 1, ArrowDown: 1, ArrowLeft: -1, ArrowUp: -1 }[e.key];
      if (!d) return;
      e.preventDefault();
      const n = all[(i + d + all.length) % all.length];
      n.focus();
      pick(n);
    });
  });
}
function setSleep() {
  const s = +$("sleepAfter").value;
  $("sleepOut").textContent = `${s} s`;
  core.sleepTimes((s * 2000) / 3, s * 1000);
}
radio("who", "who", (i) => { core.personality(+i); setSleep(); });
radio("tint", "tint", (t) => (tint = t));
$("sleepAfter").addEventListener("input", setSleep);
for (const [id, key] of [["tilt", "roll"], ["pitch", "pitch"]])
  $(id).addEventListener("input", (e) => {
    sim.manual[key] = +e.target.value;
    $(`${id}Out`).textContent = `${e.target.value}°`;
  });

// Phones can feed their own sensor straight into the pet.
if (window.DeviceMotionEvent && matchMedia("(pointer: coarse)").matches) {
  $("phone").hidden = false;
  $("phone").addEventListener("click", async () => {
    if (sim.external) { sim.external = null; $("phone").textContent = "Use this phone's motion sensor"; return; }
    const apple = typeof DeviceMotionEvent.requestPermission === "function"; // iOS reports the opposite sign
    if (apple && (await DeviceMotionEvent.requestPermission()) !== "granted") return;
    const s = (apple ? -1 : 1) / STANDARD_G;
    addEventListener("devicemotion", (e) => {
      const a = e.accelerationIncludingGravity;
      if (a?.x != null && $("phone").dataset.on) sim.external = { x: a.x * s, y: a.y * s, z: a.z * s };
    });
    $("phone").dataset.on = "1";
    $("phone").textContent = "Stop using the motion sensor";
  });
}

// ---------------------------------------------------------------- tabs
const tabs = [...document.querySelectorAll("[role=tab]")];
function openTab(t) {
  tabs.forEach((o) => {
    o.setAttribute("aria-selected", o === t);
    o.tabIndex = o === t ? 0 : -1;
    $(o.getAttribute("aria-controls")).hidden = o !== t;
  });
  if (t.id === "t-maker") showCustom();
  else if (maker.showing) { maker.showing = false; core.release(sim.now); }
}
tabs.forEach((t, i) => {
  t.addEventListener("click", () => openTab(t));
  t.addEventListener("keydown", (e) => {
    const d = { ArrowRight: 1, ArrowLeft: -1 }[e.key];
    if (d) { const n = tabs[(i + d + tabs.length) % tabs.length]; n.focus(); openTab(n); }
  });
});

// ---------------------------------------------------------------- faces
let held = -1;
function drawThumbs() {
  // A second pet, so that making thumbnails does not disturb the real one.
  return loadCore(Uint8Array.from(atob(WASM), (c) => c.charCodeAt(0))).then((c2) => {
    sim.faces.forEach((name, i) => {
      const s2 = new Simulator(c2, 3);
      c2.show(i, s2.now, 60000);
      for (let t = 0; t < 1400; t += 10) c2.update((s2.now += 10));
      const b = document.createElement("button"), cv = Object.assign(document.createElement("canvas"), { width: 256, height: 128 });
      b.setAttribute("aria-pressed", "false");
      b.append(cv, name);
      paint(cv.getContext("2d"), s2.frame(), 2, TINTS.white, 0);
      b.addEventListener("click", () => {
        core.release(sim.now);
        held = held === i ? -1 : i;
        if (held >= 0) core.show(i, sim.now, 0);
        [...$("faces").children].forEach((o, j) => o.setAttribute("aria-pressed", j === held));
      });
      $("faces").append(b);
      $("mFrom").add(new Option(name, i));
    });
  });
}

// ---------------------------------------------------------------- sliders
function slider(parent, label, min, max, value, onInput) {
  const el = document.createElement("label");
  el.className = "slider";
  const input = Object.assign(document.createElement("input"), { type: "range", min, max, step: max - min > 100 ? 10 : max - min > 8 ? 1 : 0.02, value });
  const out = document.createElement("output"), text = document.createElement("span");
  text.textContent = label;
  const show = () => (out.textContent = String(Math.round(+input.value * 100) / 100));
  input.addEventListener("input", () => { show(); onInput(+input.value); });
  el.append(text, input, out);
  parent.append(el);
  show();
  return (v) => { input.value = v; show(); };
}
const EYES = [["Width", 10, 56, 36], ["Height", 8, 60, 36], ["Gap", 0, 40, 12], ["Corner radius", 0, 28, 9], ["Speed", 0.2, 3, 1]];
const eyeSet = EYES.map(([n, a, b, v], i) => slider($("eyeSliders"), n, a, b, v, (x) => core.eye(i, x)));
$("eyeReset").addEventListener("click", () => EYES.forEach(([, , , v], i) => { eyeSet[i](v); core.eye(i, v); }));

// ---------------------------------------------------------------- face maker
const maker = { showing: false, eye: "both" };
const shapes = () => new Float32Array(core.memory.buffer, core.customShapes(), 22);
const shapeSet = SHAPE_FIELDS.map(([, min, max, label], f) =>
  slider($("mSliders"), label, min, max, 0, (v) => {
    if (maker.eye !== "1") shapes()[f] = v;
    if (maker.eye !== "0") shapes()[11 + f] = v;
    showCustom();
  }));
const extraSet = EXTRA_FIELDS.map(([, min, max, label], f) =>
  slider($("mSliders"), label, min, max, 0, (v) => { core.customSetExtra(f, v); showCustom(); }));
function syncMaker() {
  const from = maker.eye === "1" ? 11 : 0;
  shapeSet.forEach((set, f) => set(shapes()[from + f]));
  extraSet.forEach((set, f) => set(core.customExtra(f)));
}
function showCustom() {
  const s = [...shapes()];
  $("code").textContent = toCpp($("mName").value || "custom", s.slice(0, 11), s.slice(11), [0, 1, 2, 3].map((f) => core.customExtra(f)), core.customStyle());
  held = -1;
  [...$("faces").children].forEach((o) => o.setAttribute("aria-pressed", "false"));
  maker.showing = true;
  core.release(sim.now);
  core.customShow(sim.now);
}
radio("mEye", "eye", (e) => { maker.eye = e; syncMaker(); });
$("mName").addEventListener("input", showCustom);
$("mFrom").addEventListener("change", (e) => { core.customLoad(+e.target.value); syncMaker(); showCustom(); });
$("copy").addEventListener("click", async () => {
  let ok = true;
  try { await navigator.clipboard.writeText($("code").textContent); }
  catch { getSelection().selectAllChildren($("code")); ok = false; }
  $("copy").textContent = ok ? "Copied" : "Selected. Press Ctrl or Cmd + C";
  setTimeout(() => ($("copy").textContent = "Copy code"), 1800);
});

// ---------------------------------------------------------------- main loop
sim.onReaction(({ event, face }) => ($("felt").textContent = `${event}, so it looks ${face}`));
let last = performance.now(), slow = 0, lastTrace = 0;
function tick(t) {
  const dt = Math.min(100, Math.max(1, t - last));
  last = t;
  moveHand(dt);
  sim.advance(dt);
  while (lastTrace < sim.now) { lastTrace = Math.max(lastTrace, sim.now - 400) + 20; history.push(sim.last); }
  while (history.length > 300) history.shift();

  drawOled();
  drawTrace();
  const p = sim.pose, lift = p.lift * 70 - hand.y;
  const x = hand.x + (p.shift ?? 0) * 14, roll = p.roll + hand.roll;
  petEl.style.transform = `translate(${x}px, ${-p.lift * 70 + hand.y}px) rotate(${roll}deg) perspective(900px) rotateX(${-p.pitch}deg)`;
  $("shadow").style.transform = `translateX(${x}px) scale(${1 - Math.max(0, Math.min(lift, 160)) / 330})`;
  if ((slow += dt) > 120) {
    slow = 0;
    $("mood").textContent = screenOff() ? "asleep, screen off" : sim.mood;
    $("face").textContent = sim.face;
    $("sleepBtn").textContent = sim.mood === "asleep" ? "Wake up" : "Put to sleep";
    $("oled").setAttribute("aria-label", screenOff() ? "Screen off to save power" : `Animated eyes, looking ${sim.face}`);
  }
  requestAnimationFrame(tick);
}
setSleep();
core.customLoad(0);
await drawThumbs();
syncMaker();
document.documentElement.dataset.ready = "1";
requestAnimationFrame(tick);
