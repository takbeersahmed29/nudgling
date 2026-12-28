// Feeds a phone's own accelerometer to the simulator. SPDX-License-Identifier: MIT
//
// The states are "off", "asking" (waiting for permission), "waiting" (no reading yet) and "on".
// There is at most one event listener, and none while the state is "off" or "asking".

const STANDARD_GRAVITY = 9.81;
const NO_DATA_MS = 3000;

/** iPhones and iPads report the opposite sign to everyone else. iPads call themselves Macs. */
const isApplePhone = (nav) =>
  /iP(hone|ad|od)/.test(nav?.userAgent ?? "") || (nav?.platform === "MacIntel" && nav.maxTouchPoints > 1);

export class PhoneMotion {
  /**
   * @param onReading called with {x, y, z} in g, or with null when the sensor is no longer in use
   * @param onState   called with (state, message) after every change
   * @param env       window, or a stand-in for tests
   */
  constructor({ onReading, onState = () => {}, env = globalThis }) {
    Object.assign(this, { onReading, onState, env, state: "off", attempt: 0, timer: 0 });
    this.listener = (e) => this.read(e);
  }

  static available(env = globalThis) { return typeof env.DeviceMotionEvent === "function"; }

  set(state, message = "") {
    this.state = state;
    this.onState(state, message);
  }

  toggle() { return this.state === "off" ? this.start() : this.stop(); }

  async start() {
    if (this.state !== "off") return;
    const attempt = ++this.attempt; // stop() makes this attempt out of date
    const ask = this.env.DeviceMotionEvent?.requestPermission;
    // Not every browser that asks for permission is on an iPhone: Chrome has started to ask too.
    this.sign = isApplePhone(this.env.navigator) ? -1 : 1;
    if (typeof ask === "function") {
      this.set("asking");
      let answer;
      try {
        answer = await ask.call(this.env.DeviceMotionEvent);
      } catch {
        answer = "error"; // for example on a page that is not served over HTTPS
      }
      if (attempt !== this.attempt) return;
      if (answer !== "granted")
        return this.set("off", answer === "denied" ? "Motion access was refused. Allow it in the browser's settings."
          : "The browser did not allow motion access.");
    }
    this.env.addEventListener("devicemotion", this.listener);
    this.timer = this.env.setTimeout(() => this.state === "waiting" && this.stop("No readings arrived from a motion sensor."), NO_DATA_MS);
    this.set("waiting");
  }

  stop(message = "") {
    ++this.attempt;
    this.env.clearTimeout(this.timer);
    this.env.removeEventListener("devicemotion", this.listener);
    if (this.state === "off") return;
    this.set("off", message);
    this.onReading(null);
  }

  read(event) {
    if (this.state !== "waiting" && this.state !== "on") return;
    const a = event.accelerationIncludingGravity;
    if (![a?.x, a?.y, a?.z].every(Number.isFinite)) return; // some browsers send empty events
    if (this.state === "waiting") {
      this.env.clearTimeout(this.timer);
      this.set("on");
    }
    const s = this.sign / STANDARD_GRAVITY;
    this.onReading({ x: a.x * s, y: a.y * s, z: a.z * s });
  }
}
