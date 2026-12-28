"""Every dimension of the Nudgling enclosure, in millimetres.

Change values here, then run  python build.py  to regenerate all files and re-run the fit checks.

Each part dimension says where it comes from:
    [verified]  read from the manufacturer's own board file or datasheet
    [listed]    taken from a shop or distributor listing
    [typical]   common value for generic modules, which vary. MEASURE YOURS before printing.
"""
from dataclasses import dataclass, field, replace


@dataclass(frozen=True)
class Board:
    width: float      # across the pet, left to right
    length: float     # front to back for boards in the sled, bottom to top for the display
    thickness: float  # bare board
    above: float      # tallest part on the component side
    below: float      # solder joints or trimmed pins on the other side


@dataclass(frozen=True)
class Display:
    name: str
    pcb_w: float
    pcb_h: float
    pcb_t: float
    glass_t: float     # how far the glass stands in front of the board
    glass_w: float
    glass_h: float
    active_w: float
    active_h: float
    active_up: float   # centre of the lit area above the centre of the board


# 0.96" 128x64 (SSD1306/SSD1315). Active area [verified: panel datasheet]. Board 27.3 x 27.8 [listed].
# The offset is derived from the panel drawing and a typical glass position [typical].
OLED_096 = Display("0.96", 27.3, 27.8, 1.2, 1.5, 26.7, 19.3, 21.74, 10.86, 1.5)
# 1.3" 128x64 (SH1106). [typical]
OLED_130 = Display("1.30", 35.4, 33.5, 1.2, 1.6, 34.5, 23.0, 29.42, 14.70, 1.8)


@dataclass(frozen=True)
class Params:
    # ---- Electronics ----
    display: Display = OLED_096
    # Adafruit 6091: 31.75 x 25.40 [verified: Adafruit EagleCAD file rev B1]. Height 7.2 [listed].
    charger: Board = Board(31.75, 25.40, 1.6, 5.6, 2.0)
    charger_usb_x: float = 0.0          # [verified] USB-C centred on the 31.75 mm side
    # ESP32-C3 SuperMini: 22.52 x 18.0 [listed]. It rests on a rib under its middle, so there is room
    # below for soldered headers with their pins cut flush with the black plastic, 2.5 mm tall.
    esp: Board = Board(18.0, 22.52, 1.2, 3.4, 2.6)
    esp_rib_w: float = 5.0
    header_pitch: float = 15.24         # between the two pin rows [listed]
    # Adafruit 4654 MiniBoost: 11.43 x 17.78 [verified: Adafruit EagleCAD file]. 5.6 tall in all [listed].
    booster: Board = Board(11.43, 17.78, 1.6, 4.0, 1.6)
    # LIS3DH: Adafruit 2809 is 25.40 x 17.78 [verified]. Generic modules up to 29 x 20 fit too.
    sensor: Board = Board(25.40, 17.78, 1.6, 2.0, 1.0)
    # LiPo marked 503035 = 5.0 x 30 x 35 nominal, plus room for its wrap and for swelling
    battery_w: float = 35.0
    battery_l: float = 30.0
    battery_t: float = 5.0
    battery_swell: float = 1.3
    battery_side_gap: float = 0.5
    # Slide switch with 8.5 x 3.7 body and 4 mm lever [listed]
    switch_body: tuple = (8.6, 3.8, 3.6)
    switch_slot: tuple = (6.2, 2.4)

    # ---- Shell ----
    inner_w: float = 50.0
    inner_h: float = 38.0
    inner_d: float = 47.0
    wall: float = 2.0
    corner: float = 7.0          # radius of the long edges, outside
    inner_corner: float = 4.0    # and inside; smaller, to make room for the screws
    front_chamfer: float = 1.6   # 45 degrees, so the shell prints face down without support
    lean_deg: float = 8.0        # keep equal to mounting.faceLeanDeg in config.h
    ears: bool = False           # True = cat ears

    # ---- Back plate and sled ----
    back_t: float = 2.4
    plate_gap: float = 0.25      # around the back plate where it drops into the shell
    shelf_t: float = 2.0
    board_gap: float = 0.25      # between a board edge and its slot
    rail: float = 1.1            # wall beside each board slot
    slot_extra: float = 0.35     # slot height beyond the board thickness
    usb_cut: tuple = (9.8, 4.0)
    plug_relief: tuple = (13.0, 8.0)  # shallow pocket for the plug's plastic body
    plug_relief_depth: float = 1.2

    # ---- Fasteners: M2 self-tapping screws ----
    screw_pilot: float = 1.7
    screw_clear: float = 2.3
    screw_head: float = 4.2
    boss_r: float = 2.4

    # ---- Visor ----
    visor_w: float = 45.0
    visor_h: float = 30.0
    visor_t: float = 1.2
    window_margin: float = 0.8   # visor opening beyond the lit area, each side
    window_hidden: float = 1.6   # the shell's own opening is this much larger, so its edge is out of sight

    @property
    def outer_w(self): return self.inner_w + 2 * self.wall
    @property
    def outer_h(self): return self.inner_h + 2 * self.wall
    @property
    def outer_d(self): return self.inner_d + self.wall + self.back_t


CLASSIC = Params()
CAT = replace(CLASSIC, ears=True)
CLASSIC_130 = replace(CLASSIC, display=OLED_130)
CAT_130 = replace(CAT, display=OLED_130)
VARIANTS = {"classic": CLASSIC, "cat": CAT, "classic-1.3in": CLASSIC_130, "cat-1.3in": CAT_130}
