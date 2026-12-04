# Skydreams — Technique Breakdown

**Source:** *Skydreams* by Frank Force (KilledByAPixel), JS1024 2026.
**Size:** 1,019 bytes of JavaScript (the JS1024 shim is not counted).
**Readable source:** ~9.3 KB. **Packed HTML:** ~1.3 KB.
**Repo:** https://github.com/KilledByAPixel/TinyCode/tree/main/1K/Skydreams

**Licence:** TinyCode is **all rights reserved, view/study only**. No source
code from it is copied into 1MB Arcade. This document is an original summary of
the ideas, for study.

---

## 1. The trick: a 3D game with no 3D engine

There are no models, textures, triangles, WebGL or z-buffer. The entire world is
a **7-wide endless grid of booleans** — one row is seven yes/no tiles. The player
is three numbers: `x`, `y`, `z`.

That is the whole world state. Everything else is presentation.

### 1.1 The projection

Every point is projected with a perspective divide:

```text
scale   = focal_length * screen_height / depth
screenX = screen_width/2  + (worldX - playerX + curve(depth)) * scale
screenY = screen_height/2 - (worldY - cameraHeight + lift(depth)) * scale
```

`curve()` and `lift()` are **not gameplay**. They are added only at projection
time:

- a squared term pushes the far track sideways,
- a cosine of `(z + depth)` makes it swing left/right,
- another squared term lifts the far track into the sky.

The track data stays a straight, flat grid. Only the picture bends. This is the
same trick used by old pseudo-3D arcade racers.

### 1.2 Painter's algorithm

Rows are drawn **far to near**. Near rows paint over far rows. No sorting, no
depth buffer. This works because the world is a regular track and the draw order
is known.

### 1.3 Blocks with no side walls

Each tile is drawn as:

1. a tall rectangle hanging from the back edge,
2. a darker rectangle hanging from the front edge,
3. a bright top quad.

The rectangles are upright and cannot tilt. But perspective + the curved
projection make the back edge and front edge not line up on screen. A sliver of
the back rectangle appears beside the front one, and the brain reads it as a
side wall. **No side geometry is drawn.**

This is the most reusable idea in the whole demo: **fake the geometry with
projection and draw order, not with more polygons.**

### 1.4 Colour

- Checkerboard: `(row + column) & 1`.
- Hue jumps every 128 rows; the world changes colour as you travel.
- No palette file, no stored colours.

---

## 2. Procedural track

The generator keeps only three things:

- where the track starts across the 7-wide grid,
- how wide it is,
- a gap counter.

Each new row has a ~10% chance to change width (2–4 tiles) and nudge sideways.
After enough solid rows, a gap can appear. Gaps get longer and more frequent with
distance.

Every cell is decided by one compact expression:

- the starting area is always solid,
- a small percentage of cells are “stray blocks” anywhere on the grid,
- otherwise a tile must be inside the track, outside the gap, and survive a
  distance-scaled hole punch.

Bitwise `&`/`|` are used instead of `&&`/`||` on 0/1 values; on integers they
give the same answer and save bytes.

### Collision

Since the world is a grid, collision is a lookup:

```text
row = floor(z)
col = floor(x)
solid = grid[row][col]
```

The 1K version intentionally does not guard the array edge. JavaScript returns
`undefined` outside the array; the code treats that as “no floor”. That is a
size trick, not a design pattern to copy blindly.

---

## 3. Sky and stars

- The sky is **500 thin horizontal stripes**, each with a small hue/lightness
  change. No `createLinearGradient` object.
- Adding distance to the hue makes the sky cycle colours.
- The stripes cover the whole canvas every frame, so the screen is cleared for
  free.
- One star per stripe; horizontal speed depends on the index for parallax;
  height uses a wrapped power curve; size is `index % 4`, so some stars are size
  zero and never appear.
- Because stripes paint bottom-up, later stripes cover stars near the top. The
  result is fewer stars in the bright sky and more in the dark lower sky, with
  no extra code.

This is a masterclass in **sharing one loop for several visual systems**.

---

## 4. The player

The “3D marble” is **99 stacked 2D circles**:

- each is slightly smaller,
- slightly brighter,
- offset a little up/right.

No lighting math. The stack reads as a shaded sphere.

A single squashed ellipse is the shadow, drawn only when there is a tile below.
That shadow is how the player judges a landing.

Canvas path tricks:

- `fill()` inside `beginPath()` to save a byte,
- `lineTo()` without `moveTo()` because `beginPath()` cleared the path,
- an end angle of `9` instead of `2π` because 9 is bigger than a full circle.

These are JavaScript/canvas golf tricks. They are interesting, but not portable
to C/raylib and not worth copying for maintainability.

---

## 5. Physics

Three ideas:

1. Mouse distance from the centre sets sideways speed.
2. A constant is subtracted from vertical speed each frame (gravity).
3. Forward speed ramps up with distance, then caps.

Landing:

- if the ball dips below ground and a tile is below, snap to the track,
- set vertical speed to **the mouse button value** (0 while released, 0.1 while
  held).

That is the entire jump system: land while holding the button and you bounce.
Hold it and you bunny-hop.

The landing check is forgiving; falling too far ends the update. The 1K version
has no reset — refresh the browser.

---

## 6. How 1,019 bytes is possible

1. Readable source: ~8 KB with comments.
2. Closure Compiler + Uglify: ~1,500 bytes.
3. RegPack: repeated substrings become single characters; a small
   self-extracting loop rebuilds and runs the program.
4. 41 substitutions; the unpacker counts toward the limit.

The counter-intuitive part: **write compressible code, not necessarily short
code**. The author deliberately duplicates drawing code instead of adding
helpers, because identical copies pack to almost nothing. Only two helpers
remain: colour and projection.

The JS1024 shim (canvas creation, sizing, 2D context) is not counted. With the
shim, the demo would be just over 1 KB. That transparency matters.

---

## 7. What transfers to 1MB Arcade

### Directly useful

- **Procedural assets instead of files.** The sky, stars, track, blocks, ball
  and shadow are all code.
- **Fake 3D with projection + painter order.** A future bonus game or a
  faux-3D racing mode could use this; no models or textures.
- **One primitive reused everywhere.** A rectangle/circle/quad can build an
  entire visual language.
- **Tiny level grammar.** A few counters and probabilities produce endless
  tracks; difficulty comes from distance.
- **Grid collision by lookup.** Snake, Minesweeper, 2048, Pac-Man-like games all
  benefit.
- **Shadows and stacked circles.** A cheap way to sell height and a shaded ball
  in sports/paddle games.
- **Palette/hue cycling and checkerboards.** Strong visual variety with almost
  no data.
- **“Fill the space.”** When you save bytes, spend them on feel: colour shifts,
  trails, shadows, polish.

### Not directly useful

- JavaScript minifiers, RegPack, `eval`, `with`, one-letter globals, and
  copy-paste-for-compression are JS-specific. C has a compiler, linker GC and
  LZMA; keep the C readable and let the toolchain do the work.
- Canvas path golf does not map to raylib; the equivalent is using shared draw
  helpers and batched primitives.
- The unguarded array-edge trick is a size hack, not a rule for our games.

### Legal boundary

TinyCode is **all rights reserved**. We study the ideas, not the code. If we
build a faux-3D game inspired by this, it must be an original implementation
with our own code, art, names and audio.

---

## 8. One-paragraph takeaway

Skydreams is not impressive because it is small. It is impressive because it
spends its tiny budget on the **right illusions**: a perspective divide, a
squared curve, a cosine, painter order, a stack of circles and a striped sky.
The code is small because the **world state** is small, not because the visuals
are cheap. That is the lesson for the 1MB Arcade: minimise state, maximise
illusion, and spend every saved byte on something the player can see or feel.

---

## 9. Implemented in C: Sky Drift

The idea is now a playable bonus in the classic build:

- Kit: [`classics/src/kits/sky_kit.c`](../classics/src/kits/sky_kit.c)
- Module: [`classics/src/games/skydrift.c`](../classics/src/games/skydrift.c)
- Controls: `LEFT/RIGHT` or `A/D` steer, `SPACE` jump, `R` restart.
- Sizes: **163 B** unique module, **5,075 B** shared kit.

What transferred:

| Skydreams idea | C/raylib implementation |
|---|---|
| Perspective divide | `sky_kit.c` `project()`: `focal * screenH / depth` |
| Track rows | 7 lanes × 256-row ring buffer |
| Painter's algorithm | draw rows far-to-near, then the player |
| Solid blocks | back/front screen-space boxes + bright top; side walls are an illusion |
| Squared curve | sideways push in the projection only, growing with depth² |
| Procedural gaps | row grammar with span shifts, stray side blocks, holes and 2–4 row gaps |
| Difficulty by distance | speed ramps with `pz`, gap frequency rises |
| Stacked-circle player | 99 pastel circles with a projected shadow |
| Shadow | projected ellipse at `y = 0` |
| Striped sky | 500 hue/lightness stripes, one star per stripe |
| Mouse steering | mouse x and mouse-button bunny hop, with keyboard fallback |

What is original:

- All C code, names, palette, track grammar, star sky, sphere, HUD, audio and
  menu art.
- No TinyCode source was copied. The implementation only follows the public
  technique ideas described above.

What is intentionally different:

- 960×540 internal render instead of the browser canvas, for smooth curves.
- Pastel saturation cap instead of the original's full hue range.
- Jump physics, reset and best score are tuned for a short arcade run.
- The road is a shared kit so future sky/racer variants can reuse it.
