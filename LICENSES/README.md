# Licensing

| What | License | In short |
|---|---|---|
| `src/`, `examples/`, `simulator/`, `tests/`, `scripts/`, and the Python files in `hardware/` and `enclosure/cad/` | [MIT](../LICENSE) | Use it anywhere. Keep the notice. |
| Schematics, wiring diagrams, STL, STEP and drawings in `hardware/` and `enclosure/` | [CERN-OHL-P-2.0](CERN-OHL-P-2.0.txt) | Make, modify and sell it. Keep the notices. |
| Documentation and images | [CC-BY-4.0](CC-BY-4.0.txt) | Reuse it with credit. |

All three are permissive, so you may use Nudgling in closed or commercial projects.

**Third-party code.** The firmware contains none. It uses the Arduino core for ESP32 (LGPL-2.1 and Apache-2.0), which your build tool downloads. The `AdafruitGfxEyes` example uses Adafruit GFX and Adafruit SSD1306 (BSD).

**Not derived from RoboEyes or esp32-eyes.** Both are GPL-3.0. Nudgling's eye engine was written from scratch so that it could be MIT, and no code was copied from them. Please do not paste GPL code into a contribution.
