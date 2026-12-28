"""Parametric Nudgling enclosure (CadQuery).

Coordinates, seen by the pet: x to its viewer's right, y from the face (0) to the back, z up.
z = 0 is the inside floor. y = 0 is the inside of the front wall.
"""
import math

import cadquery as cq

from params import CLASSIC, CLASSIC_130, Params


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def tube_y(x, z, r, y0, y1):
    """Cylinder along y."""
    return cq.Workplane("XZ", origin=(x, y0, z)).circle(r).extrude(-(y1 - y0))


class Layout:
    """Where everything sits. The solids below and the fit checks both read from here."""

    def __init__(self, p: Params):
        self.p = p
        d = p.display
        # Display stack, from the front wall inwards.
        self.glass_y = (0.2, 0.2 + d.glass_t)
        self.pcb_y = (self.glass_y[1], self.glass_y[1] + d.pcb_t)
        self.oled_z = p.inner_h / 2 - d.active_up        # board centre, so the lit area is centred
        half = d.pcb_h / 2 + 0.4
        self.oled_z = min(max(self.oled_z, half), p.inner_h - half)
        self.active_z = self.oled_z + d.active_up
        self.carrier_y = (self.pcb_y[1] + 0.2, self.pcb_y[1] + 2.4)
        self.carrier_x = p.inner_w / 2 - 2.6                           # screw columns
        self.carrier_z = (8.5, p.inner_h - 8.5)

        # Sled, from the floor up.
        self.back_y = p.inner_d                           # inner face of the back plate
        self.batt_z = (0.5, 0.5 + p.battery_t + p.battery_swell)
        self.shelf_a = (self.batt_z[1] + 0.4, self.batt_z[1] + 0.4 + p.shelf_t)
        self.chg_z = self.shelf_a[1] + p.charger.below + 0.6
        chg_top = self.chg_z + p.charger.thickness + p.charger.above
        self.shelf_b = (chg_top + 0.8, chg_top + 0.8 + p.shelf_t)
        self.esp_z = self.shelf_b[1] + p.esp.below + 0.4
        self.boost_z = self.shelf_b[1] + p.booster.below + 0.4
        edge = 0.6 + p.rail + p.board_gap
        self.esp_x = -p.inner_w / 2 + edge + p.esp.width / 2
        self.boost_x = p.inner_w / 2 - edge - p.booster.width / 2
        self.board_back = self.back_y - 0.5               # rear edge of every board
        self.sled_front = self.board_back - max(p.charger.length, p.esp.length) - 0.3
        self.boost_back = self.sled_front + 0.3 + p.booster.length  # short, so it sits at the front of its slot
        self.web_x = p.inner_w / 2 - 1.0
        self.keeper_z = (self.shelf_a[1] + self.shelf_b[0]) / 2
        self.keeper_x = p.inner_w / 2 - 3.4
        self.back_screws = [(sx * (p.inner_w / 2 - 3.0), z) for sx in (-1, 1) for z in (3.0, p.inner_h - 3.0)]
        self.switch_c = (8.0, p.inner_h - 4.0)
        self.boss_len = 9.0


def shell(p: Params):
    L, d = Layout(p), p.display
    ow, oh, w = p.outer_w, p.outer_h, p.wall
    zc = p.inner_h / 2

    def prism(width, height, y0, y1, r):
        s = cq.Workplane("XZ", origin=(0, y0, zc)).rect(width, height).extrude(-(y1 - y0))
        return s.edges("|Y").fillet(r)

    outer = prism(ow, oh, -w, p.inner_d + p.back_t, p.corner).faces("<Y").edges().chamfer(p.front_chamfer)
    # Wedge foot: thicker at the front, so the face leans back. Its front slopes at 45 degrees,
    # so it prints without support when the shell lies on its face.
    fw = ow - 18
    y0, y1 = -w + p.front_chamfer + 0.4, p.inner_d + p.back_t
    t = math.tan(math.radians(p.lean_deg))
    drop = (y1 - y0 - 0.8) * t / (1 + t)
    foot = (cq.Workplane("YZ", origin=(-fw / 2, 0, 0))
            .polyline([(y0, -w + 0.01), (y1, -w + 0.01), (y1, -w - 0.8), (y0 + 0.8 + drop, -w - 0.8 - drop)]).close().extrude(fw))
    foot = foot.edges("|Z").fillet(2.0)
    body = outer.union(foot)
    if p.ears:
        for s in (-1, 1):
            ear = (cq.Workplane("XZ", origin=(0, -w, 0))
                   .polyline([(s * 7.5, zc + oh / 2 - 3), (s * 23.6, zc + oh / 2 - 9), (s * 21.5, zc + oh / 2 + 11.5)])
                   .close().extrude(-9).edges("|Y").fillet(1.6).faces("<Y").edges().chamfer(0.8))
            body = body.union(ear)

    cavity = prism(p.inner_w, p.inner_h, 0, p.inner_d + p.back_t + 1, p.inner_corner)
    body = body.cut(cavity)

    # The visor frames the picture, so this opening only has to be larger than the visor's.
    m = p.window_margin + p.window_hidden
    ww, wh = d.active_w + 2 * m, d.active_h + 2 * m
    body = body.cut(box(-ww / 2, ww / 2, -w - 1, 1, L.active_z - wh / 2, L.active_z + wh / 2))

    # Ribs that locate the display board, open at the corners and at the top for its header.
    g, t, depth = 0.3, 1.4, L.pcb_y[1] - 0.2
    x, z0, z1 = d.pcb_w / 2 + g, L.oled_z - d.pcb_h / 2 - g, L.oled_z + d.pcb_h / 2 + g
    for s in (-1, 1):
        body = body.union(box(min(s * x, s * (x + t)), max(s * x, s * (x + t)), -0.1, depth, z0 + 5, z1 - 5))
    if z0 - t > 0:
        body = body.union(box(-x + 6, x - 6, -0.1, depth, z0 - t, z0))
    else:
        body = body.union(box(-x + 6, x - 6, -0.1, depth, -0.1, z0))

    # Bosses for the carrier. They reach the wall, which makes them stiff.
    for sx in (-1, 1):
        for z in L.carrier_z:
            boss = tube_y(sx * L.carrier_x, z, p.boss_r, -0.1, L.carrier_y[0])
            body = body.union(boss).cut(tube_y(sx * L.carrier_x, z, p.screw_pilot / 2, 0.4, L.carrier_y[0] + 1))

    # Stop for the battery. Its front slopes at 45 degrees to print without support, and its top
    # edge is rounded because it touches the cell.
    yr = L.back_y - 1.0 - p.battery_l - 0.6
    rib = (cq.Workplane("YZ", origin=(-9, 0, 0)).polyline([(yr, -0.1), (yr, 4), (yr - 1, 4), (yr - 5.1, -0.1)])
           .close().extrude(18).edges("|X").edges(">Z").fillet(0.45))
    body = body.union(rib)

    # Corner bosses for the back plate. Their lead-in is 60 degrees steep: at 45, slicers want support.
    for bx, bz in L.back_screws:
        sx, sz = math.copysign(1, bx), math.copysign(1, bz - zc)
        y1b, y0b = L.back_y, L.back_y - L.boss_len
        # A square column that fills the corner and shrinks into it.
        r, cx, cz = p.boss_r + 0.3, sx * (p.inner_w / 2 + 0.6), zc + sz * (p.inner_h / 2 + 0.6)
        side = abs(cx - bx) + r

        def square(y, size):
            return cq.Workplane("XZ", origin=(cx - sx * size / 2, y, cz - sz * size / 2)).rect(size, size)

        column = square(y1b, side).extrude(L.boss_len)
        lead = square(y0b + 0.01, side).workplane(offset=1.7 * (side - 0.5)).center(sx * (side - 0.5) / 2, sz * (side - 0.5) / 2
                                                                          ).rect(0.5, 0.5).loft(combine=True)
        inside = prism(ow - 1.0, oh - 1.0, -w, y1b + 1, p.corner - 0.5)
        body = body.union(column.union(lead).intersect(inside))
        body = body.cut(tube_y(bx, bz, p.screw_pilot / 2, y0b + 1, y1b + 5))
    return body


def back_and_sled(p: Params):
    """Back plate with shelves. Prints standing on the plate; nearly everything on it has the
    same cross-section all the way up, so it needs no support."""
    L = Layout(p)
    zc, yb = p.inner_h / 2, L.back_y
    pw, ph = p.inner_w - 2 * p.plate_gap, p.inner_h - 2 * p.plate_gap
    plate = (cq.Workplane("XZ", origin=(0, yb, zc)).rect(pw, ph).extrude(-p.back_t)
             .edges("|Y").fillet(p.inner_corner - p.plate_gap))
    y0 = L.sled_front
    part = plate
    e = 0.05  # overlap for clean unions
    half = p.inner_w / 2 - 0.6

    # Shelf A over the battery, with side skirts that keep the cell in place.
    part = part.union(box(-half, half, y0, yb + e, *L.shelf_a))
    bx = p.battery_w / 2 + p.battery_side_gap
    for s in (-1, 1):
        part = part.union(box(min(s * bx, s * (bx + 1.1)), max(s * bx, s * (bx + 1.1)), y0, yb + e,
                              0.6, L.shelf_a[0] + e))
    # Shelf B over the charger, on side webs.
    part = part.union(box(-half, half, y0, yb + e, *L.shelf_b))
    for s in (-1, 1):
        x0, x1 = sorted((s * (half - 1.6), s * half))
        part = part.union(box(x0, x1, y0, yb + e, L.shelf_a[0], L.shelf_b[1]))
        x0, x1 = sorted((s * (L.keeper_x - 2.4), s * half))
        pad = box(x0, x1, y0, y0 + 8, L.keeper_z - 2.6, L.keeper_z + 2.6)
        # 45 degree underside, so the pad grows out of the web while printing
        wedge = (cq.Workplane("XY", origin=(0, 0, L.keeper_z - 2.6))
                 .polyline([(s * (L.keeper_x - 2.4), y0 + 7.9), (s * half, y0 + 7.9),
                            (s * half, y0 + 7.9 + half - L.keeper_x + 2.4)]).close().extrude(5.2))
        part = part.union(pad).union(wedge).cut(tube_y(s * L.keeper_x, L.keeper_z, p.screw_pilot / 2, y0 - 1, y0 + 7))

    # Slots: boards slide in from the front.
    def slots(cx, z, b, floor, lip, stop=None, rib=0.0):
        """stop: closes the slot behind y = stop. rib: carries the board in the middle, not at its edges."""
        nonlocal part
        hx = b.width / 2 + p.board_gap
        top = z + b.thickness + p.slot_extra
        for s in (-1, 1):
            wall_out = hx + p.rail
            limit = p.inner_w / 2 - 0.6
            out = s * wall_out + cx
            out = max(-limit, min(limit, out))
            x0, x1 = sorted((cx + s * (hx - lip), out))
            block = box(x0, x1, y0, yb + e, floor - e, top + 1.2)
            g0, g1 = sorted((cx + s * (hx - lip - 1), cx + s * hx))
            low = floor if rib else z - p.slot_extra / 2
            block = block.cut(box(g0, g1, y0 - 1, stop or yb + 1, low, top))
            part = part.union(block)
        if rib:
            part = part.union(box(cx - rib / 2, cx + rib / 2, y0, yb + e, floor - e, z))

    slots(0, L.chg_z, p.charger, L.shelf_a[1], 1.1)
    slots(L.esp_x, L.esp_z, p.esp, L.shelf_b[1], 0.55, rib=p.esp_rib_w)  # small lip: the pin pads are 0.5 mm from the edge
    slots(L.boost_x, L.boost_z, p.booster, L.shelf_b[1], 0.9, stop=L.boost_back)

    # Ports.
    def usb(cx, board_z, board_t):
        nonlocal part
        z = board_z + board_t + 1.6                         # centre of a surface-mounted USB-C socket
        cw, ch = p.usb_cut
        cut = (cq.Workplane("XZ", origin=(cx, yb - 1, z)).rect(cw, ch).extrude(-(p.back_t + 2))
               .edges("|Y").fillet(ch / 2 - 0.05))
        rw, rh = p.plug_relief
        relief = (cq.Workplane("XZ", origin=(cx, yb + p.back_t - p.plug_relief_depth, z)).rect(rw, rh)
                  .extrude(-p.plug_relief_depth - 1).edges("|Y").fillet(rh / 2 - 0.05))
        part = part.cut(cut).cut(relief)
        return z

    usb(p.charger_usb_x, L.chg_z, p.charger.thickness)
    usb(L.esp_x, L.esp_z, p.esp.thickness)

    # Power switch: a pocket on the inside, a slot for the lever.
    sx, sz = L.switch_c
    bw, bh, bd = p.switch_body
    part = part.cut(cq.Workplane("XZ", origin=(sx, yb - 1, sz)).rect(*p.switch_slot).extrude(-(p.back_t + 2)))
    part = part.cut(box(sx - bw / 2 - 0.15, sx + bw / 2 + 0.15, yb - 1, yb + 1.0, sz - bh / 2 - 0.15, sz + bh / 2 + 0.15))
    for z in (sz - bh / 2 - 0.15 - 1.0, sz + bh / 2 + 0.15):
        if z + 1.0 < p.inner_h - p.plate_gap:
            part = part.union(box(sx - bw / 2, sx + bw / 2, yb - 2.6, yb + e, z, z + 1.0))

    for bx_, bz in L.back_screws:
        part = part.cut(tube_y(bx_, bz, p.screw_clear / 2, yb - 1, yb + p.back_t + 1))
        part = part.cut(tube_y(bx_, bz, p.screw_head / 2, yb + p.back_t - 1.0, yb + p.back_t + 1))

    # Engraved icons, 0.5 mm deep. Drawn as outlines, because text would depend on installed fonts.
    def engrave(cx, z, *outlines):
        nonlocal part
        for pts in outlines:                                # seen from behind, so x is mirrored
            tool = (cq.Workplane("XZ", origin=(cx, yb + p.back_t - 0.5, z))
                    .polyline([(-x, y) for x, y in pts]).close().extrude(-1.5))
            part = part.cut(tool)

    def bar(x0, x1, y0_, y1_):
        return [(x0, y0_), (x1, y0_), (x1, y1_), (x0, y1_)]

    zc_usb = L.chg_z + p.charger.thickness + 1.6
    ze_usb = L.esp_z + p.esp.thickness + 1.6
    # Lightning bolt: charge here.
    engrave(p.charger_usb_x + 9.6, zc_usb, [(0.5, 2.4), (-1.5, -0.4), (-0.2, -0.4), (-0.6, -2.4), (1.5, 0.5), (0.2, 0.5)])
    # Prompt: program here.
    engrave(L.esp_x + 10.6, ze_usb, [(-2.2, 1.7), (-1.2, 1.7), (0.4, 0), (-1.2, -1.7), (-2.2, -1.7), (-0.6, 0)],
            bar(0.7, 2.4, -1.7, -0.9))
    # On and off.
    engrave(sx + 2.0, sz - 4.0, bar(-0.4, 0.4, -1.1, 1.1))
    engrave(sx - 2.0, sz - 4.0, bar(-1.1, 1.1, 0.5, 1.1), bar(-1.1, 1.1, -1.1, -0.5), bar(-1.1, -0.5, -0.6, 0.6),
            bar(0.5, 1.1, -0.6, 0.6))
    return part


def carrier(p: Params):
    """Holds the display against the front wall and carries the motion sensor on its back."""
    L, d = Layout(p), p.display
    y0, y1 = L.carrier_y
    w = L.carrier_x + 2.2
    z0, z1 = L.carrier_z[0] - 2.6, L.carrier_z[1] + 2.6
    part = box(-w, w, y0, y1, z0, z1).edges("|Y").fillet(1.5)
    # Four pads touch the display board near its corners; the rest stays clear of solder joints.
    pw, ph = d.pcb_w / 2 - 3.2, min(d.pcb_h / 2 - 3.4, (z1 - z0) / 2 - 2)
    part = part.cut(box(-d.pcb_w / 2 - 0.4, d.pcb_w / 2 + 0.4, y0 - 1, y0 + 0.9, z0 - 1, z1 + 1))
    for s in (-1, 1):
        for t in (-1, 1):
            zc = min(max(L.oled_z + t * ph, z0 + 1.6), z1 - 1.6)
            part = part.union(box(s * pw - 1.6, s * pw + 1.6, y0, y0 + 1.2, zc - 1.6, zc + 1.6))
    for sx in (-1, 1):
        for z in L.carrier_z:
            part = part.cut(tube_y(sx * L.carrier_x, z, p.screw_clear / 2, y0 - 1, y1 + 1))
    # Notch for the display's four pins and their wires.
    part = part.cut(box(-7, 7, y0 - 1, y1 + 1, min(L.oled_z + d.pcb_h / 2 - 5, z1 - 3), z1 + 1))
    # Zip tie slots for the sensor: 2.5 mm ties, any module up to 29 x 20 mm.
    for sx in (-1, 1):
        x0 = sx * 15.8
        part = part.cut(box(x0 - 0.9, x0 + 0.9, y0 - 1, y1 + 1, p.inner_h / 2 - 6, p.inner_h / 2 + 6))
    return part


def keeper(p: Params):
    """Bar across the front of the sled. Stops the boards sliding when a USB plug is pushed in."""
    L = Layout(p)
    y1 = L.sled_front
    y0 = y1 - 2.0
    half = p.inner_w / 2 - 0.8
    z0, z1 = L.shelf_a[1] + 0.4, L.esp_z + p.esp.thickness + 1.0
    part = box(-half, half, y0, y1, z0, z1).edges("|Y").fillet(1.2)
    # Openings for the battery and load plugs, and for the wires of the upper boards.
    c = p.charger
    part = part.cut(box(-c.width / 2 + 2.4, c.width / 2 - 2.4, y0 - 1, y1 + 1, L.chg_z + c.thickness - 0.2, L.shelf_b[0]))
    for cx, b, edge in ((L.esp_x, p.esp, 2.6), (L.boost_x, p.booster, 1.6)):
        part = part.cut(box(cx - b.width / 2 + edge, cx + b.width / 2 - edge, y0 - 1, y1 + 1, L.shelf_b[1], z1 + 1))
    # Fingers close the gap to the ESP32 board, which is shorter than the others.
    gap = L.board_back - p.esp.length - y1
    if gap > 0.4:
        for s in (-1, 1):
            x = L.esp_x + s * (p.esp.width / 2 - 0.9)
            part = part.union(box(x - 0.7, x + 0.7, y1 - 0.05, y1 + gap - 0.2, L.esp_z + 0.1, L.esp_z + p.esp.thickness))
    for s in (-1, 1):
        part = part.cut(tube_y(s * L.keeper_x, L.keeper_z, p.screw_clear / 2, y0 - 1, y1 + 1))
    return part


def visor(p: Params):
    """Dark surround for the display. Glue it to the front."""
    L, d = Layout(p), p.display
    y1 = -p.wall
    v = (cq.Workplane("XZ", origin=(0, y1, L.p.inner_h / 2)).rect(p.visor_w, p.visor_h).extrude(p.visor_t)
         .edges("|Y").fillet(7.0).faces("<Y").edges().chamfer(0.6))
    ww, wh = d.active_w + 2 * p.window_margin, d.active_h + 2 * p.window_margin
    win = (cq.Workplane("XZ", origin=(0, y1 + 0.1, L.active_z)).rect(ww, wh)
           .workplane(offset=p.visor_t + 0.2).rect(ww + 2.4, wh + 2.4).loft(combine=True))
    return v.cut(win)


def electronics(p: Params):
    """Simple stand-ins for the bought parts, used for renders and interference checks."""
    L, d = Layout(p), p.display
    out = {}
    oz = L.oled_z
    out["display"] = (box(-d.pcb_w / 2, d.pcb_w / 2, *L.pcb_y, oz - d.pcb_h / 2, oz + d.pcb_h / 2)
                      .union(box(-d.glass_w / 2, d.glass_w / 2, *L.glass_y,
                                 L.active_z + d.active_h / 2 + 2.1 - d.glass_h, L.active_z + d.active_h / 2 + 2.1)))
    # Trimmed header stubs behind the top edge of the display.
    out["display_header"] = box(-5.1, 5.1, L.pcb_y[1], L.pcb_y[1] + 3, oz + d.pcb_h / 2 - 2.6, oz + d.pcb_h / 2 - 0.8)

    yb = L.board_back

    def board(cx, z, b, usb=False, usb_y=0.0):
        s = box(cx - b.width / 2, cx + b.width / 2, yb - b.length, yb, z, z + b.thickness)
        if usb:
            s = s.union(box(cx - 4.47, cx + 4.47, yb - 7.0, yb + usb_y, z + b.thickness, z + b.thickness + 3.2)
                        .edges("|Y").fillet(1.2))
        return s

    chg = board(0, L.chg_z, p.charger, True, 0.8)
    # JST-PH sockets at the front edge [verified positions], 4.45 and -4.45 mm from the centre.
    for x in (-4.45, 4.45):
        chg = chg.union(box(x - 4, x + 4, yb - 25.4 + 0.3, yb - 25.4 + 8, L.chg_z + 1.6, L.chg_z + 1.6 + p.charger.above))
    out["charger"] = chg
    out["esp32"] = board(L.esp_x, L.esp_z, p.esp, True, 0.8)
    # Black plastic of the two pin headers, with the pins cut flush.
    for s in (-1, 1):
        x = L.esp_x + s * p.header_pitch / 2
        out["esp32"] = out["esp32"].union(box(x - 1.27, x + 1.27, yb - 21.4, yb - 1.1, L.esp_z - 2.5, L.esp_z))
    # The booster's four pads are at its front edge, towards the keeper.
    b, y1 = p.booster, L.boost_back
    out["booster"] = box(L.boost_x - b.width / 2, L.boost_x + b.width / 2, y1 - b.length, y1, L.boost_z, L.boost_z + b.thickness).union(
        box(L.boost_x - 4.6, L.boost_x + 4.6, y1 - 13.9, y1 - 5.5, L.boost_z + b.thickness, L.boost_z + b.thickness + b.above)).union(
        box(L.boost_x - 4.9, L.boost_x + 4.9, y1 - b.length + 0.8, y1 - b.length + 4.2, L.boost_z - b.below, L.boost_z + b.thickness + 1.2))
    # Wiring that needs a place: the diode in its heat-shrink sleeve, the two JST plugs with the bend of
    # their wires, and the battery's own leads.
    out["diode"] = tube_y(3.2, L.shelf_b[1] + 2.1, 1.9, yb - 21, yb - 7)
    front, zj = yb - 25.4 + 0.3, L.chg_z + p.charger.thickness
    plugs = [box(x - 2.95, x + 2.95, front - 6.5, front, zj + 0.4, zj + 4.9) for x in (-4.45, 4.45)]
    out["plugs"] = plugs[0].union(plugs[1])
    cell = L.back_y - 1.0 - p.battery_l
    out["battery_lead"] = box(-4, 4, cell - 6, cell, 4.3, 6.0)
    zc, sy = p.inner_h / 2, L.carrier_y[1] + 0.3
    s = p.sensor
    out["sensor"] = box(-s.width / 2, s.width / 2, sy, sy + s.thickness, zc - s.length / 2, zc + s.length / 2).union(
        box(-3, 3, sy + s.thickness, sy + s.thickness + s.above, zc - 3, zc + 3))
    out["battery"] = box(-p.battery_w / 2, p.battery_w / 2, L.back_y - 1.0 - p.battery_l, L.back_y - 1.0,
                         L.batt_z[0], L.batt_z[0] + p.battery_t)
    sx, sz = L.switch_c
    bw, bh, bd = p.switch_body
    out["switch"] = box(sx - bw / 2, sx + bw / 2, L.back_y + 1.0 - bd, L.back_y + 1.0, sz - bh / 2, sz + bh / 2).union(
        box(sx - 2, sx, L.back_y + 1.0, L.back_y + 5.0, sz - 0.9, sz + 0.9))
    return out


def printed_parts(p: Params):
    return {"shell": shell(p), "back": back_and_sled(p), "carrier": carrier(p), "keeper": keeper(p), "visor": visor(p)}


# Rotation that puts each part on the print bed: (axis, degrees).
PRINT_ROTATION = {
    "shell": ((1, 0, 0), 90),     # face down
    "back": ((1, 0, 0), -90),     # outside of the plate down
    "carrier": ((1, 0, 0), -90),   # sensor side down
    "keeper": ((1, 0, 0), 90),
    "visor": ((1, 0, 0), -90),    # flat glue side down
}


def for_printing(name, part):
    axis, deg = PRINT_ROTATION[name]
    r = part.rotate((0, 0, 0), axis, deg)
    b = r.val().BoundingBox()
    return r.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, -b.zmin))


# ---------------------------------------------------------------- fit tests
def crop(part, *bounds):
    return part.intersect(box(*bounds))


def fastener_gauge(p: Params):
    """Holes for M2 screws: four pilots to screw into, and a clearance hole with a head recess."""
    g = box(0, 46, 0, 9, 0, 6)
    pilots = [p.screw_pilot - 0.1, p.screw_pilot, p.screw_pilot + 0.1, p.screw_pilot + 0.2]
    for i, d in enumerate(pilots):
        x = 5 + 8 * i
        g = g.cut(cq.Workplane("XY", origin=(x, 5, 0.8)).circle(d / 2).extrude(6))
        for k in range(i + 1):                                            # one notch for the smallest
            g = g.cut(box(x - 2.4 + 1.6 * k, x - 1.6 + 1.6 * k, -1, 0.7, 3, 7))
    g = g.cut(cq.Workplane("XY", origin=(39, 5, -1)).circle(p.screw_clear / 2).extrude(8))
    return g.cut(cq.Workplane("XY", origin=(39, 5, 5)).circle(p.screw_head / 2).extrude(2))


def coupons():
    """Small prints that test the fits. They are cut out of the real parts, so they cannot differ
    from them, and lie the way the real part prints. The display carrier is flat and quick, so it
    is its own test for the motion sensor."""
    out = {}
    for name, p in (("display-0.96in", CLASSIC), ("display-1.3in", CLASSIC_130)):
        L, d = Layout(p), p.display
        x, z = min(d.pcb_w / 2 + 3, L.carrier_x - p.boss_r - 0.1), d.pcb_h / 2 + 2.6   # clear of the screw bosses
        front = crop(shell(p), -x, x, -p.wall - 1, 4.0, max(L.oled_z - z, -1.0), min(L.oled_z + z, p.inner_h + 1))
        out[name] = for_printing("shell", front)
    p = CLASSIC
    L, sled = Layout(p), back_and_sled(p)
    half = p.inner_w / 2
    # The end with the sockets, switch, screw holes and every rail, 9 mm deep.
    out["back"] = for_printing("back", crop(sled, -half, half, L.back_y - 9, L.back_y + 5, -1, p.inner_h + 1))
    # The front end of the slots, where the short booster board sits, with something to stand on.
    b = p.booster
    y0, y1 = L.sled_front, L.boost_back + 3
    slot = crop(sled, L.boost_x - b.width / 2 - 2, half, y0, y1, L.shelf_b[0], L.boost_z + b.thickness + 3)
    out["booster"] = for_printing("back", slot)
    out["fasteners"] = fastener_gauge(p)
    return out
