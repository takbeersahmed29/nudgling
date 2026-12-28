# Contributing

Thank you for helping. You do not need the hardware for most of this, and small contributions are welcome.

## Good first contributions

| Task | Hardware? | Where |
|---|---|---|
| Add a facial expression | No | [Steps below](#add-an-expression) |
| Write a personality | No | [Steps below](#add-a-personality) |
| Improve a simulated hand movement | No | `simulator/src/engine.js`, `GESTURES` |
| Design a new body style | No, a printer helps | `enclosure/cad/nudgling.py`, see `ears` |
| Record real shakes, taps and lifts | LIS3DH | Type `stream` in the console and attach the log to an issue |
| Try the build guide on your parts | Yes | Open a *Build report* issue |
| Measure voltages, current and fit | Yes, and a meter | [Validation checklist](docs/validation-checklist.md) |
| Support another display or accelerometer | Yes | `src/drivers/` |

Real recordings and measurements are worth the most right now. The thresholds were chosen without any.

## Set up

The core needs only a C++17 compiler and CMake:

```sh
cmake -S tests -B build/tests && cmake --build build/tests
./build/tests/nudgling_tests            # everything
./build/tests/nudgling_tests motion     # only tests with "motion" in the name
./build/tests/nudgling_app_tests        # application and drivers on a simulated board
```

For the simulator, `pip install ziglang==0.13.0`, then `python scripts/build_simulator.py` and open `simulator/dist/index.html`. For the firmware, install [PlatformIO](https://platformio.org) and run `pio run -e pet`.

## Add an expression

1. Open the [simulator](https://takbeersahmed29.github.io/nudgling/), choose **Face maker**, and move the sliders until you like it.
2. Copy the numbers into `src/core/Expression.cpp`, next to the others. Add it to `kAll` there, and declare it in `Expression.h`.
3. Run the tests. They check that each face is visible, stays on screen and differs from the others.
4. Run `python scripts/make_images.py` to update the picture in the README, or say in the pull request that you could not.

The simulator picks the new face up by itself.

## Add a personality

1. Copy one in `src/core/Personality.cpp`. Start from `sunny()` and change what is different.
2. Declare it in `Personality.h`, add it to `byIndex()` and increase `kCount`.
3. Add a button in `simulator/src/index.html`.
4. Give every event a reaction, or explain in a comment why it ignores one.

## Rules of the code

- `src/core/` must not include Arduino headers, allocate memory or block. This is what lets it run in the browser.
- Take the time as a parameter. Never call `millis()` in the core.
- A behaviour change needs a test. A bug fix needs a test that failed before.
- Format C++ with `clang-format` (the settings are in the repository).
- Change wiring in `hardware/design.py`, then run `check_design.py` and the two `make_*.py` scripts. Do not edit the generated diagrams.
- Change dimensions in `enclosure/cad/params.py`, then run `build.py` and `slice_check.py --write`. All checks must pass.
- Anything that lets the pet sleep needs a test in `tests/test_app.cpp` for what happens when it fails.
- Never claim that something works on hardware unless you tried it. Say what you tried it on.

## Pull requests

Keep each one to a single topic and describe how you tested it. CI runs the tests, builds every example and checks the documentation. AI tools are fine if you have read, understood and tested what you submit; please mention it.

By contributing you agree that your work is published under the licenses in [LICENSES](LICENSES/README.md). You will be credited in the release notes. Participation is covered by the [code of conduct](CODE_OF_CONDUCT.md).
