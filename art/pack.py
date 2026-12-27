"""Gathers the rendered pieces into art/images, which is built into the plugin. Usage: pack.py rendered_folder"""
import sys, os
import numpy as np
from PIL import Image
src = sys.argv[1]; dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), "images"); os.makedirs(dst, exist_ok=True)
def load(n): i = Image.open(os.path.join(src, n + ".png")).convert("RGBA"); b = Image.new("RGBA", i.size, (0, 0, 0, 255)); b.alpha_composite(i); return b.convert("RGB")
load("window").save(os.path.join(dst, "window.jpg"), quality=91)           # twice the size of the window as designed
for k in range(10): load("thing%d" % k).save(os.path.join(dst, "thing%d.jpg" % k), quality=91)
for n in ("beater0", "beater1", "beater2", "beater3", "cap"):          # the shadow must end before the picture does
    i = Image.open(os.path.join(src, n + ".png")).convert("RGBA"); w = i.width; p = np.array(i).astype(float); d = np.minimum(np.arange(w), w - 1 - np.arange(w)) / (w * .16); f = np.clip(np.minimum(d[None, :], d[:, None]), 0, 1); solid = p[..., :3].max(2) > 12; p[..., 3] *= np.where(solid & (p[..., 3] > 200), 1, f * f * (3 - 2 * f)); Image.fromarray(p.round().astype("uint8")).save(os.path.join(dst, n + ".png"))
