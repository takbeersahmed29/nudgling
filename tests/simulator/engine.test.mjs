// Runs the WebAssembly core without a browser.  node --test tests/simulator/*.mjs
// SPDX-License-Identifier: MIT
import { test } from "node:test";
import assert from "node:assert/strict";
import { existsSync, readFileSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { loadCore, Simulator, toCpp, upVector } from "../../simulator/src/engine.js";

const root = new URL("../../", import.meta.url).pathname;
const wasm = readFileSync(root + "simulator/dist/nudgling.wasm");
const start = async () => {
  const s = new Simulator(await loadCore(wasm), 5);
  s.log = [];
  s.onReaction((r) => s.log.push(r.event));
  s.advance(3000);
  return s;
};

// Fails, rather than skips, when the native program is missing: a skipped comparison looks like a
// passed one. To leave it out on purpose, set SKIP_PARITY=1. That is not possible in CI.
test("browser and native builds draw the same frames", { skip: !!process.env.SKIP_PARITY && !process.env.CI }, async () => {
  assert.ok(existsSync(root + "build/tests/parity"), "build it first: cmake -S tests -B build/tests && cmake --build build/tests");
  const native = execFileSync(root + "build/tests/parity", { maxBuffer: 1e8 }).toString().trim().split("\n");
  const core = await loadCore(wasm);
  core.init(1234);
  let different = 0, frames = 0;
  for (let i = 1; i <= 6000; i++) {
    const now = 1000 + i * 10;
    const amp = [0.01, 2, 0.2][Math.floor(i / 500) % 3];
    if (i % 1700 === 0) core.tap(now);
    core.accel(now, Math.fround(Math.fround((((i * 37) % 201) - 100) / 100) * Math.fround(amp)), 1, 0);
    core.update(now);
    if (i % 100 === 0) {
      const fb = new Uint8Array(core.memory.buffer, core.render(), 1024);
      const want = Buffer.from(native[frames++], "hex");
      for (let k = 0; k < 1024; k++) for (let b = fb[k] ^ want[k]; b; b &= b - 1) different++;
    }
  }
  assert.equal(frames, native.length);
  // The two maths libraries may round differently in the last bit, which can move an edge pixel.
  assert.ok(different <= frames * 4, `${different} pixels differ over ${frames} frames`);
});

test("every movement button produces the event it is named after", async () => {
  const s = await start();
  s.play("shake"); s.advance(9000);
  assert.ok(s.log.includes("shake"));
  s.log.length = 0; s.play("pickup"); s.advance(9000);
  assert.ok(s.log.includes("pick up") && s.log.includes("put down"));
  assert.ok(!s.log.includes("shake"));
  s.log.length = 0; s.play("flip"); s.advance(12000);
  assert.ok(s.log.includes("upside down") && s.log.includes("righted"), String(s.log));
  s.log.length = 0; s.tap(); s.advance(2000);
  assert.deepEqual(s.log, ["tap"]);
  s.log.length = 0; s.tap(); s.advance(170); s.tap(); s.advance(2000);
  assert.deepEqual(s.log, ["double tap"]);
});

// A frame lasts 8.3 ms on a 120 Hz screen: shorter than one step of the simulated firmware.
for (const hz of [30, 60, 90, 120, 144, 240]) {
  test(`keeps real time on a ${hz} Hz screen, and feels a shake`, async () => {
    const s = await start();
    const from = s.now;
    s.play("shake");
    for (let i = 0; i < 5 * hz; i++) s.advance(1000 / hz);
    assert.ok(Math.abs(s.now - from - 5000) <= 10, `${s.now - from} ms simulated in 5000 ms`);
    assert.ok(s.log.includes("shake"), String(s.log));
  });
}

test("sleeps when ignored, wakes when tapped", async () => {
  const s = await start();
  s.core.sleepTimes(6000, 9000);
  s.advance(12000);
  assert.equal(s.mood, "asleep");
  s.tap(); s.advance(600);
  assert.equal(s.mood, "reacting");
});

test("tilt maths: right is right, forwards is down", async () => {
  assert.ok(upVector(30, 0).x < 0 && upVector(0, 30).z < 0);
  assert.ok(Math.abs(Math.hypot(...Object.values(upVector(40, 25))) - 1) < 1e-9);
});

test("face maker writes valid C++ names", () => {
  const e = Array(11).fill(0.5);
  assert.match(toCpp("very smug!", e, e, [0, 0, 400, 1]), /Expression kVerySmug\{/);
  assert.match(toCpp("3 eyes", e, e, [0, 0, 400, 1]), /Expression kFace3Eyes\{/);
  assert.match(toCpp("", e, e, [0, 0, 400, 1]), /Expression kFace\{/);
  assert.match(toCpp('a"b', e, e, [0, 0, 400, 1], 1), /"ab"[\s\S]*Spiral/);
});
