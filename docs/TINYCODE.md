# TinyCode — Repo Survey and Reading Guide

**Repo:** https://github.com/KilledByAPixel/TinyCode
**Author:** Frank Force (KilledByAPixel)
**Local study clone:** `reference/TinyCode/` (gitignored)
**Commit:** `8f50f12`

**Licence: all rights reserved, view/study only.** The license forbids use,
copying, modification, merging, publishing, distribution, sublicensing, selling
or derivative works without written permission. Some individual files carry a
different header (the FreeCell source mentions CC BY-NC-SA 3.0); check each
file. We do **not** copy any of this code into 1MB Arcade. This document is an
original survey.

---

## 1. What is in the repo

| Section | Examples | What to learn |
|---|---|---|
| 64 B | Mini Maze | A whole game in a page of code; maze/state minimalism |
| 128 B | Heart Attack, All My Circuits | Visual demos; math as art |
| 256 B demos | City in a Bottle (raycasting, 473 B), Bitwise Liminal, Micro Marathon, Bloodstream, Doodle Structures, Gas Rainbow, Fireworks, Fireplace, Blind Madness, City Ruins | Procedural visuals, raycasting, particles, palette tricks |
| 256 B games | Cross My Heart (Frogger, 253 B), BitBall, Wolf 256 (3D maze), My Heart Jumped (platformer), Minisweeper | Complete loops in a few hundred bytes |
| 512 B | Mountain Run (parallax landscape, 507 B) | Layered parallax, cheap scenery |
| 1K | Skydreams, One More Byte, Ant1k Attack, Batafuraiko, Lu1ky Pinball, Stormy Window, Flood Lines, U1KE, Digilemma, Queen's Gambit, FreeCell 1k, Min Bytes, ZzFX | Real games, procedural 3D, card UI, physics, audio |
| 2K | Hue Jumper | 3D racing with generated levels |
| 13K | SP13KTRA, Sunshine Golf, Driven Wild, Space Huggers, Bounce Back, L1TTLE PAWS, OS13K, NoteCraft, Egg Time Rewind | Scope, polish, content, engines |

The README also links technical writeups (City in a Bottle raycasting, 1Keys,
Lu1ky Pinball, Hue Jumper 2K) and a JS size-coding talk.

---

## 2. Representative examples

### Skydreams — 1,019 B

Procedural 3D track with projection, painter's algorithm, fake side walls,
generated gaps, striped sky, stacked-circle ball and mouse physics. Full
breakdown: [SKYDREAMS.md](SKYDREAMS.md). Implemented as the bonus **Sky Drift**
kit in C: [classics/README.md](../classics/README.md).

### City in a Bottle — 473 B

A raycasted city with shadows in a single canvas. The lesson: a grid + a ray
march + a palette can create a 3D-looking scene without models. Useful reference
for a future faux-3D bonus game, not for Pong/Snake.

### Cross My Heart — 253 B

A Frogger-like game in 253 bytes. The lesson: a grid, a few entities, and a
tiny state machine are enough for a complete classic loop. This is directly
relevant to Road Hopper.

### Mountain Run — 507 B

Layered parallax mountains, a runner, and simple animation. The lesson: draw
order and a handful of procedural shapes can create depth and motion without
art files. Useful for menu backgrounds and a future racing game.

### Lu1ky Pinball — 1K-class

Pinball physics with flippers, slingshots, a launcher, score bumpers and a
clover arrangement. The lesson: circle/segment collision and a few impulses go
a long way. Relevant to a future pinball/sports kit.

### FreeCell 1k — 1,023 B of JS

A card game with a full deck, piles, drag/drop, rules and text rendering. The
lesson: cards are data + text + a few rectangles; you do not need card images.
Directly relevant to Blackjack and Solitaire.

### Minisweeper — 256 B

Minesweeper in 256 bytes. The lesson: grid generation, neighbor counts, flood
fill and flag state can be extremely small. Directly relevant to Minefield.

### ZzFX / Min Bytes / U1KE / 1Keys — audio

Tiny sound-effect and music systems driven by math. The lesson: synthesized
audio is a few lines of code and no files. Relevant to the shared synth engine
for the Classic 10.

### Hue Jumper — 2K

3D racing with generated levels, a follow camera, speed and track curvature.
The lesson: the Skydreams projection ideas scale up to a full racing loop with
only a few more rules. A good stretch reference if we add a faux-3D racer.

---

## 3. Technique map

| Technique | Examples | Use in 1MB Arcade |
|---|---|---|
| Perspective divide / fake 3D | Skydreams, Hue Jumper, City in a Bottle | Optional bonus racer; not the Classic 10 |
| Raycasting | City in a Bottle, Wolf 256 | Future 3D maze/racer, not Pong/Snake |
| Painter's algorithm | Skydreams, Mountain Run | 2.5D backgrounds, layered scenes |
| Procedural generation | Skydreams, City in a Bottle, Mountain Run, Hue Jumper | Track/maze/brick/wave generation |
| Grid + bitmask state | Snake, Minesweeper, Frogger, 2048 | Core of the classic modules |
| Palette/hue cycling | Skydreams, City in a Bottle, Mountain Run | Menu backgrounds, game themes |
| Stacked primitives | Skydreams ball | Sports balls, shadows, UI glows |
| Canvas path tricks | Skydreams, Mountain Run | Not portable to C/raylib |
| Tiny physics | Lu1ky Pinball, One More Byte, BitBall | Paddle, pinball, sports |
| Card data/UI | FreeCell 1k | Blackjack, Solitaire |
| Synth audio | ZzFX, Min Bytes, U1KE, 1Keys | Shared synth for all games |
| Minification/packing | RegPack, Closure, Uglify | JS-specific; C uses compiler/LZMA |

---

## 4. Suggested reading order

1. **Skydreams** — the size mindset and procedural 3D.
2. **City in a Bottle** — raycasting in 473 B.
3. **Mountain Run** — parallax and layered scenery.
4. **Cross My Heart** — a complete Frogger loop in 253 B.
5. **Minisweeper** — grid state and flood fill.
6. **Lu1ky Pinball** — physics and collision.
7. **FreeCell 1k** — cards as data and text.
8. **ZzFX** — synthesized sound effects.
9. **Hue Jumper** — 3D racing with generated levels.
10. **The 13K games** — scope, polish and content.

Read the readable `index.html` and the packed `index1k.html` side by side. The
gap between them is the lesson.

---

## 5. What to take into our C/raylib classic core

- **Small state is the real size win.** Skydreams' world is a grid of booleans
  plus three player numbers. Our Snake is a body array; Pong is two paddles and
  a ball; Block Drop is a 10×20 board. Keep the simulation state small.
- **Procedural presentation.** Sky, stars, gradients, patterns, shadows, glows
  and particles are code, not assets.
- **One primitive, many uses.** A rectangle/circle/quad can build the entire
  visual language; this keeps the renderer and the modules small.
- **Generated content with a tiny grammar.** A few counters + probabilities can
  make endless levels; use seeds for replay.
- **Spend saved bytes on feel.** Trails, shadows, screen shake, palettes and
  transitions are worth more than extra content.
- **Measure the marginal module size**, not just the source length. Our Paddle
  Duel, Nibble and Block Drop have 148 B, 151 B and 206 B unique modules; their
  shared kits are 5.0, 2.6 and 6.9 KB. A 1.5 KB per-game budget is real once the
  kit is amortized across ten games.

## 6. What not to take

- **No code copying.** TinyCode is all rights reserved; study only.
- **No JS golf in C.** RegPack, `eval`, `with`, one-letter globals and
  copy-paste-for-compression are not appropriate for our maintainable C.
- **No unguarded array tricks.** The 1K demo can rely on JavaScript
  `undefined`; our C must be correct.
- **No browser-shim assumptions.** The JS1024 shim is not counted; our 1 MB
  budget counts the whole shipped artifact.

---

## 7. Local access

```bash
cd reference/TinyCode
python3 -m http.server 8081
```

Open `http://localhost:8081/1K/Skydreams/` and compare:

- `index.html` — readable source, ~9.3 KB
- `index1k.html` — packed demo, ~1.3 KB file / 1,019 B of JS

The clone is gitignored. Do not commit or redistribute it.
