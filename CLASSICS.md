# Classic Arcade — Active Plan

**Status:** complete · 100 games shipped across Waves 1–9
**Rules source of truth:** [RULES.md](RULES.md)
**Companion:** [PLAN.md](PLAN.md), [CATALOG.md](CATALOG.md)

---

## 0. The decision

We are building **Classic Arcade first**: ten recognisable, rules-faithful
classic games, all made from **procedural shapes, text, patterns and synthesised
sound** — no sprite sheets for the games.

The character is **not** in the playfield for this track. The Eris character
remains a separate mascot/launcher experiment. Classic arcade games are
abstract; they do not need a character atlas, and keeping them procedural keeps
the collection fully original and licence-clean.

The first ten:

| # | Working title | Classic | Rules source | Target |
|---:|---|---|---|---:|
| 1 | **Paddle Duel** | Pong | Atari Ultra Pong / 2600 Pong Sports | 0.2 KB |
| 2 | **Nibble** | Snake | Nokia 3285 manual | 0.2 KB |
| 3 | **Brick Buster** | Breakout | Atari Breakout TM-058 | 0.5 KB |
| 4 | **Block Drop** | Tetris Guideline | Tetris Guideline / 2009 Design Guideline | 0.2 KB |
| 5 | **Rock Storm** | Asteroids | Atari Asteroids TM-143 | 0.5 KB |
| 6 | **Space Raiders** | Space Invaders | Taito TRIMLINE manual | 0.5 KB |
| 7 | **Number Merge** | 2048 | Gabriele Cirulli original | 0.5 KB |
| 8 | **Minefield** | Minesweeper | Microsoft classic rules | 0.5 KB |
| 9 | **Blackjack** | Blackjack | ALC Live Blackjack rules | 1.0–1.5 KB |
| 10 | **Road Hopper** | Frogger | Hasbro manual + arcade scoring | 0.5 KB |

The target is the **unique module payload**; the genre kit is shared separately.

All ten Classic modules are built, plus the bonus Sky Drift. See [classics/README.md](classics/README.md).

Every rule, score value, win condition and adaptation is in
[RULES.md](RULES.md). No invented mechanics. If we omit an advanced rule
(Block Drop T-spin, Blackjack insurance), it is listed as omitted and the game
does not claim to include it.

---

## 1. Why these ten

- They are immediately recognisable.
- They are built from simple shapes; no art pipeline.
- They cover action, arcade, puzzle and cards.
- They exercise the shared core in different ways: real-time physics, grid
  movement, falling blocks, waves, turn-based cards.
- They can be made rules-faithful in small modules.
- They avoid the Eris licence and the 30 KB character atlas.

---

## 2. Procedural assets — the rule

No sprite sheets for the Classic 10. The shared core draws:

- rectangles, circles, lines, polygons;
- grids, stars, scanlines, noise, patterns;
- text with one 8×8 bitmap font;
- particles, trails, screen shake, flashes;
- synthesised beeps, noise, arpeggios and simple music.

| Asset | Approach |
|---|---|
| Paddles, balls, bricks, snakes, blocks, ships, ghosts, cards | shapes |
| Mazes, waves, level layouts | seeded procedural generation |
| Card faces / suits | text + shapes |
| Backgrounds | palette + procedural patterns |
| Font | one shared 8×8 bitmap font (1–2 KB) |
| Audio | synth engine; no samples |
| Character | not in the playfield; launcher mascot only |

Why: smaller, fully original, no licence baggage, and easy to vary per game.
The trade-off is that procedural art needs a strong shared art direction — one
palette, chunky shapes, clear outlines, consistent UI. That is a design task,
not an asset budget task.

The **font** is the one shipped art asset. Everything else is code.

---

## 3. Engine: a new small 2D core, not Out on Parole

The exact Out on Parole engine is **927–997 KB for one game**. Adding 100 games
at 5 KB is ~1.4 MB. It is also a 3D open-world engine; most of it is irrelevant.

Instead:

- C11 + raylib (or a custom platform layer later).
- One shared 2D core, one binary.
- 480×270 virtual resolution, integer-scaled.
- 60 Hz fixed simulation.
- One 8×8 font; no sprite assets.
- A `Game` module API: init/update/draw; no per-game runtime.
- A menu/launcher that lists the games.
- Later: compile the same modules to WASM for the web.

Reuse the **techniques** from Out on Parole: `-Os`, LTO, function sections,
GC sections, strip, procedural assets, synth audio, LZMA for any packed data,
CI size gate. Do not reuse the 3D engine.

---

## 4. Architecture

```text
classics/
  core/        input, drawing, text, palette, audio, RNG, timing, menu
  games/       paddle.c, snake.c, blockdrop.c, ...
  main.c       window, virtual screen, module registry, menu
  tools/       size report, screenshot harness, rules tests
```

Core API (sketch):

```c
typedef struct {
    bool left, right, up, down;
    bool action, rotate_cw, rotate_ccw, hold, restart, back;
} Input;

void c_rect(float x, float y, float w, float h, CColor c);
void c_circle(float x, float y, float r, CColor c);
void c_line(float x0, float y0, float x1, float y1, CColor c);
void c_text(float x, float y, const char *s, CColor c);
Input c_input(void);
float c_dt(void);
unsigned c_rnd(void);
```

`Game`:

```c
typedef struct {
    const char *title;
    const char *subtitle;
    int bytes_budget;
    void (*init)(void);
    void (*update)(Input in, float dt);
    void (*draw)(void);
} Game;
```

Rules:

- One shared core; no per-game engine.
- No dynamic loading.
- No sprite sheets.
- No per-game font/audio bank.
- Unique module target ≤1.5 KB; shared genre kits are 2–12 KB.
- All modules and kits compile into one binary.

---

## 5. Size budget

| Layer | Target |
|---|---:|
| Core + raylib + audio + pixel UI | 400–450 KB |
| 10 shared genre kits | 30–60 KB |
| 100 unique game modules at ≤1.5 KB average | 50–150 KB |
| Menu/launcher/UI | included in core |
| Mascot (optional) | 0–30 KB |
| Headroom | 100–200 KB |
| **Total** | **~600–800 KB** |

The measured 3-game core is **427,496 bytes** stripped, including raylib, audio,
the pastel menu/HUD and three shared kits. That is the realistic floor for this
presentation level.

The 1.5 KB target is a **unique compiled payload** inside the shared binary, not
a standalone executable. The current measured average is **213 bytes across 100
games** (the first three were 148 / 151 / 206 bytes). The kit is the reusable
part; at ten games per kit the amortized average is **2,969 bytes of kit plus 213 bytes of module per game**. See
[docs/KITS.md](docs/KITS.md).

---

## 6. First three modules

### 6.1 Paddle Duel

- First to 15 (Ultra Pong); serve to loser; speed ramp; paddle angle.
- 1P vs CPU; optional local 2P.
- Shapes only; no art.
- Target 2–3 KB.
- Tests: serve direction, score at 15, angle, speed ramp.

### 6.2 Nibble

- Nokia Snake rules; grid; wall/self death; food; speed levels.
- Score based on food/length.
- Shapes only; no art.
- Target 2–3 KB.
- Tests: wall, self, growth, speed, restart.

### 6.3 Block Drop

- Tetris Guideline core: 10×20, 7-bag, SRS, hold, ghost, next 5, 0.5 s lock
  delay, line clears, level speed.
- Base Guideline scoring + B2B + combo. T-spin/perfect clear deferred and
  clearly listed as not in v1.
- Shapes only; no art.
- Target 8–12 KB.
- Tests: bag contains all 7; SRS kicks; hold once; lock delay; line scoring;
  top-out.

If Block Drop cannot fit in 12 KB with the core rules and feel, we simplify
the rules **and update RULES.md**, not silently ship a different game.

---

## 7. Quality bar

A classic is “right” when the rules are faithful and the feel is immediate:

- Input latency under one frame; no lost inputs.
- Deterministic 60 Hz; pause/restart.
- Clear score, lives/balls, level, and game-over state.
- Sound feedback for every meaningful action.
- One juice element per game (shake, flash, particles, hit-stop).
- Keyboard and gamepad; touch later.
- 60 FPS on a mid-range laptop.
- No crash, soft-lock or NaN.
- Rules test passes; size within budget.
- A 30-second first-time-player test: the goal and controls are obvious.

The **10 anchor games** must be excellent. The 100 is the long-term headline;
the Classic 10 is the first release.

---

## 8. Trademarks and licensing

- Use original titles, logos, art, music and characters.
- Mechanics and rules are implemented from the official manuals/guidelines.
- Do not use “Pong”, “Breakout”, “Asteroids”, “Space Invaders”, “Frogger”,
  “Tetris” or their logos as the game titles/branding.
- Do not use Korobeiniki or the Tetris logo/colors as branding.
- The classic games are fully original code/art/audio; no Eris assets.
- The Eris character remains optional and private; it is not part of the
  Classic 10 playfields.

---

## 9. Roadmap

### Phase 0 — Core + 3 games (1–2 weeks)

- 2D core, pastel pixel menu, virtual screen, input, shapes, text, synth bank.
- Paddle Duel, Nibble, Block Drop.
- Rules tests.
- Size report: core binary + per-module object sizes.
- Screenshots for each game.

**Exit:** three playable games; module sizes measured; no rule deviations.

### Phase 1 — Classic 10 (3–5 weeks)

- Brick Buster, Rock Storm, Space Raiders, Number Merge, Minefield, Blackjack,
  Road Hopper.
- Shared rules tests.
- Scoring, high scores, pause, gamepad, sound.
- Playtest each against its manual.

**Exit:** 10 complete games; 10 anchor-quality; every unique module ≤1.5 KB;
whole artifact under 1 MB.

### Phase 2 — Expand to 30, then 100 (8–12 weeks)

- Add more classics and variants: Centipede-like, Q*bert-like, Pinball,
  Air Hockey, Mini Golf, Bowling, Darts, Pool, Solitaire, Checkers, Reversi,
  Connect Four, Battleship, Sudoku, Match-3, Sokoban, etc.
- Keep the 1.5 KB unique-module average; share kits across variants.
- Curate; cut/replace weak games.
- Add the launcher mascot/creator later, optional.

### Phase 3 — Web release

- Compile the same core/modules to WASM.
- Single HTML/WASM bundle; Brotli size gate.
- Touch controls, leaderboards, shareable seeds/replays.

---

## 10. Open decisions

1. **Block Drop depth:** full T-spin scoring or Guideline core + B2B/combo?
   Recommendation: core first, T-spin later; document.
2. **Paddle Duel match length:** first to 15 (Ultra Pong) or 21 (2600)?
   Recommendation: 15 default; 21 as a long-match option.
3. **Blackjack table rules:** ALC 8-deck stand-17 variant (chosen) vs a local
   casino variant. Recommendation: keep ALC; add a rules screen.
4. **Asteroids lives:** 3 (arcade) vs 4 (2600). Recommendation: 3.
5. **Frogger lives:** 3 (Hasbro) vs 5 (arcade instructions). Recommendation: 3.
6. **Platform:** C/raylib core first, then WASM. Recommendation: yes.
7. **Character:** launcher mascot only for Classic 10. Recommendation: yes.
8. **100 vs 50:** build 10, then 30, then decide. The architecture supports 100.

---

## 11. Immediate next actions

1. Expand the Wave 7 cast from docs/WAVE7-RESEARCH.md after the three anchors.
2. Add the remaining automated rules tests for the Classic 10.
3. Add music and persist sound settings.
4. Put the mascot in the launcher.
5. Keep the whole artifact under 1,000,000 B.

The current milestone is **100 shipped games, procedural, measured, 844.1 KiB**.
Waves 7–9 added three character anchors and 45 textured-3D games.

---

## 12. Size-coding references

- [docs/SKYDREAMS.md](docs/SKYDREAMS.md) — 1,019-byte pseudo-3D game breakdown
- [docs/TINYCODE.md](docs/TINYCODE.md) — TinyCode repo survey (all rights reserved; study only)
- [docs/SIZE-CODING.md](docs/SIZE-CODING.md) — practical byte-budget playbook

---

## 13. Complete 10 + Wave 2 + Wave 3 results (built)

The unique payload includes code, strings and the 64-byte `Game` descriptor
(`.text.* + .rodata.* + .data.rel.ro.*`).

### Classic 10

| Unique module | Payload |
|---|---:|
| Paddle Duel | **208 B** |
| Nibble | **211 B** |
| Brick Buster | **198 B** |
| Block Drop | **266 B** |
| Rock Storm | **228 B** |
| Space Raiders | **199 B** |
| Number Merge | **202 B** |
| Minefield | **231 B** |
| Blackjack | **217 B** |
| Road Hopper | **217 B** |
| Sky Drift (bonus) | **251 B** |

### Wave 2

| Unique module | Payload |
|---|---:|
| Gem Swap | **200 B** |
| Lights Out | **206 B** |
| Simon Says | **206 B** |
| Box Push | **199 B** |
| Jump Kid | **221 B** |
| Star Swarm | **202 B** |
| Garden Dig | **193 B** |
| Turbo Lane | **216 B** |
| Number Grid | **205 B** |
| Tiny Towers | **216 B** |

### Wave 3

| Unique module | Payload |
|---|---:|
| Crown Chase | **215 B** |
| Flip Field | **213 B** |
| Four Drop | **202 B** |
| Sea Search | **200 B** |
| Deep Field | **236 B** |
| Poker Dice | **204 B** |
| Word Hunt | **207 B** |
| Pixel Nonogram | **211 B** |
| Heart Trick | **194 B** |
| Pair Pyramid | **215 B** |

### Wave 4

| Unique module | Payload |
|---|---:|
| Tiny Catch | **212 B** |
| Tower Stack | **194 B** |
| Bounce Up | **189 B** |
| Boom Garden | **208 B** |
| Rhythm Tap | **196 B** |
| Dungeon Byte | **196 B** |
| Cloud Cafe | **219 B** |
| Pixel Garden | **195 B** |
| One Button Dungeon | **207 B** |
| Endless Lift | **208 B** |

### Wave 5

| Unique module | Payload |
|---|---:|
| Tic Tac Toe | **196 B** |
| Memory Match | **188 B** |
| Dots & Boxes | **193 B** |
| Snakes & Ladders | **199 B** |
| Mancala | **192 B** |
| Go Fish | **195 B** |
| Old Maid | **199 B** |
| Dominoes | **191 B** |
| Nine Men's Morris | **205 B** |
| Hell Byte | **225 B** |
| Byte City 3D | **245 B** |

### Wave 7 anchors

| Unique module | Payload | Character rule |
|---|---:|---|
| Lum | **238 B** | wax is light, health and bridge |
| Mx. Borrow | **243 B** | half-ghost possesses objects |
| Mugshot | **259 B** | move a face before the shutter |

### Wave 8 pure 3D

| Unique module | Payload | Camera / loop |
|---|---:|---|
| Null Sector | **244 B** | first-person arena shooter |
| Gravity Run | **225 B** | first-person tunnel courier |
| Iron Bloom | **221 B** | third-person boss fight |
| Deep Six | **232 B** | first-person salvage dive |
| Skyline Heist | **227 B** | third-person rooftop chase |

### Wave 9 textured 3D families

| Family | Games | Kit payload | Module range |
|---|---:|---:|---|
| Combat 3D | 5 | **12,139 B** | 224–249 B |
| Hero 3D | 5 | **12,247 B** | 224–263 B |
| Puzzle 3D | 5 | **12,423 B** | 225–246 B |
| Vehicle 3D | 5 | **18,643 B** | 221–249 B |
| Stealth 3D | 5 | **11,717 B** | 250–263 B |
| Sport 3D | 5 | **12,245 B** | 215–237 B |
| Tower 3D | 5 | **12,122 B** | 216–253 B |
| Dream 3D | 5 | **12,239 B** | 221–251 B |

| Summary | Value |
|---|---:|
| **100-module total** | **22,207 B** |
| **Average module** | **222 B** |
| Largest module (Block Drop) | **266 B** |

### Shared kits

| Kit | Payload |
|---|---:|
| Paddle Duel | **5,369 B** |
| Nibble | **2,589 B** |
| Brick Buster | **2,893 B** |
| Block Drop | **6,908 B** |
| Rock Storm | **5,341 B** |
| Space Raiders | **4,149 B** |
| Number Merge | **2,430 B** |
| Minefield | **3,144 B** |
| Blackjack | **3,471 B** |
| Road Hopper | **4,083 B** |
| Gem Swap | **2,955 B** |
| Lights Out | **1,515 B** |
| Simon Says | **2,696 B** |
| Box Push | **3,503 B** |
| Jump Kid | **6,961 B** |
| Star Swarm | **6,128 B** |
| Garden Dig | **4,518 B** |
| Turbo Lane | **4,448 B** |
| Number Grid | **3,366 B** |
| Tiny Towers | **7,810 B** |
| Crown Chase | **5,358 B** |
| Flip Field | **4,096 B** |
| Four Drop | **2,960 B** |
| Sea Search | **3,170 B** |
| Deep Field | **3,144 B** |
| Poker Dice | **2,958 B** |
| Word Hunt | **2,639 B** |
| Pixel Nonogram | **2,839 B** |
| Heart Trick | **3,179 B** |
| Pair Pyramid | **2,896 B** |
| Tiny Catch | **2,600 B** |
| Tower Stack | **2,458 B** |
| Bounce Up | **2,648 B** |
| Boom Garden | **4,817 B** |
| Rhythm Tap | **2,288 B** |
| Dungeon Byte | **3,506 B** |
| Cloud Cafe | **3,483 B** |
| Pixel Garden | **3,142 B** |
| One Button Dungeon | **3,266 B** |
| Endless Lift | **2,888 B** |
| Tic Tac Toe | **2,392 B** |
| Memory Match | **2,202 B** |
| Dots & Boxes | **3,146 B** |
| Snakes & Ladders | **3,109 B** |
| Mancala | **2,480 B** |
| Go Fish | **2,878 B** |
| Old Maid | **2,332 B** |
| Dominoes | **4,284 B** |
| Nine Men's Morris | **4,134 B** |
| Hell Byte | **15,763 B** |
| Byte City 3D | **14,685 B** |
| Sky Drift | **5,079 B** |
| Lum kit | **8,831 B** |
| Mx. Borrow kit | **7,136 B** |
| Mugshot kit | **5,846 B** |
| Null Sector kit | **8,448 B** |
| Gravity Run kit | **6,134 B** |
| Iron Bloom kit | **6,039 B** |
| Deep Six kit | **6,862 B** |
| Skyline Heist kit | **7,755 B** |
| Combat 3D kit | **12,139 B** |
| Hero 3D kit | **12,247 B** |
| Puzzle 3D kit | **12,423 B** |
| Vehicle 3D kit | **18,643 B** |
| Stealth 3D kit | **11,717 B** |
| Sport 3D kit | **12,245 B** |
| Tower 3D kit | **12,122 B** |
| Dream 3D kit | **12,239 B** |

| Summary | Value |
|---|---:|
| **68 shared kits** | **370,867 B** |
| Largest kit (Vehicle 3D) | **18,643 B** |
| **Whole stripped binary (Linux)** | **868,504 B (848.1 KiB)** |
| **Windows PE32+ (`classics/win/classics.exe`)** | **967,168 B (944.5 KiB)** |

The shipped binary uses **LTO**, removes the C frame-unwind tables with
`objcopy`, and drops the build id. That saved about 38 KB. Wave 3 added about
37 KB, local two-player added 4,128 B and Wave 4 added 36,864 B. Wave 5 added
**36,864 B** for nine multiplayer classics, Hell Byte added **16,384 B** and
Byte City 3D added **24,608 B**, and the three Wave 7 anchors added **24,576 B**,
for **688,280 B (672.1 KiB)**, the five Wave 8 3D games added **49,152 B**
for **737,432 B (720.1 KiB)**, and the 40 Wave 9 3D games added **126,976 B**
for **868,504 B (848.1 KiB)** including the 4,096-byte attract-mode recorder.

The unique game payload averages **222 B** across 100 games. Waves 7–9 are
deliberately bespoke: 3 character anchors, 5 standalone 3D games and 8 shared
3D family kits cover 48 games. The largest kit is Vehicle 3D at 18,643 B; the
Linux artifact has 131,496 B of headroom under the 1 MB ceiling. The Windows
PE32+ build uses raylib's native Win32 backend and measures 967,168 B
(32,832 B of headroom).

What is faithful:

- Paddle Duel: first to 15, serve to loser, angle, speed ramp.
- Nibble: Nokia wall/self death, growth, speed levels.
- Brick Buster: 8×14 wall, 448 per wall, two walls, 5 balls.
- Block Drop: 7-bag, SRS, hold, ghost, next 5, lock delay, line scoring.
- Rock Storm: 3 ships, wrap, splits, 20/50/100, saucers, satellite, extra ship.
- Space Raiders: 55 invaders, 10/20/30, UFO values, shields, extra base.
- Number Merge: one merge per move, spawn 2/4, 2048 win, no-move loss.
- Minefield: first click safe, counts, flood fill, chording, flags/questions.
- Blackjack: 8 decks, dealer stands 17, 3:2, double, one split, aces.
- Road Hopper: 3 frogs, 5 homes, 30 s, traffic/river, lady/fly, time bonus;
  endless levels regenerate the traffic from the level number.
- Sky Drift: original pseudo-3D sky road, curves, gaps, marble, star sky.

Wave 2, all original names and art:

- Gem Swap: 8×8 match-3, 30 moves, cascades, reshuffle.
- Lights Out: 5×5 cross flip, generated solvable boards.
- Simon Says: four pads, growing sequence, best round.
- Box Push: 8 Sokoban rooms, move/push counts, unlimited undo.
- Jump Kid: infinite procedural rooms, all stars, door, 3 lives,
  coyote/buffer, stomps.
- Star Swarm: endless procedurally scaled waves, held fire, 3 lives, spread drops.
- Garden Dig: 5 gardens, gems, falling rocks, 3 lives.
- Turbo Lane: endless road, traffic, curves, stages every 1,000 m, 3 lives.
- Number Grid: 9×9 Sudoku, 33 givens, 3 hints, timer; alternate valid
  completions accepted.
- Tiny Towers: 10 waves, Arrow/Splash/Frost, build/sell, 20 base HP.

Wave 3, board and cards:

- Crown Chase: English draughts, forced captures, multi-jumps, kings, greedy CPU.
- Flip Field: Reversi, legal dots, passes, corner-greedy CPU.
- Four Drop: Connect Four 7×6, win/block/centre CPU.
- Sea Search: 10×10 battleship, auto fleet, neighbour-hunting CPU.
- Deep Field: 16×16/40 mines using the shared mine kit.
- Poker Dice: five dice, three rolls, hold and poker-category scoring.
- Word Hunt: 10×10, six words in eight directions.
- Pixel Nonogram: 10×10 symmetric picture, row/column clues.
- Heart Trick: one-hand Hearts, follow suit, Q♠, shoot the moon; no passing.
- Pair Pyramid: pyramid solitaire, pair to 13, kings remove, one redeal.

Wave 4, cozy and experimental:

- Tiny Catch: 60-second fishing, hold to sink the hook.
- Tower Stack: overlap stacker with perfect-drop score.
- Bounce Up: auto-bounce platform climber, wrap edges.
- Boom Garden: three bomb mazes, clear bushes, dodge bugs.
- Rhythm Tap: four-lane procedural beat chart.
- Dungeon Byte: three-floor key/stairs roguelike.
- Cloud Cafe: match and serve customer orders.
- Pixel Garden: plant, water, harvest ten blooms.
- One Button Dungeon: auto-run, jump/attack on one key.
- Endless Lift: deliver passengers across six floors.

Wave 5, multiplayer classics:

- Tic Tac Toe: 3×3, win/block/centre/corner CPU, draw.
- Memory Match: 4×4, eight ranks in two suits, match keeps the turn.
- Dots & Boxes: 6×6 dots, 5×5 boxes, extra turn on a box.
- Snakes & Ladders: 10×10, six snakes and six ladders, six rolls again;
  exact roll to 100, tokens start off-board.
- Mancala: six pits, sow and capture, extra turn on the store.
- Go Fish: seven cards, books of four, lucky-fish continuation; stock
  exhaustion ends the game.
- Old Maid: one queen removed, pairs discard, blind draw.
- Dominoes: Block Dominoes, double-six, 7 tiles each, 14 set aside; highest
  double leads, and a blocked round goes to the lower pip count.
- Nine Men's Morris: placement, mills, movement; flying at three pieces and
  mill-protected removals implemented.

Bonus 3D, original and procedural:

- Hell Byte: a software-raycast FPS at 480×240, three generated floors, textured
  walls/floors/ceilings, fog, three original enemy types, shotgun hitscan,
  health/armor/ammo pickups, status bar and automap. It is a raycaster, not
  Doom's BSP engine, and uses original procedural art rather than Doom assets.
- Byte City 3D: a third-person 3D procedural city with textured roads, sidewalks, parks
  and building roofs/facades. Steal parked or moving cars, deliver them to the
  yard for cash, and escape police that spawn as heat rises. Includes traffic,
  pedestrians, collisions, skids, health and a radar. It is an original compact
  open-city loop, not a full GTA.

The exact multiplayer rule set and its sources are in
[docs/MULTIPLAYER-RULES.md](docs/MULTIPLAYER-RULES.md).

Local two-player is available in **Paddle Duel**, **Crown Chase**, **Flip
Field**, **Four Drop** and the nine Wave 5 games. Press `T` in the menu. The
first four use P1 arrows + Enter and P2 WASD + F/G; the Wave 5 board and card
games are mouse hotseat. The game footer shows `2P ON`.

What is not done yet:

- Block Drop v1 omits T-spin/perfect-clear scoring; documented.
- Classic 10 rules are mostly not automated; 61 headless tests cover Paddle
  Duel, the Wave 2–4 games, the Wave 5 multiplayer wave, the endless modes,
  Hell Byte and Byte City 3D.
- Sudoku uniqueness is not proven; any valid completion wins.
- Jump Kid rooms are procedurally generated; reachability is formula-based,
  not solver-proven.
- Sea Search auto-places fleets; Heart Trick omits passing.
- CPU opponents in the board and card games are greedy or random, not search
  players.
- Ludo was removed rather than shipped with a non-standard 36-cell track; see
  [docs/MULTIPLAYER-RULES.md](docs/MULTIPLAYER-RULES.md).
- Hell Byte is a raycaster, not a Doom-compatible engine; no original Doom
  maps, textures, sprites or music are used.
- Byte City 3D is a compact third-person 3D open-city loop, not a full GTA; it has no
  story missions, interiors, weapons, traffic pathfinding or multiplayer.
- Tower and racer balance are first-pass.
- No music; sound settings are not persisted.

Next: polish the complete 100-game build, add the remaining Classic 10 rules
tests, add music, then put the mascot in the launcher.
