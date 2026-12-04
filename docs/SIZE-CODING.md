# Size-Coding Playbook for 1MB Arcade

Lessons from Skydreams and TinyCode, translated into rules for our C/raylib
classic modules. The goal is not to win a 1 KB contest. The goal is to make each
classic feel complete while the whole 100-game collection stays under 1 MB.

References:

- [SKYDREAMS.md](SKYDREAMS.md) — the 1,019-byte pseudo-3D game
- [TINYCODE.md](TINYCODE.md) — the TinyCode repo survey
- TinyCode is **all rights reserved**; study only, no code copying.

---

## 1. What we measure

| Metric | Meaning |
|---|---|
| Unique module size | `.text` + `.rodata` of one game object, compiled `-Os` |
| Kit size | shared genre mechanics, linked into the core |
| Core size | stripped binary with the shared core + kits + all modules |
| Compressed size | LZMA/RegPack equivalent for any packed data |
| Runtime budget | 60 FPS, low-end laptop |

A game module is the **unique payload** (metadata, tuning, optional hooks). Its
genre kit is shared by every game of that genre and is counted in the core. See
[KITS.md](KITS.md).

Our current measurements:

| Item | Bytes |
|---|---:|
| 100 unique modules total | **22,207** |
| Average unique module | **222** |
| Largest unique module (Block Drop) | **266** |
| 68 kits total | **370,867** |
| Largest shared kit (Vehicle 3D) | **18,643 B** |
| Trimmed binary + audio + 100 games | **844.1 KiB** |
| Exact binary size | **864,408** |

A 1.5 KB module is not a fantasy once the style and tools are shared. The
measured unique payload is 212 B on average; the kit is the reusable part. The
shipped binary also uses LTO and drops `.eh_frame`; that saved about 38 KB.
Local 2P added 4,128 B, Wave 4 added 36,864 B, Wave 5 added 36,864 B, Hell Byte
added 16,384 B, Byte City 3D added 24,608 B, the three Wave 7 anchors added
24,576 B, the five Wave 8 3D games added 49,152 B, and the 40 Wave 9 3D games
added 126,976 B, leaving the artifact at 864,408 B (844.1 KiB). The 48 reskin
games were removed.

---

## 2. The seven size principles

### 2.1 Small state is the real win

Skydreams’ world is a 7-wide boolean grid and three player numbers. Our Snake is
an array of positions; Pong is two paddles, a ball and two scores; Block Drop is
a 10×20 board and a handful of counters.

If the state is small, the rules are small, and the render is small.

### 2.2 Procedural presentation

No sprite sheets for the Classic 10. Shapes, text, patterns, gradients, stars,
shadows, particles and synth audio are code. This is not just a licence
advantage; it is a byte advantage for classic games.

### 2.3 One primitive, many uses

A rectangle can be a paddle, a brick, a snake segment, a card, a board cell, a
menu panel and a particle. A circle can be a ball, a pellet, a shadow, a glow or
a bullet. Build the visual language from a few primitives.

### 2.4 Generated content with a tiny grammar

A few counters + probabilities can generate endless tracks, mazes, brick
layouts, waves, card deals and puzzles. Use seeds for determinism and replay.

### 2.5 Share the core

One binary; one core; one font; one synth; one palette system. No per-game
runtime, font, audio bank or asset pack. The module only contains rules,
presentation and scoring.

### 2.6 Compressibility beats cleverness

In JS, deliberately duplicating code can make RegPack smaller. In C, the
compiler and linker already do dead-code elimination and LTO; the analogue is:

- shared helpers instead of per-game copies,
- data tables instead of repeated code,
- no large per-game strings,
- LZMA/RLE for any packed data,
- `--gc-sections`, `-ffunction-sections`, `-fdata-sections`.

Do not copy JS golf patterns into C. Keep the C readable and let the toolchain
shrink it.

### 2.7 Fill the space

Skydreams’ author says the goal is not to make things as tiny as possible; it is
to fill the space. When a module saves bytes, spend them on **feel**: a trail, a
shadow, a palette shift, a hit spark, a screen shake, a better game-over screen.

A module that is 1 KB under budget but feels flat is a worse use of bytes than a
module at budget that feels alive.

---

## 3. What transfers from TinyCode

| Technique | Transfer? | How |
|---|---|---|
| Perspective divide / fake 3D | Yes, optional | Future faux-3D racer/bonus game |
| Painter’s algorithm | Yes | 2.5D backgrounds, layered scenery |
| Raycasting | Optional | Future 3D maze; not Pong/Snake |
| Grid/bitmask worlds | **Yes** | Snake, Minesweeper, 2048, maze games |
| Procedural track/level grammar | **Yes** | Generated levels, shareable seeds |
| Palette/hue cycling | **Yes** | Menu backgrounds, game themes |
| Checkerboards | **Yes** | Board games, floors, cards |
| Stacked circles for a shaded ball | **Yes** | Sports/paddle balls |
| Shadow ellipse for height | **Yes** | Platformers, sports, jump arcs |
| One loop for sky + stars | **Yes** | Menu/game backgrounds |
| Synth audio | **Yes** | All games; no audio files |
| Card data + text rendering | **Yes** | Blackjack, Solitaire |
| Tiny physics | **Yes** | Paddle, pinball, sports |
| Canvas path golf | No | Not portable to C/raylib |
| JS minifiers/RegPack | No | C toolchain + LZMA instead |
| `eval`/`with`/one-letter globals | No | Maintainable C |
| Unguarded array edges | No | Correctness first |
| Browser shim not counted | No | We count the whole artifact |

---

## 4. C/raylib size checklist

### Build

- `-Os` (or `-Oz` if supported), LTO.
- `-ffunction-sections -fdata-sections`, `--gc-sections`.
- No unwind tables, no asynchronous unwind tables, no stack protector.
- `strip -s`.
- Trim raylib: disable unused formats/subsystems; use a GL loader trim.
- One binary; no dynamic loading; no per-game assets.
- Keep the shipped binary under 1,000,000 B; the current 100-game build is 864,408 B with procedural audio and the pastel pixel UI.

### Code

- Shared font (8×8), shared synth, shared shapes.
- Small state structs; no large per-game allocations.
- Data-driven tables for piece shapes, cards, levels, palettes.
- Avoid `printf`/`malloc` in hot paths and in the final modules where possible.
- Use `uint8_t`/bitmasks for grids and flags.
- Fixed-size buffers; no hidden heap.
- Keep strings short; the code is ASCII.

### Measure

- Compile each module with `-c` and report `.text` + `.rodata`.
- Report the full stripped binary.
- CI gate: full artifact < 1,000,000 bytes; per-module warning above 6 KB.
- Track the 1.5 KB unique-module average; allow 8–12 KB for a shared complex kit.

---

## 5. A module budget card

| Part | Typical |
|---|---:|
| Metadata + config | 100–500 B |
| Optional hooks | 0–1 KB |
| Strings/help | 0–200 B |
| Registry entry | 100–200 B |
| **Module target** | **≤1.5 KB** |
| **Shared kit** | **2–12 KB** |

Block Drop’s 6.9 KB kit is the current high-water mark: 10×20 board, 7-bag, SRS,
hold, ghost, lock delay, line clearing and scoring. That is reasonable for the
most complex module.

---

## 6. Per-game checklist

For every classic:

- [ ] Official rules locked in [../RULES.md](../RULES.md)
- [ ] Small state; no hidden allocations
- [ ] Deterministic 60 Hz update
- [ ] Keyboard + gamepad
- [ ] Pause/restart/back to menu
- [ ] Score/win/lose state
- [ ] Shape-only render; no sprite sheets
- [ ] One piece of juice (shake/trail/particle/glow)
- [ ] Synth feedback for actions
- [ ] Rules tests
- [ ] Module size measured
- [ ] Playable for 10 minutes without a crash/soft-lock
- [ ] A reason to play again

---

## 7. The “fill the space” rule in practice

When a module comes in under budget:

1. Add a **readability** improvement first: clearer score, lives, level, next
   piece, controls.
2. Add **feel**: hit-stop, screen shake, trail, shadow, particle burst, palette
   shift, transition.
3. Add **content** only if it does not complicate the rules: one more level
   pattern, one more card deal, one more enemy wave.
4. Never add a new asset format or per-game font.

This is how a 1.5 KB module stops feeling like a tech demo.

---

## 8. What not to do

- Do not turn the C source into a golfed puzzle. The compiler does not reward
  one-letter variables, and maintainability is how 100 games get finished.
- Do not copy TinyCode. It is all rights reserved; study the ideas, write your
  own implementation.
- Do not assume the browser shim is free; our 1 MB budget counts the artifact.
- Do not spend the last 500 bytes on another feature if the game still feels
  flat. Spend them on polish.

The classics are remembered for how they feel, not for how few bytes they use.
The constraint is there to force focus, not to make the games worse.
