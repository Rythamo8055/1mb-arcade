# 1MB Arcade

**100 shipped games. One customizable character. One megabyte.**

A collection of complete 1–5 minute arcade games built on a shared tiny core, with
one mascot character that the player can customize and carry across every game.

> Status: **100 games shipped** — Classic 10 + Waves 2–9, including 45 pure-3D games and the character anchors. **848.1 KiB Linux binary**, **967,168 B Windows .exe**, **222 B average unique module**, 68 kits, local 2P in thirteen games, procedural audio.
> Character base: Eris Esra's Character Template 4.2 (see licence notes).

## Play now

| Build | File |
|---|---|
| Linux x86-64 | [`classics/classics`](classics/classics) — 868,504 B |
| Windows x86-64 | [`classics/win/classics.exe`](classics/win/classics.exe) — 967,168 B |

The 6:40, 720p60 capture of all 100 games is attached to the GitHub release.

## Documents

| File | What it covers |
|---|---|
| [CLASSICS.md](CLASSICS.md) | **Shipped build:** Classic 10 + Waves 2–5 + Wave 7 anchors, procedural assets, sizes and rules |
| [classics/README.md](classics/README.md) | **Playable collection:** 100 games, build, controls, sizes, screenshots |
| [RULES.md](RULES.md) | Locked official rules, scoring and sources for the Classic 10 |
| [PLAN.md](PLAN.md) | Long-term 100-game plan: architecture, budget, quality bar, roadmap |
| [CHARACTER.md](CHARACTER.md) | The customizable mascot: actions, personalities, outfits, technical spec |
| [CATALOG.md](CATALOG.md) | The complete 100-game catalogue |
| [docs/WAVE7-RESEARCH.md](docs/WAVE7-RESEARCH.md) | Character-first research and the 12-game Wave 7 slate |
| [docs/WAVE9-3D.md](docs/WAVE9-3D.md) | The 40-game textured-3D Wave 9 slate |
| [prototype/README.md](prototype/README.md) | Runnable paper-doll character lab (3 personalities, 3 hair, 3 outfits, 4 faces) |
| [NOTICE.md](NOTICE.md) | Character licence and provenance |
| [docs/SKYDREAMS.md](docs/SKYDREAMS.md) | Technique breakdown of the 1,019-byte pseudo-3D game |
| [docs/TINYCODE.md](docs/TINYCODE.md) | Survey/reading guide for KilledByAPixel/TinyCode |
| [docs/SIZE-CODING.md](docs/SIZE-CODING.md) | Size-coding playbook for the C/raylib modules |
| [docs/KITS.md](docs/KITS.md) | Shared genre kits and the 1.5 KB per-game budget |
| [docs/ART.md](docs/ART.md) | Pastel pixel-art direction, palette and per-game worlds |
| [docs/AUDIO.md](docs/AUDIO.md) | Procedural sound bank, SFX table and audio controls |
| [docs/MULTIPLAYER-RULES.md](docs/MULTIPLAYER-RULES.md) | Wave 5 rule sources, variants and removed Ludo note |
| [reference/README.md](reference/README.md) | Local TinyCode study clone (all rights reserved; gitignored) |

## The one-line pitch

> One character. Eight moves. One hundred games. One megabyte.

## Non-negotiables

1. **Every game is complete.** A loop, controls, win/lose, score, restart, sound,
   and juice. No tech demos.
2. **One shared core.** No separate runtimes; one core plus reusable genre kits.
3. **One shared character.** Customizable, but one base body with overlays and
   palettes, not 100 character atlases.
4. **1,000,000 bytes is the ceiling.** Measured on the shipped artifact; CI
   fails over budget.
5. **Web-first.** A single link that runs everywhere, then native builds.
6. **Quality over the number 100.** The 100 is the headline; at least 10 games
   must be genuinely excellent. Weak games get cut and replaced. The 48
   kit-reskin games after Byte City 3D were removed; the first three character
   anchors now pass this gate.

## Current status

**Classic Arcade is built and runnable.** It contains:

- the **Classic 10** (Paddle Duel, Nibble, Brick Buster, Block Drop, Rock
  Storm, Space Raiders, Number Merge, Minefield, Blackjack, Road Hopper);
- **Wave 2** (Gem Swap, Lights Out, Simon Says, Box Push, Jump Kid, Star
  Swarm, Garden Dig, Turbo Lane, Number Grid, Tiny Towers);
- **Wave 3** (Crown Chase, Flip Field, Four Drop, Sea Search, Deep Field,
  Poker Dice, Word Hunt, Pixel Nonogram, Heart Trick, Pair Pyramid);
- **Wave 4** (Tiny Catch, Tower Stack, Bounce Up, Boom Garden, Rhythm Tap,
  Dungeon Byte, Cloud Cafe, Pixel Garden, One Button Dungeon, Endless Lift);
- **Wave 5** (Tic Tac Toe, Memory Match, Dots & Boxes, Snakes & Ladders,
  Mancala, Go Fish, Old Maid, Dominoes, Nine Men's Morris);
- the bonus **Hell Byte** procedural raycast FPS;
- the bonus **Byte City 3D** third-person 3D open-city driving game;
- the bonus **Sky Drift** pseudo-3D runner;
- **Wave 7 anchors** — **Lum** (wax is light, health and bridge),
  **Mx. Borrow** (a half-ghost possesses the house) and **Mugshot** (move a
  customer’s face before the shutter);
- **Wave 8 pure 3D** — **Null Sector** (first-person arena shooter),
  **Gravity Run** (first-person tunnel courier), **Iron Bloom** (third-person
  boss fight), **Deep Six** (first-person salvage dive) and **Skyline Heist**
  (third-person rooftop chase);
- **Wave 9** — 40 more textured 3D games in eight families: combat, hero,
  puzzle, vehicle, stealth, sport, tower and dream;
- **local 2P** in Paddle Duel, Crown Chase, Flip Field, Four Drop and the nine
  Wave 5 games (`T` in the menu; P1 arrows + Enter, P2 WASD + F/G where keyboard
  control applies, and mouse hotseat for the Wave 5 board and card games).

That is **100 games** in one **868,504 B** stripped Linux binary (848.1 KiB),
with a **222 B average unique module** and 68 genre kits. A **967,168 B**
64-bit Windows build is at `classics/win/classics.exe`. Run
`./classics/classics`, or see [classics/README.md](classics/README.md) for
controls, sizes, the 60 fps all-games video and screenshots.

The character lab remains a separate prototype: 3 personalities, 3 hairstyles,
3 outfits, 4 faces, 8 actions, 8 directions, a creator UI, and 2×/3× lineups.
See [prototype/README.md](prototype/README.md).

**Next milestone:** polish the 100-game build, add music and persist sound
settings, then put the mascot in the launcher. No kit reskins.
