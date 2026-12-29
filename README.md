<p align="center"><img src="assets/banner.png" alt="Nudgling: a little desk companion that notices when you nudge it" width="100%"></p>

<p align="center">
<a href="https://github.com/takbeersahmed29/nudgling/actions/workflows/ci.yml"><img src="https://github.com/takbeersahmed29/nudgling/actions/workflows/ci.yml/badge.svg" alt="CI status"></a>
<img src="https://img.shields.io/badge/code-MIT-blue" alt="Code: MIT"> <img src="https://img.shields.io/badge/hardware-CERN--OHL--P--2.0-blue" alt="Hardware: CERN-OHL-P-2.0">
<img src="https://img.shields.io/badge/status-alpha%2C%20not%20yet%20built-orange" alt="Status: alpha, not yet built">
</p>

Nudgling is an open-source robot pet for your desk. It has animated OLED eyes and an accelerometer. Tap it and it gets curious. Shake it and it gets dizzy; keep shaking and it gets angry. Ignore it and it falls asleep.

**[Try it in your browser](https://takbeersahmed29.github.io/nudgling/)**. The simulator runs the firmware's own C++, compiled to WebAssembly.

<p align="center"><img src="assets/demo.gif" alt="Eyes reacting to a tap, a tilt, a shake and falling asleep" width="512"></p>

> [!IMPORTANT]
> **Alpha: nobody has built one yet.** The firmware compiles and boots in an emulator, the logic is tested, and the enclosure passes digital fit checks. The electronics and the printed parts have not been tested on real hardware. See [what is and is not verified](docs/testing.md).
>
> **If you add a battery:** Switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged. [Why](hardware/README.md#before-you-connect-usb-to-the-esp32).

## What you get

- **A reusable eye engine.** 13 expressions, smooth morphing, blinking, winking and independent gaze. No dependencies, no blocking delays.
- **Motion events from an accelerometer.** Tap, double tap, shake, pick up, put down, tilt and upside down, with filtering and cooldowns.
- **Personalities as plain tables.** Four are included: sunny, grumpy, shy and zoomy. Writing your own takes about ten lines.
- **Careful sleep.** It dims, then light-sleeps, then deep-sleeps, and is meant to wake when you move it. It refuses to sleep until you have shown on your own pet that it does.
- **A parametric enclosure** in CadQuery, with STL and STEP files, two styles, versions for 0.96" and 1.3" displays, and small prints to test the fit first.
- **Wiring you can check.** One table generates the schematics and the wiring diagrams, and a test compares it with the firmware.

<p align="center"><img src="assets/expressions.svg" alt="The 13 built-in expressions" width="760"></p>

## Pick your starting point

| You want to | Start here | You need |
|---|---|---|
| Play with it | [Simulator](https://takbeersahmed29.github.io/nudgling/) | A browser |
| Put the eyes in your own robot | [Eye engine guide](docs/eye-engine.md) | Any board and a 128 x 64 display |
| Invent a face or a personality | [Customization](docs/customization.md) | A browser, then a text editor |
| Build the whole pet | [Build guide](docs/build-guide.md) | About $29 to $43 of electronics, a soldering iron, a 3D printer |
| Help | [Contributing](CONTRIBUTING.md) | Curiosity. Many tasks need no hardware |

## Eyes in 20 lines

```cpp
#include <Nudgling.h>
using namespace nudgling;

OledDisplay oled;
EyeAnimator eyes;
Canvas canvas;
RateGate frame(25);  // 40 fps

void setup() {
  Wire.begin(6, 7, 400000);
  oled.begin();  // finds out whether it is an SSD1306 or an SH1106
  eyes.setExpression(expressions::kHappy);
}

void loop() {
  if (!frame.due(millis())) return;
  eyes.update(millis());
  canvas.clear();
  eyes.draw(canvas);
  oled.show(canvas);  // sends only what changed
}
```

Already using Adafruit's display library? [AdafruitGfxEyes](examples/AdafruitGfxEyes/AdafruitGfxEyes.ino) shows how to combine them.

## Install the firmware

**Arduino IDE:** download this repository as a ZIP, then choose *Sketch > Include Library > Add .ZIP Library*. Open *File > Examples > Nudgling > NudglingPet*. The [build guide](docs/build-guide.md#3-set-up-your-computer) lists the board settings.

**PlatformIO:**

```sh
git clone https://github.com/takbeersahmed29/nudgling && cd nudgling
pio run -e pet -t upload
pio device monitor
```

Every setting is in [`config.h`](examples/NudglingPet/config.h). The serial console accepts `face happy`, `event shake`, `be grumpy` and `status`, so you can try the pet before you connect a sensor.

## The hardware

An ESP32-C3 SuperMini, a 128 x 64 I2C OLED, a LIS3DH accelerometer, a LiPo battery and an Adafruit bq25185 charger. A small booster is there to keep the supply steady as the battery drains. This is a design on paper: nobody has built or measured it. A [simple version](hardware/README.md) without it is there for quick tests.

| | |
|---|---|
| <img src="enclosure/renders/hero.jpg" alt="CAD render of the front"> | <img src="enclosure/renders/back.jpg" alt="CAD render of the back"> |
| <img src="enclosure/renders/styles.jpg" alt="CAD render of the classic and cat bodies"> | <img src="enclosure/renders/inside.jpg" alt="CAD render of the electronics sled"> |

*CAD renders, not photographs.* [Enclosure guide](enclosure/README.md), [wiring](hardware/README.md), [parts list](hardware/bom.md), [battery life estimate](hardware/power-budget.md).

## How it works

```mermaid
flowchart LR
  S[LIS3DH] -->|samples| M[MotionDetector]
  M -->|tap, shake, pick up| B[Behavior]
  P[(Personality table)] --> B
  B -->|expression, gaze| E[EyeAnimator]
  E -->|128 x 64 pixels| D[OLED]
  B -->|mood| W[PowerPolicy]
```

Everything between the sensor and the display is plain C++ without Arduino code. The same source therefore runs on the ESP32, in the unit tests and in the browser. [Architecture](docs/architecture.md).

## Why another desk robot?

There are many good ones, and Nudgling builds on ideas from them. A search in December 2026 did not turn up one that combined motion reactions, a rechargeable battery design, editable CAD, permissively licensed eye code and a way to develop without hardware. [Prior work](docs/design-overview.md#prior-work) compares and credits them.

If you only need eyes on a display and GPL-3.0 suits you, [FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes) is mature and widely used.

## Project status

[Roadmap](docs/roadmap.md) · [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

**How this was made.** Takbeer Ahmed started and maintains the project. Version 0.1.0-alpha (code, CAD, diagrams and documentation) was largely written by an AI assistant, Claude, under his direction. Please review it as you would any new project, and open an issue if something looks wrong.

## License

Code: [MIT](LICENSE). Hardware and enclosure: [CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt). Documentation and images: [CC-BY-4.0](LICENSES/CC-BY-4.0.txt). [Details](LICENSES/README.md).
