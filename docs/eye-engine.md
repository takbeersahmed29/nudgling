# Eye engine

`EyeAnimator` draws a pair of eyes into a 128 x 64 `Canvas`. It is plain C++11-style code with no dependencies and no memory allocation, and it works without the rest of Nudgling.

```cpp
#include <NudglingCore.h>
nudgling::EyeAnimator eyes;
nudgling::Canvas canvas;

eyes.update(nowMs);   // any millisecond clock. Never blocks
canvas.clear();
eyes.draw(canvas);    // canvas.data() is 1024 bytes in SSD1306 page order
```

Call `update()` as often as you draw. The result does not depend on the frame rate.

## What it can do

| Call | Effect |
|---|---|
| `setExpression(e)`, `setExpression(e, ms)` | Morphs to an expression. Calling it mid-morph continues smoothly. |
| `lookAt(x, y)` | Moves the gaze, -1 to 1. +x is right, +y is down. |
| `lookAt(x, y, Eye::Left)` | One eye only |
| `blink()`, `blink(Eye::Right)` | Blink or wink |
| `blink(Eye::Both, 3.0f)` | Slow, theatrical blink |
| `setAutoBlink(false)` | Stops random blinking |
| `setSquint(0.5f)` | Narrows the eyes, on top of any expression |
| `setConfig(cfg)` | Size, spacing, corner radius, speed, timing |

## Expressions

An `Expression` holds two `EyeShape`s and a few extras. Shapes are relative to the configured eye size.

| Field | Meaning | Try |
|---|---|---|
| `width`, `height`, `radius` | Multipliers | Surprised: height 1.28 |
| `outward`, `down` | Offset in pixels | Sad: down 4 |
| `topInner`, `topOuter` | How far the upper lid closes at the nose and ear sides, 0 to 1 | Angry: inner 0.52. Sad: outer 0.46 |
| `bottomInner`, `bottomOuter` | The same for the lower lid | |
| `topArc`, `bottomArc` | Curves the lid in the middle | Happy: bottomArc 0.42 |

"Inner" and "outer" are relative to the nose, so one shape works for both eyes. The extras are `style` (solid or spiral), `tremble`, `bounce`, `bouncePeriodMs`, `blinkRate` and `snore`.

## How it draws

Each eye is drawn column by column. For every column, the engine finds where the rounded corner and the two lids start and end, and fills the pixels between them. That is one short calculation per column instead of one per pixel, which suits the ESP32-C3, because it has no floating-point unit.

`OledDisplay::show()` compares the new frame with the last one and sends only the changed part of each row. A full frame takes about 26 ms at 400 kHz.
