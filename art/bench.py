"""The bench: ten things to strike, four beaters, and a bank of twelve levels, above aluminium panels. Original work, of no maker's design.
blender -b --factory-startup -P art/bench.py -- output_folder [quick] [bench|things|small]"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tools import *
import random
# The window's own measure: 1100 x 790, y downwards. A unit here is 100 of those. The struck things lie around (270, 181).
W, H, CX, CY = 1100, 790, 270, 181
X = lambda x: (x - W / 2) / 100
Y = lambda y: (H / 2 - y) / 100
at = lambda x, y, z=0: (X(x), Y(y), z)
def box(x, y, w, h, r=2): return rounded(X(x), Y(y + h), X(x + w), Y(y), r / 100)
PANELS = [(540, 52, 546, 258), (14, 404, 732, 122), (754, 404, 332, 122), (14, 534, 416, 122), (438, 534, 368, 122), (814, 534, 272, 122), (14, 664, 286, 118), (308, 664, 498, 118), (814, 664, 272, 118)]
SLOTS = [572 + 43.6 * i for i in range(12)]; SLOT = (84, 172)

def wood(name, dark, light, scale, coat=0, rough=.4):
    m = material(name, light, rough, coat=coat); t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord")
    q = t.nodes.new("ShaderNodeMapping"); q.inputs["Scale"].default_value = (*scale, 1); t.links.new(c.outputs["Object"], q.inputs["Vector"])
    v = t.nodes.new("ShaderNodeTexNoise"); v.inputs["Scale"].default_value = 2.2; v.inputs["Detail"].default_value = 8; v.inputs["Distortion"].default_value = .8; t.links.new(q.outputs[0], v.inputs["Vector"])
    r = t.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp.elements; e[0].position = .32; e[0].color = (*dark, 1); e[1].position = .7; e[1].color = (*light, 1); t.links.new(v.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Base Color"]); b.inputs["Specular IOR Level"].default_value = .25; return m
def table(): block((11.4, 2.76, .2), at(550, 181, -.12), wood("table", (.10, .048, .018), (.21, .108, .042), (.22, 5), 0, .5), .01)
def boards(slot, rnd):
    for y in (90, 144.5, 199, 253.5, 299): block((11.4, .012, .012), at(550, y + rnd.uniform(-2, 2), -.022), slot, .001)
def glass(name, tint, rough=.02):
    m = material(name, tint, rough); b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED"); b.inputs["Transmission Weight"].default_value = 1; b.inputs["IOR"].default_value = 1.5; return m
Z = -.02

def thing(k):
    here = lambda z=Z: at(CX, CY, z); dark = material("dark", (.012, .011, .01), .8); steel = material("steel", (.46, .47, .48), .28, 1); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6)
    if k in (0, 1):          # a shade lying on its rim, with the hole for the lamp holder in the middle
        enamel = worn(material("enamel", ((.035, .125, .062), (.70, .69, .63))[k], .2, coat=.8), .10, 1.6, .82); lip = material("lip", ((.60, .58, .50), (.02, .03, .07))[k], .25, coat=.6); iron = worn(material("iron", (.05, .035, .028), .7), .2, 5, .6)
        if k == 0: p = [(1.20, .02, 0), (1.19, .05, 0), (1.05, .13, 0), (.86, .24, 0), (.68, .36, 0), (.52, .48, 0), (.41, .57, 0), (.37, .61, 0), (.345, .80, 0), (.32, .84, 0), (.20, .855, 0), (.17, .85, 0)]
        else: p = [(1.20, .02, 0), (1.18, .06, 0), (1.12, .10, 0), (1.0, .16, 0), (.80, .25, 0), (.62, .37, 0), (.50, .50, 0), (.43, .64, 0), (.40, .80, 0), (.38, .84, 0), (.20, .86, 0), (.17, .855, 0)]
        lathe("shade", p, enamel, here(), 256, lid=False); lathe("hole", [(.19, 0, 0), (.004, 0, 0)], dark, here(p[-1][1] + Z - .10), 64)
        bpy.ops.mesh.primitive_torus_add(location=here(Z + .035), major_radius=1.195, minor_radius=.026, major_segments=192, minor_segments=12); C.object.data.materials.append(lip); [setattr(q, "use_smooth", True) for q in C.object.data.polygons]
        rnd = random.Random(7 + k)            # chips, down to the iron
        for r, a, s in ((1.13, 2.3, .05), (1.16, 4.4, .035)): o = lathe("chip", [(s, 0, 0), (s * .8, .004, 0), (.002, .005, 0)], iron, (0, 0, 0), 9); z = np.interp(r, [q[0] for q in p][::-1], [q[1] for q in p][::-1]); o.location = (X(CX) + r * math.cos(a), Y(CY) + r * math.sin(a), Z + float(z) + .012); o.scale.y = rnd.uniform(.5, .8); d = .0 if r > 1.15 else .75; o.rotation_euler = (0, d, a)
    elif k == 2:             # a wine glass, standing: foot, stem and bowl from above
        g = glass("glass", (.93, .97, .96)); lathe("foot", [(.72, 0, 0), (.73, .03, 0), (.70, .05, 0), (.3, .09, 0), (.07, .2, 0), (.05, .8, 0), (.09, 1.05, 0)], g, here(), 192)
        lathe("bowl", [(.09, 1.0, 0), (.45, 1.1, 0), (.78, 1.4, 0), (.93, 1.8, 0), (.95, 2.1, 0), (.90, 2.6, 0), (.865, 2.62, 0), (.91, 2.1, 0), (.89, 1.8, 0), (.74, 1.44, 0), (.43, 1.16, 0), (.004, 1.08, 0)], g, here(), 192)
        lathe("wine", [(.88, 1.83, 0), (.885, 1.84, 0), (.004, 1.84, 0)], material("wine", (.10, .004, .012), .06, coat=.5), here(), 128); bpy.ops.mesh.primitive_torus_add(location=here(Z + 2.62), major_radius=.885, minor_radius=.02, major_segments=192, minor_segments=10); C.object.data.materials.append(material("rim", (.85, .9, .9), .08, coat=1))
    elif k == 3:             # a milk bottle, from above
        g = glass("bottle", (.80, .90, .85), .06); milk = material("milk", (.80, .78, .70), .4, coat=.3)
        lathe("body", [(.98, .02, 0), (1.0, .10, 0), (1.0, 1.4, 0), (.97, 1.6, 0), (.82, 1.9, 0), (.62, 2.15, 0), (.50, 2.35, 0), (.47, 2.6, 0), (.53, 2.64, 0), (.55, 2.7, 0), (.53, 2.78, 0), (.45, 2.79, 0), (.41, 2.74, 0), (.41, 2.3, 0)], g, here(), 192, lid=False); lathe("milk", [(.93, .05, 0), (.94, 1.4, 0), (.90, 1.56, 0), (.60, 1.88, 0), (.004, 1.9, 0)], milk, here(), 128)
        for r, z in ((.56, 2.71), (1.0, 1.45)): bpy.ops.mesh.primitive_torus_add(location=here(Z + z), major_radius=r, minor_radius=.022, major_segments=192, minor_segments=10); C.object.data.materials.append(material("edge", (.62, .74, .68), .1, coat=1))
    elif k == 4:             # a bell
        bronze = worn(material("bronze", (.46, .28, .10), .28, 1, rings=.12), .22, 2, .55)
        lathe("bell", [(1.18, 0, 0), (1.19, .05, 0), (1.12, .14, 0), (.99, .30, 0), (.86, .55, 0), (.77, .85, 0), (.70, 1.15, 0), (.60, 1.36, 0), (.42, 1.47, 0), (.30, 1.49, 0), (.28, 1.60, 0), (.004, 1.62, 0)], bronze, here(), 256)
        for r, z in ((1.06, .22), (1.02, .26), (.725, 1.05), (.69, 1.17)): bpy.ops.mesh.primitive_torus_add(location=here(Z + z), major_radius=r, minor_radius=.018, major_segments=192, minor_segments=8); C.object.data.materials.append(bronze)
        block((.62, .16, .20), at(CX, CY, Z + 1.70), bronze, .06); pin(.055, .3, steel, at(CX, CY, Z + 1.58))
    elif k == 5:             # a brake drum
        iron = worn(material("iron", (.20, .185, .175), .5, .9, rings=.10), .25, 3, .5); rust = worn(material("rust", (.16, .07, .035), .85), .1, 4, .6)
        lathe("drum", [(1.17, 0, 0), (1.17, .62, 0), (1.14, .66, 0), (1.05, .66, 0), (1.03, .62, 0), (1.03, .54, 0), (.62, .50, 0), (.60, .62, 0), (.57, .64, 0), (.36, .64, 0), (.34, .60, 0)], iron, here(), 256, lid=False); lathe("hub", [(.36, .2, 0), (.004, .2, 0)], dark, here(), 64)
        for q in (1.17,): 
            for z in (.18, .34, .50): bpy.ops.mesh.primitive_torus_add(location=here(Z + z), major_radius=q, minor_radius=.03, major_segments=192, minor_segments=8); C.object.data.materials.append(rust)
        for q in range(5): a = q * TAU / 5 + .3; lathe("bolt", [(.075, 0, 0), (.075, .012, 0), (.055, .014, 0), (.05, .004, 0), (.004, .004, 0)], dark, (X(CX) + .47 * math.cos(a), Y(CY) + .47 * math.sin(a), Z + .632), 48)
        for q in range(10): a = q * TAU / 10; pin(.035, .03, rust, (X(CX) + .82 * math.cos(a), Y(CY) + .82 * math.sin(a), Z + .52))
    elif k == 6:             # a steel tube, across two wooden blocks with felt
        tube = worn(material("tube", (.52, .53, .54), .3, 1), .22, 1.6, .55); block_ = wood("block", (.30, .17, .075), (.45, .28, .13), (3, 1), 0, .6); felt = material("felt", (.20, .035, .03), .95)
        for x in (CX - 124, CX + 124): block((.34, 1.1, .34), at(x, CY, Z + .17), block_, .03); block((.35, .8, .03), at(x, CY, Z + .355), felt, .01)
        o = lathe("tube", [(.20, 0, 0), (.21, .01, 0), (.21, 4.39, 0), (.20, 4.4, 0), (.165, 4.4, 0), (.165, 4.2, 0)], tube, at(CX - 220, CY, Z + .57), 96, lid=False); o.rotation_euler.y = math.radians(90)
    elif k == 8:             # a gong, on its back, with its cord
        dark_ = worn(material("patina", (.11, .060, .028), .42, .9), .25, 2.2, .5); bright = worn(material("bronze", (.60, .36, .13), .26, 1, rings=.10), .16, 2.4, .6); cord = material("cord", (.42, .06, .04), .85)
        lathe("rim", [(1.16, 0, 0), (1.185, .04, 0), (1.18, .20, 0), (1.15, .25, 0), (1.08, .265, 0), (.92, .262, 0), (.90, .255, 0)], dark_, here(), 256, lid=False)
        rows = [(.905, .256, 0)] + [(.90 - .02 * i, .262 + .004 * (i % 2), 0) for i in range(27)] + [(.355, .27, 0)]; lathe("face", rows, bright, here(), 256, lid=False)
        lathe("boss", [(.36, .265, 0), (.335, .275, 0), (.32, .31, 0), (.29, .37, 0), (.22, .42, 0), (.12, .45, 0), (.004, .455, 0)], dark_, here(), 192)
        for s in (-1, 1): a = math.radians(90 + 22 * s); bpy.ops.mesh.primitive_torus_add(location=(X(CX) + 1.13 * math.cos(a), Y(CY) + 1.13 * math.sin(a), Z + .20), major_radius=.10, minor_radius=.024, major_segments=64, minor_segments=10, rotation=(0, math.radians(75), a)); C.object.data.materials.append(cord)
    elif k == 9:             # an orchestral cymbal on its stand, from above
        brass_ = worn(material("cymbal", (.74, .52, .20), .24, 1, rings=.16), .14, 1.8, .7); felt = material("felt", (.62, .60, .54), .95)
        rows = [(1.175, 0, 0), (1.185, .008, 0), (1.18, .018, 0)] + [(1.16 - .02 * i, .025 + .20 * (i / 40) ** 1.25 + .0035 * (i % 2), 0) for i in range(41)] + [(.345, .235, 0), (.325, .265, 0), (.29, .33, 0), (.22, .40, 0), (.12, .435, 0), (.05, .44, 0)]
        lathe("cymbal", rows, brass_, here(.10), 288, lid=False); lathe("felt", [(.14, 0, 0), (.145, .04, 0), (.13, .075, 0), (.004, .08, 0)], felt, here(.53), 96); pin(.035, .24, steel, here(.72)); lathe("nut", [(.07, 0, 0), (.07, .05, 0), (.05, .08, 0), (.004, .085, 0)], steel, here(.61), 48); o = block((.36, .045, .09), here(.70), steel, .02); o.rotation_euler.z = .6
    else:                    # a steel sheet, hung by two holes, lying on battens
        sheet = worn(material("sheet", (.42, .43, .435), .34, 1, grain=(.5, 40)), .30, 1.1, .5); batten = wood("batten", (.055, .017, .007), (.12, .04, .016), (5, .5), .15, .35); twine = material("twine", (.52, .40, .22), .9)
        for x in (CX - 120, CX + 120): block((.18, 2.4, .2), at(x, CY, Z + .1), batten, .02)
        hole = lambda x, y: [(X(x) + a, Y(y) + b) for a, b in circle(.05, 48)]; flat("sheet", [box(CX - 180, CY - 105, 360, 210, 4), hole(CX - 160, CY - 88), hole(CX + 160, CY - 88)], Z + .235, .03, .008, sheet)
        for x in (CX - 160, CX + 160): bpy.ops.mesh.primitive_torus_add(location=at(x, CY - 97, Z + .24), major_radius=.10, minor_radius=.018, major_segments=48, minor_segments=8, rotation=(0, math.radians(82), math.radians(8))); C.object.data.materials.append(twine)

def bench():
    """Everything that stays."""
    rnd = random.Random(1968); case = wood("case", (.022, .0055, .002), (.095, .024, .008), (.3, 4.5), .12)
    alu = worn(material("alu", (.60, .61, .615), .36, 1, grain=(.35, 60)), .10, .8, .86); steel = material("steel", (.46, .47, .48), .28, 1); slot = material("slot", (.012, .011, .01), .9); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6); ivory = worn(material("ivory", (.72, .64, .47), .3, coat=.4), .1, 1.2, .88)
    def screw(x, y, z, r=.062, mat=None):
        lathe("cup", [(r * 1.25, z - .002, 0), (r * 1.2, z + .012, 0), (r, z + .02, 0), (r * .8, z + .034, 0), (.004, z + .04, 0)], mat or steel, at(x, y), 48); o = block((r * 1.7, r * .24, .016), at(x, y, z + .036), slot, .002); o.rotation_euler.z = rnd.uniform(0, 3)
    block((11.4, .43, .5), at(550, 21, .05), case, .04); table(); boards(slot, rnd); block((11.4, 4.74, .5), at(550, 556.5, .0), case, .04)
    F = .25
    for x, y, w, h in PANELS:
        z = F if y > 300 else -.02; holes = [box(s - 3, SLOT[0], 6, SLOT[1] - SLOT[0], 2.8) for s in SLOTS] if y < 300 else []
        flat("panel", [box(x, y, w, h, 3)] + holes, z + .03, .06, .012, alu)
        if holes: flat("under", [box(x + 4, y + 4, w - 8, h - 8, 3)], z + .003, .004, .001, slot)
        for u in (x + 9, x + w - 9):
            for v in (y + 9, y + h - 9): screw(u, v, z + .06, .045)
    for s in SLOTS: lathe("bezel", [(.052, 0, 0), (.052, .02, 0), (.045, .03, 0), (.034, .03, 0), (.032, .012, 0), (.004, .010, 0)], steel, at(s, 69.5, .04), 48)
    def frame(x, y, w, h, z, r=3, m=2): flat("frame", [box(x - m, y - m, w + 2 * m, h + 2 * m, r + m), box(x, y, w, h, r)], z + .012, .03, .008, brass); flat("dark", [box(x, y, w, h, r)], z + .002, .006, .001, slot)
    frame(252, 9, 230, 24, .30); frame(940, 17, 120, 9, .30)
    for x, y, w in ((706, 330, 116), (706, 366, 116), (836, 366, 240)): flat("key", [box(x, y, w, 28, 3)], F + .045, .09, .018, ivory)
    for x, y in ((14, 21), (1086, 21)): screw(x, y, .30, .055, brass)

def look_at(x, y, w, h, pixels, samples): 
    """A part of the bench under the same light as the whole."""
    reset(W / 100, H / 100, W * 2, samples); s = C.scene; c = s.camera; c.location.x = X(x + w / 2); c.location.y = Y(y + h / 2); c.data.ortho_scale = max(w, h) / 100; s.render.resolution_x = pixels; s.render.resolution_y = round(pixels * h / w)

def beater(k, samples):
    """The head is in the middle of the picture, and the handle goes down to the right."""
    reset(4, 4, 800, samples); floor(); stick = wood("stick", (.34, .19, .08), (.55, .35, .17), (7, .35), .25, .35); steel = material("steel", (.55, .56, .57), .22, 1); a = math.radians(-35)
    def along(name, profile, mat, n=64): o = lathe(name, profile, mat, (0, 0, .55), n); o.rotation_euler = (0, math.radians(86), a); return o
    if k == 3: along("bar", [(.05, -.14, 0), (.07, -.12, 0), (.07, 2.3, 0), (.05, 2.32, 0), (.004, 2.32, 0)], worn(material("bar", (.50, .51, .52), .3, 1), .2, 3, .6)); return
    along("stick", [(.042, 0, 0), (.042, .5, 0), (.055, 1.9, 0), (.05, 2.3, 0), (.004, 2.34, 0)], stick)
    if k == 2: along("head", [(.10, -.17, 0), (.135, -.14, 0), (.15, -.05, 0), (.15, .05, 0), (.13, .14, 0), (.05, .19, 0), (.004, .19, 0)], worn(material("boxwood", (.52, .34, .15), .35, coat=.3), .1, 3, .8)); return
    m = material("head", ((.62, .58, .50), (.30, .05, .03))[k], (.98, .5)[k]); r = (.23, .15)[k]; bpy.ops.mesh.primitive_uv_sphere_add(radius=r, location=(0, 0, .55), segments=64, ring_count=32); o = C.object; o.data.materials.append(m); [setattr(q, "use_smooth", True) for q in o.data.polygons]
    if k == 0:
        t = bpy.data.textures.new("fluff", "CLOUDS"); t.noise_scale = .05; o.modifiers.new("s", "SUBSURF").render_levels = 2; d = o.modifiers.new("d", "DISPLACE"); d.texture = t; d.strength = .035

def lever(on):
    reset(.6, .6, 192, 128); nut = material("nutmetal", (.55, .56, .565), .28, 1); steel = material("steel", (.6, .61, .62), .2, 1); floor()
    lathe("nut", [(.125, 0, 0), (.125, .02, 0), (.09, .03, 0), (.085, .07, 0), (.05, .075, 0)], nut, (0, 0, 0), 96); o = lathe("lever", [(.024, 0, 0), (.042, .25, 0), (.034, .28, 0), (.004, .29, 0)], steel, (0, 0, .04), 32); o.rotation_euler = (math.radians(-28 if on else 28), 0, 0)
def cap():
    """A fader's cap: 26 by 17, in a picture 60 across."""
    reset(.6, .6, 240, 160); floor(); m = material("cap", (.018, .017, .016), .25, coat=.5); block((.26, .17, .12), (0, 0, .06), m, .03); block((.27, .016, .006), (0, 0, .121), material("line", (.85, .83, .76), .5), .001); 
    for y in (-.05, .05): block((.22, .012, .012), (0, y, .121), m, .004)

if __name__ == "__main__":
    q = "quick" in sys.argv; n = 24 if q else 160; some = [a for a in ("bench", "things", "small") if a in sys.argv] or ["bench", "things", "small"]
    if "bench" in some: reset(W / 100, H / 100, W * 2, n); bench(); shoot("window", True)
    if "things" in some:
        for k in ([int(a) for a in sys.argv if a.isdigit()] or range(10)): look_at(0, 44, 540, 274, 540 if q else 1080, n); bench(); thing(k); shoot("thing%d" % k, True)
    if "small" in some:
        for k in range(4): beater(k, n); shoot("beater%d" % k, True)
        cap(); shoot("cap", True)
