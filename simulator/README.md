# Simulator

[Open it](https://takbeersahmed29.github.io/nudgling/). It works on phones, and there it can use the phone's own motion sensor.

## The same code as the firmware

`src/bindings.cpp` compiles everything in [`../src/core`](../src/core) to a 43 kB WebAssembly module. The page contains no second version of the eyes, the motion detection or the personalities. A test feeds identical input to the native and the WebAssembly builds and compares the pixels.

The page adds a body: it moves the pet, works out what an accelerometer would feel, and passes that to `MotionDetector` 100 times a second.

## What it cannot tell you

- The movement buttons play **invented, tidy signals**. A real hand is messier.
- Taps are reported directly, as the LIS3DH's own tap detector would. That detector is not simulated.
- Sleep turns the picture off but does not model current, wake-up time or a reboot.
- Colours, brightness and viewing angle depend on your display.

So a gesture that works here may still need different thresholds on hardware.

## Build it

```sh
pip install ziglang==0.13.0
python scripts/build_simulator.py     # writes simulator/dist/index.html, one self-contained file
node --test tests/simulator/*.mjs
python tests/simulator/test_page.py   # needs playwright
```
