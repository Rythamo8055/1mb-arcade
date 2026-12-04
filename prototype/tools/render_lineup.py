#!/usr/bin/env python3
"""Render static 3x and 2x lineups from the prototype assets."""

import json
import os
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
A = os.path.join(ROOT, "web", "assets")
meta = json.load(open(os.path.join(A, "base_atlas.json")))
atlas = Image.open(os.path.join(A, "base_atlas.png")).convert("RGBA")

P = {
    "sunny": {
        "skin": (246, 215, 176), "outline": (42, 32, 32), "pants": (74, 111, 165),
        "blush": (240, 138, 138), "shadow": (232, 185, 138),
        "hair": (255, 209, 102), "hair2": (201, 154, 62),
        "outfit": (255, 107, 107), "outfit2": (184, 74, 85),
        "eye": (255, 246, 232),
    },
    "rusty": {
        "skin": (217, 160, 102), "outline": (36, 26, 20), "pants": (74, 63, 53),
        "blush": (201, 123, 99), "shadow": (184, 122, 75),
        "hair": (107, 79, 58), "hair2": (74, 53, 38),
        "outfit": (122, 139, 153), "outfit2": (79, 93, 104),
        "eye": (255, 240, 216),
    },
    "nia": {
        "skin": (232, 196, 160), "outline": (36, 30, 51), "pants": (58, 74, 107),
        "blush": (232, 139, 160), "shadow": (201, 154, 122),
        "hair": (46, 42, 74), "hair2": (27, 24, 48),
        "outfit": (91, 192, 190), "outfit2": (47, 143, 140),
        "eye": (248, 244, 255),
    },
}

BASE_MAP = {
    (250, 243, 232): "skin",
    (47, 37, 34): "outline",
    (185, 179, 161): "shadow",
    (209, 157, 167): "blush",
    (231, 213, 198): "shadow",
}

HAIRS = {"short": "hair_short.png", "bob": "hair_bob.png", "ponytail": "hair_ponytail.png"}
OUTFITS = {"tee": "outfit_tee.png", "hoodie": "outfit_hoodie.png", "overalls": "outfit_overalls.png"}
FACES = {"happy": "face_happy.png", "angry": "face_angry.png", "surprised": "face_surprised.png"}

PERS = [
    ("sunny", "Sunny", "short", "happy"),
    ("rusty", "Rusty", "bob", "angry"),
    ("nia", "Nia", "ponytail", "surprised"),
]


def map_base(img, p):
    img = img.copy()
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if a and (r, g, b) in BASE_MAP:
                px[x, y] = p[BASE_MAP[(r, g, b)]] + (255,)
    return img


def map_overlay(img, p, kind):
    img = img.copy()
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if not a:
                continue
            if (r, g, b) == (0, 0, 0):
                px[x, y] = p["outline"] + (255,)
            elif (r, g, b) == (255, 255, 255):
                px[x, y] = (p["hair"] if kind == "hair" else p["outfit"]) + (255,)
            elif (r, g, b) == (128, 128, 128):
                px[x, y] = (p["hair2"] if kind == "hair" else p["outfit2"]) + (255,)
    return img


def map_face(img, p):
    img = img.copy()
    px = img.load()
    for y in range(img.height):
        for x in range(img.width):
            r, g, b, a = px[x, y]
            if not a:
                continue
            if (r, g, b) == (255, 0, 255):
                px[x, y] = p["skin"] + (255,)
            elif (r, g, b) == (255, 128, 192):
                px[x, y] = p["blush"] + (255,)
            elif (r, g, b) == (245, 240, 230):
                px[x, y] = p["eye"] + (255,)
            elif (r, g, b) == (47, 37, 34):
                px[x, y] = p["outline"] + (255,)
    return img


def avatar(pkey, hair, outfit, face):
    p = P[pkey]
    f = meta["frames"]["idle"][0][0]
    base = map_base(atlas.crop((f["x"], f["y"], f["x"] + f["w"], f["y"] + f["h"])), p)
    c = Image.new("RGBA", (48, 48), (0, 0, 0, 0))
    c.alpha_composite(base, (f["bx"], f["by"]))
    c.alpha_composite(map_overlay(Image.open(os.path.join(A, OUTFITS[outfit])).convert("RGBA").crop((0, 0, 48, 48)), p, "outfit"))
    c.alpha_composite(map_overlay(Image.open(os.path.join(A, HAIRS[hair])).convert("RGBA").crop((0, 0, 48, 48)), p, "hair"))
    c.alpha_composite(map_face(Image.open(os.path.join(A, FACES[face])).convert("RGBA").crop((0, 0, 48, 48)), p))
    return c


def font(size):
    path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
    try:
        return ImageFont.truetype(path, size)
    except OSError:
        return ImageFont.load_default()


def render(scale, name):
    cw, ch = 48 * scale + 26, 48 * scale + 38
    pad = 12
    W = 3 * cw + 4 * pad
    H = 3 * ch + 4 * pad
    out = Image.new("RGBA", (W, H), (16, 18, 26, 255))
    d = ImageDraw.Draw(out)
    fnt = font(10 if scale == 2 else 12)
    for r, (pkey, pname, hair, face) in enumerate(PERS):
        for c, oname in enumerate(["tee", "hoodie", "overalls"]):
            x = pad + c * (cw + pad)
            y = pad + r * (ch + pad)
            d.rounded_rectangle([x, y, x + cw, y + ch], radius=8, fill=(24, 27, 38, 255), outline=(43, 47, 66, 255))
            d.rectangle([x + 1, y + 1, x + cw - 1, y + ch - 1], fill=None, outline=None)
            av = avatar(pkey, hair, oname, face).resize((48 * scale, 48 * scale), Image.NEAREST)
            ax = x + (cw - 48 * scale) // 2
            ay = y + 8
            d.rectangle([x + 8, ay + 48 * scale - 2, x + cw - 8, ay + 48 * scale + 1], fill=(30, 34, 48, 255))
            out.alpha_composite(av, (ax, ay))
            label = f"{pname} · {hair.title()} · {oname.title()}"
            tw = d.textlength(label, font=fnt)
            d.text((x + (cw - tw) / 2, y + ch - 18), label, fill=(210, 210, 220, 255), font=fnt)
    path = os.path.join(ROOT, name)
    out.save(path, optimize=True)
    print(name, out.size, os.path.getsize(path), "bytes")


render(3, "lineup-3x.png")
render(2, "lineup-2x.png")
