# Enclosure

![Exploded view](renders/exploded.jpg)

*CAD render. Nobody has printed this yet, so expect to adjust something.*

## Measure before you print

Cheap modules with the same name come in different sizes. Compare yours with this drawing first:

![Sizes to check](drawings/measure.svg)

If something differs by more than 0.3 mm, change it in [`cad/params.py`](cad/params.py) and [rebuild](#change-the-design).

**Header pins:** jumper wire plugs do not fit inside.

- **SuperMini:** headers that are already soldered may stay. Cut the pins flush with the black plastic underneath, and solder thin wires to the joints on top.
- **Display and motion sensor:** cut the pins to 2 mm stubs and solder wires to them.
- **MiniBoost:** solder wires straight into its holes.

## Test the fit first

![Fit tests](renders/coupons.jpg)

These small prints are cut out of the real parts, so they fit exactly as the real parts will. Together they take less than two hours.

| Print | Tests |
|---|---|
| Display, [0.96"](stl/fit-test-display-0.96in.stl) or [1.3"](stl/fit-test-display-1.3in.stl) | Board in its frame, picture centred in the window |
| [Back](stl/fit-test-back.stl) | Charger, SuperMini, both USB plugs with their plastic bodies, switch, and how the back prints |
| [Booster](stl/fit-test-booster.stl) | MiniBoost in its slot |
| [Fasteners](stl/fit-test-fasteners.stl) | Which pilot hole suits your M2 screws: 1.6, 1.7 (used), 1.8 or 1.9 mm, marked with one to four notches. And a hole with a recess for the head |
| [Carrier](stl/nudgling-carrier-0.96in.stl) | Motion sensor and zip tie. This is the real part, and quick to print |

If a fit is wrong, note the difference in your [build report](../docs/validation-checklist.md).

## Files to print

| Part | 0.96" display | 1.3" display | Supports |
|---|---|---|---|
| Shell | [classic](stl/nudgling-shell-classic.stl) or [cat](stl/nudgling-shell-cat.stl) | [classic](stl/nudgling-shell-classic-1.3in.stl) or [cat](stl/nudgling-shell-cat-1.3in.stl) | None |
| Visor | [visor](stl/nudgling-visor-0.96in.stl) | [visor](stl/nudgling-visor-1.3in.stl) | None |
| Display carrier | [carrier](stl/nudgling-carrier-0.96in.stl) | [carrier](stl/nudgling-carrier-1.3in.stl) | None |
| Back and sled | [back](stl/nudgling-back.stl) | same | None |
| Keeper | [keeper](stl/nudgling-keeper.stl) | same | None |

The STL files are already turned the right way up: shell face down, back plate flat on the bed. STEP versions are in [`step/`](step), including two full assemblies with stand-ins for the electronics.

**Settings:** 0.4 mm nozzle, 0.2 mm layers, 3 walls, 15% infill. PLA is fine for a desk. Use PETG if it will sit in the sun or a warm car. Print the back with a **5 mm brim**: it is tall, and the slicer warns that it could come loose. The total is about 48 g of plastic and 5 hours.

"Supports: none" is what the design aims for. PrusaSlicer agrees for every file ([report](slicer-report.md)), but **no printer has confirmed it yet**. If yours struggles, please tell us where.

## Assembly

![Dimensions and section](drawings/overall.svg)

1. **Test the electronics outside the shell first.** Opening it again is easy, but finding a fault in there is not.
2. Clean the four pilot holes in the shell's corners by driving a screw in and out once.
3. Tie the LIS3DH to the back of the carrier with the zip tie: **Y arrow up, chip facing the back**. Add a thin piece of double-sided tape so it cannot rattle. A loose sensor feels taps badly.
4. Lay the display into its frame behind the window, screen first, header at the top.
5. Fit the carrier over it with four M2 x 6 screws. Tighten until the display stops moving, and no further. OLED glass cracks easily.
6. Press the switch into its pocket in the back plate, lever through the slot.
7. Slide the boards into the sled from the front, sockets first: charger in the middle, ESP32 above it on the side marked `>_`, MiniBoost next to it with its holes towards the front. It stops against the end of its slot. The simple version has no MiniBoost, so that slot stays empty.
8. Lay the diode, in its heat-shrink tubing, between the two upper boards. Screw the keeper across the front with two M2 x 6 screws. It stops the boards sliding when you push in a USB plug.
9. Stick the battery under the lowest shelf with foam tape, between the two side walls, leads towards the front. **No screw, solder joint or sharp edge may touch it.** The shell has a rounded stop in front of it. Leave the space above the cell free: it needs room to swell a little.
10. Leave about 60 mm of wire between the sled and the carrier so the sled can come out. The wires fold into the 9 mm behind the sensor. Bend them gently behind the two battery plugs, where there is the least room (5 mm). Slide the sled in, and check that no wire is pinched or pulls on a plug.
11. Close the back with four M2 x 8 screws.
12. Glue the visor to the front, centred on the window.
13. Put a small sticker next to the port marked `>_`: **battery off first**. Switch the battery power OFF before you connect USB to the ESP32, and keep it off until USB is unplugged. [Why](../hardware/README.md#before-you-connect-usb-to-the-esp32).

To take it apart, remove the four back screws and pull the sled out.

![The sled](renders/inside.jpg)

## Change the design

The model is a [CadQuery](https://cadquery.readthedocs.io) script, so a changed number moves everything that depends on it.

```sh
cd enclosure/cad
pip install -r requirements.txt
python build.py          # exports STL and STEP, and runs the fit checks
python build.py --check  # only the checks
python slice_check.py    # slices every STL, needs PrusaSlicer
python drawings.py       # updates the drawings
```

| To change | Edit in `params.py` |
|---|---|
| Display | `OLED_096`, or add another `Display` |
| Board sizes | `charger`, `esp`, `booster`, `sensor` |
| Battery | `battery_w`, `battery_l`, `battery_t`. Keep `battery_swell` at 10% of the thickness or more. |
| Tight or loose fits | `board_gap`, `slot_extra`, `plate_gap` |
| Screws | `screw_pilot`, `screw_clear`, `screw_head` |
| Walls, corners, tilt | `wall`, `corner`, `lean_deg` (also set `faceLeanDeg` in `config.h`) |
| Style | `ears`, or add your own shape in `shell()` |

`build.py` looks for overlaps between all 16 parts, including plugs and the bend of their wires, slides the sled out in steps, and checks that every board is held on all sides. It also checks clearances, stability, mesh quality and overhangs. The latest result is in [`fit-report.md`](fit-report.md). It stops you from making a design that cannot work. It cannot know what size your modules really are.
