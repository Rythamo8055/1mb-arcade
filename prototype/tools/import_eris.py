#!/usr/bin/env python3
"""Import the Eris Esra 16x32 sheets into a trimmed, packed atlas + metadata.

The prototype uses the same pipeline the final game will use:
  - read the action sheets
  - trim every 48x48 cell to its alpha bbox
  - preserve the cell-relative offset
  - pack into one atlas
  - read the .aseprite frame durations for timing
"""

import json
import os
import struct
import sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ERIS = os.environ.get(
    "ERIS_DIR",
    os.path.expanduser("~/Downloads/Eris Esra's Character Template 4.2"),
)
SIZE = "16x32"
CELL = 48
OUT = os.path.join(ROOT, "web", "assets")

ACTIONS = [
    # key, sheet name, loop
    ("idle", "Idle", True),
    ("walk", "Walk", True),
    ("run", "Run", True),
    ("jump", "Jump", False),
    ("punch", "Punch", False),
    ("hit", "Hit", False),
    ("interact", "Interact", False),
    ("rotate", "Rotate", False),
]

DIRECTIONS = ["down", "down_side", "side", "up_side", "up"]


def aseprite_durations(path, frames):
    """Read frame durations (ms) from an .aseprite file."""
    data = open(path, "rb").read()
    if len(data) < 128 or struct.unpack_from("<H", data, 4)[0] != 0xA5E0:
        return [100] * frames
    count = struct.unpack_from("<H", data, 6)[0]
    off = 128
    durs = []
    for _ in range(min(count, frames)):
        fsize, fmagic, old, dur, _, new = struct.unpack_from("<IHHHHI", data, off)
        durs.append(dur or 100)
        off += fsize
    while len(durs) < frames:
        durs.append(100)
    return durs


def extract_action(key, sheet_name, loop):
    path = os.path.join(ERIS, SIZE, f"{SIZE} {sheet_name}-Sheet.png")
    im = Image.open(path).convert("RGBA")
    cols, rows = im.width // CELL, im.height // CELL
    apath = os.path.join(ERIS, SIZE, f"{SIZE} {sheet_name}.aseprite")
    durs = aseprite_durations(apath, rows * cols)
    per = cols
    dirs = []
    for d in range(rows):
        frames = []
        for f in range(cols):
            cell = im.crop((f * CELL, d * CELL, (f + 1) * CELL, (d + 1) * CELL))
            bbox = cell.getchannel("A").getbbox()
            if not bbox:
                continue
            frame = cell.crop(bbox)
            dur_index = d * per + f
            frames.append(
                {
                    "img": frame,
                    "bx": bbox[0],
                    "by": bbox[1],
                    "w": frame.width,
                    "h": frame.height,
                    "dur": durs[dur_index] if dur_index < len(durs) else 100,
                }
            )
        dirs.append(frames)
    # rotate is a single row; expose it as one direction
    if key == "rotate":
        dirs = [dirs[0]] if dirs else []
    return {
        "key": key,
        "loop": loop,
        "dirs": dirs,
    }


def pack(frames, width=256, pad=1):
    """Simple shelf packer. Returns positions in the same order."""
    order = sorted(range(len(frames)), key=lambda i: (-frames[i]["h"], -frames[i]["w"]))
    x = y = row_h = 0
    placed = {}
    for i in order:
        w, h = frames[i]["w"], frames[i]["h"]
        if x + w + pad > width:
            x = 0
            y += row_h + pad
            row_h = 0
        placed[i] = (x, y)
        x += w + pad
        row_h = max(row_h, h)
    height = y + row_h + pad
    hpow = 1
    while hpow < height:
        hpow *= 2
    return width, hpow, placed, order


def main():
    if not os.path.isdir(ERIS):
        sys.exit(f"missing Eris folder: {ERIS}")
    os.makedirs(OUT, exist_ok=True)

    actions = {}
    all_frames = []
    for key, sheet, loop in ACTIONS:
        info = extract_action(key, sheet, loop)
        actions[key] = {
            "loop": loop,
            "dirs": len(info["dirs"]),
            "frames": [len(d) for d in info["dirs"]],
        }
        for d, frames in enumerate(info["dirs"]):
            for f, frame in enumerate(frames):
                frame["key"] = key
                frame["dir"] = d
                frame["frame"] = f
                all_frames.append(frame)

    atlas_w, atlas_h, placed, order = pack(all_frames)
    atlas = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))
    meta = {
        "atlas": "base_atlas.png",
        "cell": CELL,
        "frameW": 16,
        "frameH": 32,
        "directions": DIRECTIONS,
        "actions": actions,
        "frames": {},
    }
    for key, _, _ in ACTIONS:
        meta["frames"][key] = [[] for _ in range(actions[key]["dirs"])]

    for i, frame in enumerate(all_frames):
        x, y = placed[i]
        atlas.alpha_composite(frame["img"], (x, y))
        meta["frames"][frame["key"]][frame["dir"]].append(
            {
                "x": x,
                "y": y,
                "w": frame["w"],
                "h": frame["h"],
                "bx": frame["bx"],
                "by": frame["by"],
                "dur": frame["dur"],
            }
        )

    atlas_path = os.path.join(OUT, "base_atlas.png")
    atlas.save(atlas_path, optimize=True)
    with open(os.path.join(OUT, "base_atlas.json"), "w") as f:
        json.dump(meta, f, separators=(",", ":"))

    total = len(all_frames)
    print(f"frames: {total}")
    print(f"atlas: {atlas_w}x{atlas_h}  {os.path.getsize(atlas_path)} bytes")
    print(f"json:  {os.path.getsize(os.path.join(OUT, 'base_atlas.json'))} bytes")
    for key, _, _ in ACTIONS:
        print(f"  {key:10s} dirs={actions[key]['dirs']} frames={actions[key]['frames']}")


if __name__ == "__main__":
    main()
