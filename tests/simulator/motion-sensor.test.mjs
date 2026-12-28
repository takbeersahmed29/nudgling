// The phone's motion sensor, with a pretend browser.  node --test tests/simulator/*.mjs
// SPDX-License-Identifier: MIT
import { test } from "node:test";
import assert from "node:assert/strict";
import { PhoneMotion } from "../../simulator/src/motion-sensor.js";

/** A window that counts listeners and has a clock that tests can move. */
function browser(answer, navigator = { userAgent: "Android" }) {
  const listeners = [], timers = new Map();
  let id = 0;
  const env = {
    navigator,
    DeviceMotionEvent: class {},
    addEventListener: (type, fn) => listeners.push([type, fn]),
    removeEventListener: (type, fn) => {
      const i = listeners.findIndex(([t, f]) => t === type && f === fn);
      if (i >= 0) listeners.splice(i, 1);
    },
    setTimeout: (fn) => (timers.set(++id, fn), id),
    clearTimeout: (i) => timers.delete(i),
  };
  if (answer) env.DeviceMotionEvent.requestPermission = answer;
  const readings = [], states = [];
  const phone = new PhoneMotion({ env, onReading: (r) => readings.push(r), onState: (s, m) => states.push([s, m]) });
  const shake = (x = 0, y = 9.81, z = 0) =>
    [...listeners].forEach(([, fn]) => fn({ accelerationIncludingGravity: { x, y, z } }));
  const timeUp = () => [...timers.values()].forEach((fn) => fn());
  return { phone, listeners, readings, states, shake, timeUp, timers };
}

test("readings arrive in g while it is on, and stop when it is switched off", async () => {
  const b = browser();
  await b.phone.start();
  b.shake();
  assert.equal(b.phone.state, "on");
  assert.deepEqual(b.readings, [{ x: 0, y: 1, z: 0 }]);
  const [[, stale]] = b.listeners;
  b.phone.stop();
  assert.equal(b.listeners.length, 0);
  assert.equal(b.readings.at(-1), null);
  stale({ accelerationIncludingGravity: { x: 1, y: 1, z: 1 } }); // an event that was already on its way
  assert.equal(b.readings.at(-1), null, "a late event must not switch it on again");
});

test("switching on and off many times never adds a second listener", async () => {
  const b = browser();
  for (let i = 0; i < 20; i++) {
    await b.phone.toggle();
    b.phone.start(); // an impatient second tap
    assert.equal(b.listeners.length, 1);
    b.shake();
    b.phone.toggle();
    assert.equal(b.listeners.length, 0);
    assert.equal(b.timers.size, 0);
  }
  assert.equal(b.readings.filter(Boolean).length, 20, "one reading per event");
});

test("asks first where needed, and turns the sign around on Apple devices only", async () => {
  const devices = [
    [{ userAgent: "Mozilla/5.0 (iPhone; CPU iPhone OS 19_0 like Mac OS X)" }, -1],
    [{ userAgent: "Mozilla/5.0 (Macintosh)", platform: "MacIntel", maxTouchPoints: 5 }, -1], // iPad
    [{ userAgent: "Mozilla/5.0 (Linux; Android 16) Chrome/150" }, 1], // Chrome asks for permission too
  ];
  for (const [nav, sign] of devices) {
    const b = browser(async () => "granted", nav);
    await b.phone.start();
    b.shake(0, sign * 9.81);
    assert.equal(b.states[0][0], "asking");
    assert.equal(b.readings[0].y, 1, nav.userAgent);
  }
});

test("refused, or failing with an error: off, with an explanation", async () => {
  for (const [answer, words] of [[async () => "denied", /settings/], [async () => { throw new Error("NotAllowedError"); }, /did not allow/]]) {
    const b = browser(answer);
    await b.phone.start();
    assert.equal(b.phone.state, "off");
    assert.equal(b.listeners.length, 0);
    assert.match(b.states.at(-1)[1], words);
    b.phone.env.DeviceMotionEvent.requestPermission = async () => "granted"; // and it can be tried again
    await b.phone.start();
    assert.equal(b.listeners.length, 1);
  }
});

test("switched off while the question is still open", async () => {
  let reply;
  const b = browser(() => new Promise((r) => (reply = r)));
  const first = b.phone.start();
  b.phone.stop();
  reply("granted");
  await first;
  assert.equal(b.phone.state, "off");
  assert.equal(b.listeners.length, 0);
});

test("no sensor, or empty events: gives up and says so", async () => {
  const b = browser();
  await b.phone.start();
  b.shake(null, null, null);
  assert.equal(b.phone.state, "waiting");
  assert.equal(b.readings.length, 0);
  b.timeUp();
  assert.equal(b.phone.state, "off");
  assert.equal(b.listeners.length, 0);
  assert.match(b.states.at(-1)[1], /No readings/);
});
