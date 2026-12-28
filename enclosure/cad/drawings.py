#!/usr/bin/env python3
"""Dimensioned drawings (SVG) taken from the CAD model with hidden-line removal."""
import pathlib

import cadquery as cq
from OCP.BRepLib import BRepLib
from OCP.gp import gp_Ax2, gp_Dir, gp_Pnt
from OCP.HLRAlgo import HLRAlgo_Projector
from OCP.HLRBRep import HLRBRep_Algo, HLRBRep_HLRToShape

import nudgling as n
from params import CLASSIC, OLED_096, OLED_130

OUT = pathlib.Path(__file__).resolve().parent.parent / "drawings"
INK, DIM, FONT = "#1c1f36", "#c93a1c", 'font-family="Inter, Helvetica, Arial, sans-serif"'


def view(shape, direction, right):
    """Visible edges as polylines in mm: (u to the right, v up)."""
    algo = HLRBRep_Algo()
    algo.Add(shape.wrapped)
    algo.Projector(HLRAlgo_Projector(gp_Ax2(gp_Pnt(), gp_Dir(*direction), gp_Dir(*right))))
    algo.Update()
    algo.Hide()
    h = HLRBRep_HLRToShape(algo)
    lines = []
    for c in (h.VCompound(), h.OutLineVCompound(), h.Rg1LineVCompound()):
        if c is None or c.IsNull():
            continue
        BRepLib.BuildCurves3d_s(c)
        for e in cq.Shape(c).Edges():
            k = 2 if e.geomType() == "LINE" else 24
            lines.append([(p.x, p.y) for p in e.positions([i / (k - 1) for i in range(k)])])
    return lines


class Sheet:
    def __init__(self, w, h, title, sub):
        self.w, self.h = w, h
        self.s = [f'<rect width="{w}" height="{h}" fill="#fbfbfe"/>',
                  f'<text x="8" y="12" font-size="6.5" font-weight="700" fill="{INK}" {FONT}>{title}</text>',
                  f'<text x="8" y="19" font-size="3.8" fill="#565b78" {FONT}>{sub}</text>']

    def add(self, lines, ox, oy, label=""):
        """Places a view with its (0, 0) at the sheet point (ox, oy)."""
        d = " ".join("M" + "L".join(f"{ox + u:.2f} {oy - v:.2f}" for u, v in ln) for ln in lines)
        self.s.append(f'<path d="{d}" fill="none" stroke="{INK}" stroke-width=".28" stroke-linecap="round"/>')
        us, vs = [u for ln in lines for u, _ in ln], [v for ln in lines for _, v in ln]
        box = (ox + min(us), oy - max(vs), ox + max(us), oy - min(vs))
        if label:
            self.text((box[0] + box[2]) / 2, box[3] + 17, label, 4, INK, 700)
        return box

    def text(self, x, y, t, size=3.6, fill=DIM, weight=400, rot=0):
        r = f' transform="rotate({rot} {x} {y})"' if rot else ""
        self.s.append(f'<text x="{x:.2f}" y="{y:.2f}" font-size="{size}" fill="{fill}" text-anchor="middle" font-weight="{weight}" {FONT}{r}>{t}</text>')

    def _line(self, *p, arrows=False):
        a = ' marker-start="url(#a)" marker-end="url(#a)"' if arrows else ""
        self.s.append(f'<path d="M{p[0]:.2f} {p[1]:.2f}L{p[2]:.2f} {p[3]:.2f}" stroke="{DIM}" stroke-width=".22" fill="none"{a}/>')

    def h_dim(self, x0, x1, y_from, y, t=None):
        for x in (x0, x1):
            self._line(x, y_from, x, y + (1.2 if y > y_from else -1.2))
        self._line(x0, y, x1, y, arrows=True)
        self.text((x0 + x1) / 2, y - 1.2, t or f"{x1 - x0:.1f}")

    def v_dim(self, y0, y1, x_from, x, t=None):
        for y in (y0, y1):
            self._line(x_from, y, x + (1.2 if x > x_from else -1.2), y)
        self._line(x, y0, x, y1, arrows=True)
        self.text(x - 1.2, (y0 + y1) / 2, t or f"{y1 - y0:.1f}", rot=-90)

    def save(self, name):
        OUT.mkdir(exist_ok=True)
        marker = (f'<defs><marker id="a" viewBox="0 0 6 6" refX="6" refY="3" markerWidth="9" markerHeight="9" orient="auto-start-reverse">'
                  f'<path d="M0 1L6 3L0 5Z" fill="{DIM}"/></marker></defs>')
        (OUT / name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.w} {self.h}">{marker}' + "\n".join(self.s) + "</svg>\n")
        print("wrote", name)


def compound(parts):
    return cq.Compound.makeCompound([s.val() for s in parts])


def overall(p):
    parts = n.printed_parts(p)
    whole = compound(parts.values())
    s = Sheet(266, 186, "Nudgling, classic body", "All dimensions in mm, taken from the CAD model. Not yet printed or test-fitted.")
    f = s.add(view(whole, (0, -1, 0), (1, 0, 0)), 52, 85, "Front")
    s.h_dim(52 - p.outer_w / 2, 52 + p.outer_w / 2, f[3], f[3] + 8)
    s.v_dim(f[1], f[3], f[0], f[0] - 8)
    L = n.Layout(p)
    vw = p.display.active_w + 2 * p.window_margin
    s.h_dim(52 - vw / 2, 52 + vw / 2, 85 - L.active_z, f[1] - 6, f"{vw:.1f} x {p.display.active_h + 2 * p.window_margin:.1f} window")
    side = s.add(view(whole, (1, 0, 0), (0, 1, 0)), 118, 85, "Side")
    s.h_dim(side[0], side[2], side[3], side[3] + 11)
    s.text(side[2] - 14, side[3] + 4.6, f"leans back {p.lean_deg:.0f}°", 3.2)
    b = s.add(view(whole, (0, 1, 0), (-1, 0, 0)), 214, 85, "Back")
    x, zc = 214, L.chg_z + p.charger.thickness + 1.6
    ze = L.esp_z + p.esp.thickness + 1.6
    s.v_dim(85 - zc, 85, x - 6, b[0] - 6, f"{zc:.1f}")
    s.v_dim(85 - ze, 85, x - L.esp_x + 6, b[2] + 8, f"{ze:.1f}")
    s.h_dim(x, x - L.esp_x, 85 - ze - 4, b[1] - 6, f"{-L.esp_x:.1f}")
    s.text(x, b[3] + 8, "heights are from the inside floor", 3.2)
    # Section from the side, showing how the parts stack up.
    elec = n.electronics(p)
    half = cq.Workplane("XY").box(200, 400, 400).translate((-100 + 0.01, 0, 0))
    cut = compound([v.cut(half) for v in {**parts, **elec}.values() if v.cut(half).vals()])
    c = s.add(view(cut, (-1, 0, 0), (0, -1, 0)), 112, 160)
    s.text(172, 140, "Section on the centre line, face to the right", 4, INK, 700, 0)
    for i, t in enumerate(("Battery at the bottom, charger above it,", "ESP32 and regulator side by side on top.",
                           "Display and motion sensor behind the face.", f"Walls {p.wall:.0f} mm. M2 self-tapping screws.")):
        s.text(172, 148 + i * 5.5, t, 3.6, "#565b78")
    s.save("overall.svg")


def measure():
    """What to check with calipers before printing."""
    s = Sheet(210, 112, "Measure your parts before you print",
              "The enclosure assumes these sizes. If yours differ, change cad/params.py and run build.py.")

    def part(x, y, w, h, name, note, inner=None):
        s.s.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="1.5" fill="#dfe3f2" stroke="{INK}" stroke-width=".35"/>')
        if inner:
            ix, iy, iw, ih = inner
            s.s.append(f'<rect x="{x + ix}" y="{y + iy}" width="{iw}" height="{ih}" fill="#0b0c14"/>')
        s.h_dim(x, x + w, y, y - 5)
        s.v_dim(y, y + h, x, x - 4)
        s.text(x + w / 2, y + h + 6, name, 4, INK, 700)
        s.text(x + w / 2, y + h + 11, note, 3.2, "#565b78")

    d = OLED_096
    top = d.pcb_h / 2 - d.active_up - d.active_h / 2
    part(16, 36, d.pcb_w, d.pcb_h, "OLED 0.96 inch", "check: modules vary", ((d.pcb_w - d.active_w) / 2, top, d.active_w, d.active_h))
    s.v_dim(36, 36 + top, 16 + d.pcb_w, 16 + d.pcb_w + 6, f"{top:.1f}")
    e = OLED_130
    top = e.pcb_h / 2 - e.active_up - e.active_h / 2
    part(64, 36, e.pcb_w, e.pcb_h, "OLED 1.3 inch", "check: modules vary", ((e.pcb_w - e.active_w) / 2, top, e.active_w, e.active_h))
    p = CLASSIC
    part(113, 36, p.charger.width, p.charger.length, "Charger 6091", "from Adafruit's board file")
    part(158, 36, p.esp.width, p.esp.length, "SuperMini", "check: clones vary")
    s.text(105, 92, f"Battery: up to {p.battery_w:.0f} x {p.battery_l:.0f} x {p.battery_t:.0f} mm. Regulator: {p.regulator.width:.0f} x "
                    f"{p.regulator.length:.0f} mm, up to {p.regulator.above + p.regulator.thickness + p.regulator.below:.0f} mm tall. Motion sensor: up to 29 x 20 mm.", 3.8, INK)
    s.text(105, 99, f"Header pins: trim to {p.esp.below:.0f} mm and solder wires to the stubs. Standard jumper wire plugs do not fit inside.", 3.8, INK)
    s.save("measure.svg")


if __name__ == "__main__":
    overall(CLASSIC)
    measure()
