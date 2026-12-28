# Enclosure

![Exploded view](renders/exploded.jpg)

*CAD render. Nobody has printed this yet, so expect to adjust something.*

## Measure before you print

Cheap modules with the same name come in different sizes. Compare yours with this drawing first:

![Sizes to check](drawings/measure.svg)

If something differs by more than 0.3 mm, change it in [`cad/params.py`](cad/params.py) and [rebuild](#change-the-design). To check quickly, print only the carrier and the front 8 mm of the shell.

**Header pins:** inside there is room for 2 mm stubs, not for jumper wire plugs. If your boards already have headers, cut the pins short and solder thin wires to the stubs.

## Files to print

| Part | 0.96" display | 1.3" display | Supports |
|---|---|---|---|
| Shell | [classic](stl/nudgling-shell-classic.stl) or [cat](stl/nudgling-shell-cat.stl) | [classic](stl/nudgling-shell-classic-1.3in.stl) or [cat](stl/nudgling-shell-cat-1.3in.stl) | None |
| Visor | [visor](stl/nudgling-visor-0.96in.stl) | [visor](stl/nudgling-visor-1.3in.stl) | None |
| Display carrier | [carrier](stl/nudgling-carrier-0.96in.stl) | [carrier](stl/nudgling-carrier-1.3in.stl) | None |
| Back and sled | [back](stl/nudgling-back.stl) | same | None |
| Keeper | [keeper](stl/nudgling-keeper.stl) | same | None |

The STL files are already turned the right way up: shell face down, back plate flat on the bed. STEP versions are in [`step/`](step), including two full assemblies with stand-ins for the electronics.

**Settings:** 0.4 mm nozzle, 0.2 mm layers, 3 walls, 15% infill. PLA is fine for a desk. Use PETG if it will sit in the sun or a warm car. Slow the first layers of the back down a little, because its thin shelves grow from them. The total is about 45 cm³ of plastic.

## Assembly

![Dimensions and section](drawings/overall.svg)

1. **Test the electronics outside the shell first.** Opening it again is easy, but finding a fault in there is not.
2. Clean the four pilot holes in the shell's corners by driving a screw in and out once.
3. Tie the LIS3DH to the back of the carrier with the zip tie: **Y arrow up, chip facing the back**. Add a thin piece of double-sided tape so it cannot rattle. A loose sensor feels taps badly.
4. Lay the display into its frame behind the window, screen first, header at the top.
5. Fit the carrier over it with four M2 x 6 screws. Tighten until the display stops moving, and no further. OLED glass cracks easily.
6. Press the switch into its pocket in the back plate, lever through the slot.
7. Slide the boards into the sled from the front, sockets first: charger in the middle, ESP32 above it on the side marked CODE, regulator next to it.
8. Screw the keeper across the front with two M2 x 6 screws. It stops the boards sliding when you push in a USB plug.
9. Stick the battery under the lowest shelf with foam tape, between the two side walls. **No screw, solder joint or sharp edge may touch it.** The shell has a rounded stop in front of it.
10. Leave about 60 mm of wire between the sled and the carrier so the sled can come out. Slide it in, and check that no wire is pinched.
11. Close the back with four M2 x 8 screws.
12. Glue the visor to the front, centred on the window.

To take it apart, remove the four back screws and pull the sled out.

![The sled](renders/inside.jpg)

## Change the design

The model is a [CadQuery](https://cadquery.readthedocs.io) script, so a changed number moves everything that depends on it.

```sh
cd enclosure/cad
pip install -r requirements.txt
python build.py          # exports STL and STEP, and runs the fit checks
python build.py --check  # only the checks
python drawings.py       # updates the drawings
```

| To change | Edit in `params.py` |
|---|---|
| Display | `OLED_096`, or add another `Display` |
| Board sizes | `charger`, `esp`, `regulator`, `sensor` |
| Battery | `battery_w`, `battery_l`, `battery_t`. Keep `battery_swell` at 10% of the thickness or more. |
| Tight or loose fits | `board_gap`, `slot_extra`, `plate_gap` |
| Screws | `screw_pilot`, `screw_clear`, `screw_head` |
| Walls, corners, tilt | `wall`, `corner`, `lean_deg` (also set `faceLeanDeg` in `config.h`) |
| Style | `ears`, or add your own shape in `shell()` |

`build.py` looks for overlaps between all 13 parts, slides the sled out in steps, and checks clearances, stability, mesh quality and overhangs. The latest result is in [`fit-report.md`](fit-report.md). It stops you from making a design that cannot work. It cannot know what size your modules really are.
