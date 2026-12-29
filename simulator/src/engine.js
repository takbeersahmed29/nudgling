// Loads the firmware core (compiled to WebAssembly) and gives it a body to feel with.
// Nothing here draws or decides anything about behaviour: that is all C++ in ../../src/core.
// SPDX-License-Identifier: MIT

export const SAMPLE_MS = 10; // the firmware samples its accelerometer at 100 Hz
const G = { x: 0, y: 1, z: 0 };

export async function loadCore(bytes) {
  const stub = new Proxy({}, { get: () => () => 0 });
  const { instance } = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: stub, env: stub });
  const x = instance.exports;
  x._initialize?.();
  return x;
}

/** Rotates "up" by roll (clockwise, degrees) and pitch (leaning towards you, degrees). */
export function upVector(rollDeg, pitchDeg) {
  const r = (rollDeg * Math.PI) / 180, p = (pitchDeg * Math.PI) / 180;
  return { x: -Math.sin(r) * Math.cos(p), y: Math.cos(r) * Math.cos(p), z: -Math.sin(p) };
}

const ease = (t) => t * t * (3 - 2 * t);

// Synthetic movements: t in ms -> pose {roll, pitch, lift} plus extra acceleration {ax, ay, az} in g.
// These are idealised, not recordings of a real hand.
export const GESTURES = {
  shake: { ms: 900, at: (t) => ({ ax: 1.8 * Math.sin((2 * Math.PI * 5 * t) / 1000) }) },
  pickup: {
    ms: 3200,
    at: (t) => {
      const k = t < 500 ? ease(t / 500) : t > 2600 ? 1 - ease((t - 2600) / 600) : 1;
      const tremor = t > 100 && t < 3000 ? 0.13 : 0;
      return {
        lift: k, roll: -16 * k * Math.cos(t / 700), pitch: 10 * k,
        ax: tremor * Math.sin(t / 23), ay: tremor * Math.sin(t / 31 + 1) + (t < 250 ? 0.35 : 0),
      };
    },
  },
  flip: {
    ms: 4200,
    at: (t) => {
      const k = t < 700 ? ease(t / 700) : t > 3400 ? 1 - ease((t - 3400) / 800) : 1;
      return { roll: 180 * k, lift: 0.7 * k, ax: 0.05 * Math.sin(t / 27) };
    },
  },
};

export class Simulator {
  constructor(core, seed = (Math.random() * 2 ** 31) | 1) {
    this.core = core;
    this.now = 1000;
    this.due = 0; // time that has passed but is shorter than a step
    this.pose = { roll: 0, pitch: 0, lift: 0 };
    this.manual = { roll: 0, pitch: 0 };
    this.push = { x: 0, y: 0, z: 0 }; // extra acceleration from dragging, g
    this.gesture = null;
    this.external = null; // reading from a phone's own sensor
    this.listeners = [];
    this.last = { ...G };
    this.seen = 0;
    core.init(seed);
  }

  text(ptr) {
    const mem = new Uint8Array(this.core.memory.buffer);
    let end = ptr;
    while (mem[end]) end++;
    return new TextDecoder().decode(mem.subarray(ptr, end));
  }
  get face() { return this.text(this.core.face()); }
  get mood() { return this.text(this.core.mood()); }
  get faces() { return Array.from({ length: this.core.faceCount() }, (_, i) => this.text(this.core.faceName(i))); }

  onReaction(fn) { this.listeners.push(fn); }
  play(name) { this.gesture = { ...GESTURES[name], name, start: this.now }; }
  tap() { this.core.tap(this.now); }

  /** Advances simulated time in 10 ms steps, as the firmware's loop does. What is left over counts next time. */
  advance(ms) {
    for (this.due += ms; this.due >= SAMPLE_MS; this.due -= SAMPLE_MS) this.step();
  }

  step() {
    this.now += SAMPLE_MS;
    let g = {};
    if (this.gesture) {
      const t = this.now - this.gesture.start;
      if (t >= this.gesture.ms) this.gesture = null;
      else g = this.gesture.at(t);
    }
    this.pose = {
      roll: this.manual.roll + (g.roll ?? 0),
      pitch: this.manual.pitch + (g.pitch ?? 0),
      lift: g.lift ?? 0, shift: g.ax ?? 0,
    };
    let a;
    if (this.external) {
      a = this.external;
    } else {
      const up = upVector(this.pose.roll, this.pose.pitch);
      const n = () => (Math.random() - 0.5) * 0.016;
      a = {
        x: up.x + (g.ax ?? 0) + this.push.x + n(),
        y: up.y + (g.ay ?? 0) + this.push.y + n(),
        z: up.z + (g.az ?? 0) + this.push.z + n(),
      };
    }
    this.last = a;
    this.core.accel(this.now, a.x, a.y, a.z);
    this.core.update(this.now);
    if (this.core.reactions() !== this.seen) {
      this.seen = this.core.reactions();
      const event = this.text(this.core.lastEvent());
      for (const fn of this.listeners) fn({ event, face: this.face, at: this.now });
    }
  }

  /** The 1024-byte framebuffer that the firmware would send to the OLED. */
  frame() {
    const ptr = this.core.render();
    return new Uint8Array(this.core.memory.buffer, ptr, 1024);
  }
}

export const pixel = (fb, x, y) => (fb[x + (y >> 3) * 128] >> (y & 7)) & 1;

// ---------------------------------------------------------------- expression editor
export const SHAPE_FIELDS = [
  ["width", 0.3, 1.6, "Width"], ["height", 0.1, 1.6, "Height"], ["radius", 0, 3, "Roundness"],
  ["outward", -12, 12, "Apart"], ["down", -14, 14, "Down"],
  ["topInner", 0, 1, "Upper lid, nose side"], ["topOuter", 0, 1, "Upper lid, ear side"],
  ["bottomInner", 0, 1, "Lower lid, nose side"], ["bottomOuter", 0, 1, "Lower lid, ear side"],
  ["topArc", -0.6, 0.8, "Upper lid curve"], ["bottomArc", -0.6, 0.8, "Lower lid curve"],
];
export const EXTRA_FIELDS = [
  ["tremble", 0, 4, "Tremble"], ["bounce", 0, 8, "Bounce"],
  ["bouncePeriodMs", 150, 4000, "Bounce period"], ["blinkRate", 0, 4, "Blink rate"],
];

const num = (v) => {
  const r = Math.round(v * 100) / 100;
  return Number.isInteger(r) ? String(r) : `${r}f`;
};

/** C++ source for an expression, ready to paste into a sketch. */
export function toCpp(name, left, right, extra, style = 0) {
  const id = name.replace(/[^a-z0-9]+/gi, " ").trim().replace(/(^|\s)([a-z0-9])/gi, (_, __, c) => c.toUpperCase());
  const ident = /^[0-9]/.test(id) || !id ? `Face${id}` : id;
  const eye = (s) => `{${s.map(num).join(", ")}}`;
  return [
    `const nudgling::Expression k${ident}{`,
    `    "${name.replace(/["\\\n]/g, "")}",`,
    `    ${eye(left)},`,
    `    ${eye(right)},`,
    `    nudgling::EyeStyle::${style & 1 ? "Spiral" : "Solid"}, ${num(extra[0])}, ${num(extra[1])}, ${Math.round(extra[2])}, ${num(extra[3])}${style & 2 ? ", true" : ""}};`,
  ].join("\n");
}
