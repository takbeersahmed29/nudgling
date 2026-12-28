#!/usr/bin/env python3
"""Renders the enclosure with Blender (tested with 4.0). Run from the repository root, after
building tests/ (for the eyes on the screen):

    python scripts/render_enclosure.py [scene ...]

These are CAD renders. No physical prototype existed when they were made.
"""
import json
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
SCENES = ["hero", "back", "exploded", "styles", "inside", "coupons"]


def inside_blender(work, scene, out):
    import math

    import bpy
    from mathutils import Matrix, Vector

    bpy.ops.wm.read_factory_settings(use_empty=True)
    info = json.loads((work / "info.json").read_text())

    def material(name, rgb, rough=0.55, emit=None, image=None):
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        b = m.node_tree.nodes["Principled BSDF"]
        b.inputs["Base Color"].default_value = (*rgb, 1)
        b.inputs["Roughness"].default_value = rough
        if image:
            t = m.node_tree.nodes.new("ShaderNodeTexImage")
            t.image = bpy.data.images.load(str(image))
            t.interpolation = "Closest"
            m.node_tree.links.new(t.outputs["Color"], b.inputs["Emission Color"])
            b.inputs["Emission Strength"].default_value = emit
        return m

    marigold = material("marigold", (0.86, 0.36, 0.025))
    teal = material("teal", (0.03, 0.22, 0.24))
    mats = {
        "shell": marigold, "back": material("ink", (0.018, 0.020, 0.040)), "carrier": material("grey", (0.32, 0.34, 0.42)),
        "keeper": material("grey2", (0.32, 0.34, 0.42)), "visor": material("black", (0.006, 0.006, 0.010), 0.3),
        "display": material("oled", (0.004, 0.004, 0.008), 0.15), "display_header": material("pins", (0.6, 0.5, 0.2), 0.3),
        "charger": material("pcb1", (0.02, 0.02, 0.025), 0.4), "esp32": material("pcb2", (0.01, 0.03, 0.10), 0.4),
        "booster": material("pcb3", (0.10, 0.015, 0.08), 0.4), "sensor": material("pcb4", (0.01, 0.05, 0.20), 0.4),
        "battery": material("cell", (0.55, 0.57, 0.62), 0.35), "switch": material("sw", (0.4, 0.4, 0.42), 0.3),
        "diode": material("sleeve", (0.25, 0.02, 0.02), 0.5), "plugs": material("jst", (0.75, 0.75, 0.72), 0.5),
        "battery_lead": material("lead", (0.45, 0.03, 0.03), 0.5),
    }

    def pet(variant, at=(0, 0, 0), turn=0, explode=None, only=None, skip=(), face="happy", shell=None):
        offsets = explode or {}
        lean = Matrix.Rotation(math.radians(-info["lean"]), 4, "X")
        place = Matrix.Translation(at) @ Matrix.Rotation(math.radians(turn), 4, "Z") @ lean
        for f in sorted((work / variant).glob("*.stl")):
            name = f.stem
            if name in skip or (only and name not in only):
                continue
            bpy.ops.import_mesh.stl(filepath=str(f))
            o = bpy.context.object
            o.data.materials.append(shell if shell and name == "shell" else mats[name])
            bpy.ops.object.shade_smooth()
            o.data.use_auto_smooth = True
            o.data.auto_smooth_angle = math.radians(32)
            o.matrix_world = place @ Matrix.Translation(offsets.get(name, (0, 0, 0)))
        if "display" not in skip and not (only and "display" not in only):
            aw, ah, az = info["active"]
            bpy.ops.mesh.primitive_plane_add(size=1)
            s = bpy.context.object
            s.data.materials.append(material("screen_" + face, (0, 0, 0), 0.2, 3.2, work / f"{face}.png"))
            local = (Matrix.Translation((0, 0.16, az)) @ Matrix.Rotation(math.radians(90), 4, "X")
                     @ Matrix.Diagonal((aw, ah, 1, 1)))
            s.matrix_world = place @ Matrix.Translation(offsets.get("display", (0, 0, 0))) @ local

    target, dist, az, el, lens = (0, 20, 17), 230, -32, 20, 70
    if scene == "hero":
        pet("classic")
    elif scene == "back":
        pet("classic")
        az, el = 152, 22
    elif scene == "styles":
        pet("classic", (-38, 0, 0), 10, face="curious")
        pet("cat", (38, 0, 0), -10, shell=teal, face="happy")
        target, dist, az, el = (0, 20, 20), 330, 0, 13
    elif scene == "exploded":
        pet("classic", explode={"visor": (0, -34, 0), "display": (0, 78, 0), "display_header": (0, 78, 0),
                                "carrier": (0, 104, 0), "sensor": (0, 126, 0), "keeper": (0, 138, 0),
                                "charger": (0, 156, -6), "esp32": (0, 156, 16), "booster": (0, 156, 16),
                                "diode": (0, 156, 16), "plugs": (0, 156, -6), "battery_lead": (0, 156, -30),
                                "battery": (0, 156, -30), "back": (0, 204, 0), "switch": (0, 190, 0)})
        info["ground"] = -70  # floating parts, so keep the floor out of the way
        target, dist, az, el, lens = (0, 98, 14), 720, 56, 22, 70
    elif scene == "inside":
        pet("classic", skip=("shell", "visor", "carrier", "display", "display_header", "sensor"))
        target, dist, az, el = (0, 32, 14), 190, -38, 28

    elif scene == "coupons":
        info["ground"] = 0
        for f, x, y, m in (("back", 0, 28, mats["back"]), ("display-0.96in", -48, 24, marigold), ("display-1.3in", 48, 24, marigold),
                           ("fasteners", -22, -16, mats["carrier"]), ("booster", 34, -20, mats["back"])):
            bpy.ops.import_mesh.stl(filepath=str(work / "coupons" / f"{f}.stl"))
            o = bpy.context.object
            o.data.materials.append(m)
            o.matrix_world = Matrix.Translation((x, y, 0)) @ o.matrix_world
        target, dist, az, el = (0, 12, 4), 300, -14, 42

    bpy.ops.mesh.primitive_plane_add(size=6000, location=(0, 0, info["ground"]))
    bpy.context.object.data.materials.append(material("floor", (0.60, 0.64, 0.80), 0.9))

    a, e = math.radians(az), math.radians(el)
    t = Vector(target)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    cam.location = t + Vector((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))) * dist
    cam.rotation_euler = (t - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam.data.lens = lens
    cam.data.clip_end = 5000
    bpy.context.collection.objects.link(cam)

    def light(angle, up, size, power):
        d = bpy.data.lights.new("l", "AREA")
        d.size, d.energy = size, power
        o = bpy.data.objects.new("l", d)
        q = a + math.radians(angle)
        o.location = t + Vector((math.sin(q), -math.cos(q), up)) * dist * 1.1
        o.rotation_euler = (t - o.location).to_track_quat("-Z", "Y").to_euler()
        bpy.context.collection.objects.link(o)

    k = (dist / 230) ** 2
    light(-48, 1.0, 160, 8.3e5 * k)
    light(60, 0.7, 260, 3e5 * k)
    light(170, 1.1, 200, 4.5e5 * k)

    sc = bpy.context.scene
    sc.camera = cam
    sc.world = bpy.data.worlds.new("w")
    sc.world.use_nodes = True
    sc.world.node_tree.nodes["Background"].inputs[0].default_value = (0.62, 0.66, 0.80, 1)
    sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.45
    sc.render.engine = "CYCLES"
    sc.cycles.samples = 140
    sc.cycles.use_denoising = False  # Ubuntu builds Blender without a denoiser
    sc.cycles.sample_clamp_indirect = 3
    sc.cycles.max_bounces = 5
    sc.view_settings.view_transform = "Standard"
    sc.render.resolution_x, sc.render.resolution_y = (1600, 760) if scene == "exploded" else (1280, 860)
    sc.render.filepath = str(out)
    bpy.ops.render.render(write_still=True)


def main():
    if "--worker" in sys.argv:
        i = sys.argv.index("--worker")
        inside_blender(pathlib.Path(sys.argv[i + 1]), sys.argv[i + 2], sys.argv[i + 3])
        return
    from PIL import Image

    sys.path.insert(0, str(ROOT / "enclosure/cad"))
    import cadquery as cq
    import nudgling as n
    from build import TOL, mesh
    from params import CAT, CLASSIC

    scenes = sys.argv[1:] or SCENES
    (ROOT / "enclosure/renders").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        work = pathlib.Path(d)
        for name, p in (("classic", CLASSIC), ("cat", CAT)):
            (work / name).mkdir()
            for k, v in {**n.printed_parts(p), **n.electronics(p)}.items():
                cq.exporters.export(v, str(work / name / f"{k}.stl"), **TOL)
        (work / "coupons").mkdir()
        for k, v in n.coupons().items():
            cq.exporters.export(v, str(work / "coupons" / f"{k}.stl"), **TOL)
        p, L = CLASSIC, n.Layout(CLASSIC)
        leaned = mesh(n.shell(p).rotate((0, 0, 0), (1, 0, 0), -p.lean_deg))
        (work / "info.json").write_text(json.dumps({"lean": p.lean_deg, "ground": float(leaned.vertices[:, 2].min()),
                                                    "active": [p.display.active_w, p.display.active_h, L.active_z]}))
        for face in ("happy", "curious"):
            fb = subprocess.run([ROOT / "build/tests/render_frames", "still", face], capture_output=True, check=True).stdout
            im = Image.new("RGB", (128 * 6, 64 * 6))
            for y in range(64):
                for x in range(128):
                    if fb[x + (y // 8) * 128] >> (y & 7) & 1:
                        im.paste((235, 243, 255), (x * 6, y * 6, x * 6 + 5, y * 6 + 5))
            im.save(work / f"{face}.png")
        for s in scenes:
            out = work / f"{s}.png"
            r = subprocess.run(["blender", "-b", "--factory-startup", "-P", __file__, "--", "--worker", str(work), s, str(out)],
                               capture_output=True, text=True)
            if out.exists():
                Image.open(out).convert("RGB").save(ROOT / f"enclosure/renders/{s}.jpg", quality=88)
            print(s, "ok" if out.exists() and "Error" not in r.stdout + r.stderr else r.stdout[-1500:] + r.stderr[-1500:])


main()
