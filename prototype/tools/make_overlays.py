#!/usr/bin/env python3
"""Author the prototype overlays against the exact Eris 16x32 anchors.

Hair and outfits use the base sprite's own head/body silhouette as a mask,
so they follow the character instead of looking like rectangles.

Marker colours in the PNGs:
  black   = outline
  white   = fill
  grey    = shadow
The web renderer maps those to the character palette.
"""

import os
from PIL import Image, ImageDraw, ImageFilter, ImageChops

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ERIS = os.environ.get(
    "ERIS_DIR",
    os.path.expanduser("~/Downloads/Eris Esra's Character Template 4.2"),
)
SIZE = "16x32"
CELL = 48
OUT = os.path.join(ROOT, "web", "assets")
os.makedirs(OUT, exist_ok=True)

sheet = Image.open(os.path.join(ERIS, SIZE, f"{SIZE} Idle-Sheet.png")).convert("RGBA")
cells = []
bboxes = []
for d in range(5):
    cell = sheet.crop((0, d * CELL, CELL, (d + 1) * CELL))
    cells.append(cell)
    b = cell.getchannel("A").getbbox()
    bboxes.append((b[0], b[1], b[2] - b[0], b[3] - b[1]))


def region(alpha, bbox, y0, y1):
    """Copy a vertical slice of the alpha mask into a full-cell mask."""
    out = Image.new("L", (CELL, CELL), 0)
    bx, by, bw, bh = bbox
    top = max(0, min(CELL, by + y0))
    bot = max(0, min(CELL, by + y1))
    if bot > top:
        out.paste(alpha.crop((0, top, CELL, bot)), (0, top))
    return out


def rect_mask(bbox, x0, y0, x1, y1):
    bx, by, bw, bh = bbox
    if x1 < x0:
        x0, x1 = x1, x0
    m = Image.new("L", (CELL, CELL), 0)
    d = ImageDraw.Draw(m)
    d.rectangle([bx + x0, by + y0, bx + x1, by + y1], fill=255)
    return m


def overlay_from_mask(mask, shadow=None):
    out = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    grown = mask.filter(ImageFilter.MaxFilter(3))
    ring = ImageChops.subtract(grown, mask)
    out.paste((0, 0, 0, 255), (0, 0), ring)
    out.paste((255, 255, 255, 255), (0, 0), mask)
    if shadow is not None:
        out.paste((128, 128, 128, 255), (0, 0), shadow)
    return out


def lower_shadow(mask):
    """Bottom edge of each column as a shadow."""
    sh = Image.new("L", (CELL, CELL), 0)
    px, sx = mask.load(), sh.load()
    for x in range(CELL):
        bottom = -1
        for y in range(CELL - 1, -1, -1):
            if px[x, y]:
                bottom = y
                break
        if bottom >= 0:
            sx[x, bottom] = 255
            if bottom - 1 >= 0 and px[x, bottom - 1]:
                sx[x, bottom - 1] = 255
    return sh


def side_shadow(mask):
    """Right and bottom edges as a soft shadow."""
    sh = Image.new("L", (CELL, CELL), 0)
    px, sx = mask.load(), sh.load()
    for y in range(CELL):
        for x in range(CELL):
            if not px[x, y]:
                continue
            right = x + 1 >= CELL or not px[x + 1, y]
            bottom = y + 1 >= CELL or not px[x, y + 1]
            if right or bottom:
                sx[x, y] = 255
    return sh


# ---------------------------------------------------------------- hair

def hair_short(d, bbox, alpha):
    bx, by, bw, bh = bbox
    w = bw
    cx = w // 2
    head = region(alpha, bbox, 0, 11)
    if d < 3:
        cut = cx - 4
        cut2 = cx + 4
        ImageDraw.Draw(head).rectangle(
            [bx + cut, by + 4, bx + cut2, by + 11], fill=0
        )
    hair = head
    # a light fringe on each side of the forehead, leaving the centre open
    fringe = rect_mask(bbox, max(0, cx - 4), 4, max(0, cx - 2), 4)
    fringe = ImageChops.lighter(fringe, rect_mask(bbox, min(w - 1, cx + 2), 4, min(w - 1, cx + 4), 4))
    hair = ImageChops.lighter(hair, fringe)
    return hair


def hair_bob(d, bbox, alpha):
    bx, by, bw, bh = bbox
    w = bw
    hair = hair_short(d, bbox, alpha)
    # side hair down to the shoulders
    for side in (0, 1):
        if side == 0:
            x0, x1 = 0, 2
        else:
            x0, x1 = w - 3, w - 1
        hair = ImageChops.lighter(hair, rect_mask(bbox, x0, 6, x1, 13))
    # rounded bottom
    hair = ImageChops.lighter(hair, rect_mask(bbox, 0, 13, 1, 14))
    hair = ImageChops.lighter(hair, rect_mask(bbox, w - 2, 13, w - 1, 14))
    if d >= 3:
        hair = ImageChops.lighter(hair, region(alpha, bbox, 0, 13))
        hair = ImageChops.lighter(hair, rect_mask(bbox, 1, 13, w - 2, 14))
    return hair


def hair_ponytail(d, bbox, alpha):
    bx, by, bw, bh = bbox
    w = bw
    cx = w // 2
    hair = hair_short(d, bbox, alpha)
    if d >= 3:
        tail = rect_mask(bbox, cx - 1, 4, cx + 1, 14)
        tie = rect_mask(bbox, cx - 2, 4, cx + 2, 5)
    else:
        tail = rect_mask(bbox, w - 1, 5, min(w + 2, 18), 13)
        tie = rect_mask(bbox, w - 2, 5, w, 6)
    hair = ImageChops.lighter(hair, tail)
    hair = ImageChops.lighter(hair, tie)
    return hair


# ---------------------------------------------------------------- outfits

def outfit_tee(d, bbox, alpha):
    bx, by, bw, bh = bbox
    w = bw
    cx = w // 2
    body = region(alpha, bbox, 11, 20)
    # short sleeves: leave the lower arms bare
    ImageDraw.Draw(body).rectangle([bx, by + 15, bx + 1, by + 20], fill=0)
    ImageDraw.Draw(body).rectangle([bx + w - 2, by + 15, bx + w - 1, by + 20], fill=0)
    return body


def outfit_hoodie(d, bbox, alpha):
    bx, by, bw, bh = bbox
    w = bw
    cx = w // 2
    body = region(alpha, bbox, 11, 20)
    # leave the hands bare at the bottom of the sleeves
    ImageDraw.Draw(body).rectangle([bx, by + 18, bx + 1, by + 20], fill=0)
    ImageDraw.Draw(body).rectangle([bx + w - 2, by + 18, bx + w - 1, by + 20], fill=0)
    # hood rim around the neck / behind the head
    rim = rect_mask(bbox, 3, 9, 5, 11)
    rim = ImageChops.lighter(rim, rect_mask(bbox, w - 6, 9, w - 4, 11))
    rim = ImageChops.lighter(rim, rect_mask(bbox, 4, 11, w - 5, 11))
    if d >= 3:
        rim = ImageChops.lighter(rim, region(alpha, bbox, 7, 12))
    return ImageChops.lighter(body, rim)


def outfit_overalls(d, bbox, alpha):
    bx, by, bw, bh = bbox
    w = bw
    cx = w // 2
    body = region(alpha, bbox, 11, 22)
    # keep only the bib, straps, and lower part; leave the shirt sides visible
    bib = rect_mask(bbox, cx - 4, 11, cx + 4, 18)
    straps = rect_mask(bbox, 3, 11, 4, 15)
    straps = ImageChops.lighter(straps, rect_mask(bbox, w - 5, 11, w - 4, 15))
    lower = rect_mask(bbox, 2, 18, w - 3, 22)
    mask = Image.new("L", (CELL, CELL), 0)
    for part in (bib, straps, lower):
        mask = ImageChops.lighter(mask, ImageChops.multiply(part, body))
    # pocket shadow is part of the mask for now
    return mask


# ---------------------------------------------------------------- expressions

def expression(kind, bbox, d=0):
    bx, by, bw, bh = bbox
    w = bw
    cx = bx + w // 2
    ey = by + 6
    my = by + 9
    side = d == 2
    skin = Image.new("L", (CELL, CELL), 0)
    blush = Image.new("L", (CELL, CELL), 0)
    white = Image.new("L", (CELL, CELL), 0)
    dark = Image.new("L", (CELL, CELL), 0)
    sd = ImageDraw.Draw(skin)
    bd = ImageDraw.Draw(blush)
    wd = ImageDraw.Draw(white)
    dd = ImageDraw.Draw(dark)

    # rounded face patch, inside the hair opening
    if side:
        sd.rectangle([cx - 4, by + 4, cx + 1, by + 4], fill=255)
        sd.rectangle([cx - 4, by + 5, cx + 2, by + 10], fill=255)
        sd.rectangle([cx - 3, by + 11, cx + 2, by + 11], fill=255)
        bd.rectangle([cx + 1, by + 9, cx + 2, by + 9], fill=255)
    else:
        sd.rectangle([cx - 3, by + 4, cx + 3, by + 4], fill=255)
        sd.rectangle([cx - 4, by + 5, cx + 4, by + 10], fill=255)
        sd.rectangle([cx - 3, by + 11, cx + 3, by + 11], fill=255)
        bd.rectangle([cx - 4, by + 9, cx - 4, by + 9], fill=255)
        bd.rectangle([cx + 4, by + 9, cx + 4, by + 9], fill=255)

    if kind == "neutral":
        if side:
            wd.rectangle([cx - 2, ey, cx - 1, ey + 1], fill=255)
            dd.rectangle([cx - 2, ey, cx - 2, ey], fill=255)
            dd.rectangle([cx - 1, my, cx - 1, my], fill=255)
        else:
            wd.rectangle([cx - 3, ey, cx - 2, ey + 1], fill=255)
            wd.rectangle([cx + 2, ey, cx + 3, ey + 1], fill=255)
            dd.rectangle([cx - 2, ey, cx - 2, ey], fill=255)
            dd.rectangle([cx + 2, ey, cx + 2, ey], fill=255)
            dd.rectangle([cx, my, cx, my], fill=255)
    elif kind == "happy":
        if side:
            dd.rectangle([cx - 2, ey, cx - 1, ey], fill=255)
            dd.rectangle([cx - 2, my, cx, my], fill=255)
            dd.point([(cx - 3, my - 1)], fill=255)
        else:
            dd.rectangle([cx - 3, ey, cx - 2, ey], fill=255)
            dd.rectangle([cx + 2, ey, cx + 3, ey], fill=255)
            dd.rectangle([cx - 2, my, cx + 1, my], fill=255)
            dd.point([(cx - 3, my - 1), (cx + 2, my - 1)], fill=255)
    elif kind == "angry":
        if side:
            wd.rectangle([cx - 2, ey, cx - 1, ey + 1], fill=255)
            dd.rectangle([cx - 2, ey, cx - 1, ey], fill=255)
            dd.rectangle([cx - 1, ey + 1, cx - 1, ey + 1], fill=255)
            dd.rectangle([cx - 2, my, cx, my], fill=255)
            dd.point([(cx - 3, my + 1)], fill=255)
        else:
            wd.rectangle([cx - 3, ey, cx - 2, ey + 1], fill=255)
            wd.rectangle([cx + 2, ey, cx + 3, ey + 1], fill=255)
            dd.rectangle([cx - 3, ey, cx - 2, ey], fill=255)
            dd.rectangle([cx + 2, ey, cx + 3, ey], fill=255)
            dd.rectangle([cx - 2, ey + 1, cx - 2, ey + 1], fill=255)
            dd.rectangle([cx + 2, ey + 1, cx + 2, ey + 1], fill=255)
            dd.rectangle([cx - 2, my, cx + 1, my], fill=255)
            dd.point([(cx - 3, my + 1), (cx + 2, my + 1)], fill=255)
    elif kind == "surprised":
        if side:
            wd.rectangle([cx - 2, ey - 1, cx - 1, ey + 1], fill=255)
            dd.rectangle([cx - 1, ey, cx - 1, ey], fill=255)
            dd.rectangle([cx - 1, my, cx, my + 1], fill=255)
            dd.rectangle([cx - 2, ey - 3, cx - 1, ey - 3], fill=255)
        else:
            wd.rectangle([cx - 3, ey - 1, cx - 2, ey + 1], fill=255)
            wd.rectangle([cx + 2, ey - 1, cx + 3, ey + 1], fill=255)
            dd.rectangle([cx - 2, ey, cx - 2, ey], fill=255)
            dd.rectangle([cx + 2, ey, cx + 2, ey], fill=255)
            dd.rectangle([cx - 1, my, cx, my + 1], fill=255)
            dd.rectangle([cx - 3, ey - 3, cx - 2, ey - 3], fill=255)
            dd.rectangle([cx + 2, ey - 3, cx + 3, ey - 3], fill=255)

    out = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    out.paste((255, 0, 255, 255), (0, 0), skin)
    out.paste((255, 128, 192, 255), (0, 0), blush)
    out.paste((245, 240, 230, 255), (0, 0), white)
    out.paste((47, 37, 34, 255), (0, 0), dark)
    return out

# ---------------------------------------------------------------- build

def clothing_shadow(mask, bbox, name):
    """Edges plus seams and small details, only where the garment exists."""
    bx, by, bw, bh = bbox
    w = bw
    cx = w // 2
    sh = side_shadow(mask)
    detail = Image.new("L", (CELL, CELL), 0)
    dr = ImageDraw.Draw(detail)
    # arm seams
    dr.rectangle([bx + 2, by + 12, bx + 2, by + 18], fill=255)
    dr.rectangle([bx + w - 3, by + 12, bx + w - 3, by + 18], fill=255)
    if name == "outfit_hoodie.png":
        # pocket + drawstrings
        dr.rectangle([bx + 5, by + 16, bx + w - 6, by + 16], fill=255)
        dr.rectangle([bx + cx - 1, by + 12, bx + cx - 1, by + 15], fill=255)
        dr.rectangle([bx + cx + 2, by + 12, bx + cx + 2, by + 15], fill=255)
    if name == "outfit_overalls.png":
        # bib pocket
        if w >= 14:
            dr.rectangle([bx + 6, by + 15, bx + w - 7, by + 17], fill=255)
    detail = ImageChops.multiply(detail, mask)
    return ImageChops.lighter(sh, detail)


def save_sheet(name, maker):
    sheet_out = Image.new("RGBA", (CELL * 5, CELL), (0, 0, 0, 0))
    for d, bbox in enumerate(bboxes):
        alpha = cells[d].getchannel("A")
        mask = maker(d, bbox, alpha)
        shadow = None if name.startswith("hair") else clothing_shadow(mask, bbox, name)
        ov = overlay_from_mask(mask, shadow)
        sheet_out.alpha_composite(ov, (d * CELL, 0))
    path = os.path.join(OUT, name)
    sheet_out.save(path, optimize=True)
    print(f"{name}: {os.path.getsize(path)} bytes")


for name, maker in [
    ("hair_short.png", hair_short),
    ("hair_bob.png", hair_bob),
    ("hair_ponytail.png", hair_ponytail),
    ("outfit_tee.png", outfit_tee),
    ("outfit_hoodie.png", outfit_hoodie),
    ("outfit_overalls.png", outfit_overalls),
]:
    save_sheet(name, maker)

for kind in ["neutral", "happy", "angry", "surprised"]:
    out = Image.new("RGBA", (CELL * 5, CELL), (0, 0, 0, 0))
    for d in range(3):
        out.alpha_composite(expression(kind, bboxes[d], d), (d * CELL, 0))
    path = os.path.join(OUT, f"face_{kind}.png")
    out.save(path, optimize=True)
    print(f"face_{kind}.png: {os.path.getsize(path)} bytes")
