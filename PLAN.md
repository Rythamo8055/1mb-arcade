# 1MB Arcade — Main Plan

**Status:** complete · 100 games shipped across Waves 1–9
**Long-term:** 100 games shipped, 844.1 KiB, quality gate enforced
**Date:** 2026-11-30
**Companion docs:** [CHARACTER.md](CHARACTER.md), [CATALOG.md](CATALOG.md)

---

> **Shipped track:** Classic Arcade. See [CLASSICS.md](CLASSICS.md),
> [RULES.md](RULES.md) and [CATALOG.md](CATALOG.md). The 48 kit-reskin games
> after Byte City 3D were removed; [WAVE7-RESEARCH.md](docs/WAVE7-RESEARCH.md)
> holds the character-first replacement slate.

## 0. Executive summary

**1MB Arcade** is a collection of **100 complete 1–5 minute games** built on one
tiny shared core, with **one customizable mascot character** who appears across
all of them.

The constraint is the product:

> **One character. Eight moves. One hundred games. One megabyte.**

The character is not a palette-swapped afterthought. It is a **paper-doll
mascot** with:

- 8 base actions (Idle, Walk, Run, Jump, Punch, Hit, Interact, Rotate)
- 8-way facing from 5 source directions + mirror
- 6 personalities that change idle behaviour, timing, expressions and quips
- 8 hairstyles, 8 outfits, 8 accessories, 8 expressions
- 12 curated palettes
- a shareable character code
- a character creator with a live preview

The games are organized as **10 genre kits × 10 games**. One core, ten kits, one
hundred small cartridges. The whole thing ships as one web build first, then
native builds if the web version proves itself.

This plan is deliberately opinionated. The biggest risk is not code size. It is
shipping 100 mediocre games. The quality bar and curation rules in §8 are as
important as the architecture.

---

## 1. Product definition

### What counts as a game?

A game must have all of these:

1. A clear goal that can be understood in under 15 seconds.
2. A complete loop: start → play → win or lose → restart.
3. Score, time, or progress feedback.
4. Keyboard, gamepad, and touch controls (or a documented subset).
5. Sound feedback and at least one piece of juice (shake, particles, hit-stop).
6. A pause state and a way back to the launcher.
7. A high-score or best-run record.
8. A size budget of **4–6 KB** for the game module.
9. No crashes, no soft-locks, no NaN state.
10. A reason to exist beyond “we needed a 100th game.”

### Session shape

- 30 seconds to 5 minutes per run.
- One-screen or one-short-level games.
- Instant restart.
- The launcher is always one button away.

### Platform

- **Web-first:** one HTML/WASM bundle, one link, works on desktop and mobile.
- Keyboard + gamepad + touch.
- 60 Hz fixed simulation.
- Native (Windows/Linux/macOS) later, using the same core.
- Target resolution: 480×270 or 320×180 low-res framebuffer, integer-scaled.

### Tone and art direction

- Playful, pastel, slightly mischievous.
- “Tiny troubles,” not gritty crime.
- The mascot is cute but capable: it can punch, run, jump, and cause problems.
- One 16-colour master palette; limited, cohesive, readable.
- The character is the through-line; environments can be abstract, procedural,
  or minimalist.

### Working title

**1MB Arcade** is the working title. Alternatives:

- Tiny Hundred
- Kilobyte Arcade
- One Character, One Hundred Games
- The 1MB Arcade

The name should be decided before the public demo.

---

## 2. Non-negotiables

1. **1,000,000 bytes is the hard ceiling** for the shipped artifact.
2. **One shared core**, not 10 separate engines.
3. **One shared character base**, not 100 character atlases.
4. **Every game is complete.** No tech demos.
5. **Quality over the number 100.** The 100 is the headline; the anchor games
   must be genuinely good.
6. **Determinism.** Fixed 60 Hz, input replay, automated tests.
7. **No external art dependency** beyond the character base. Environments,
   effects, UI, and audio are procedural or shared.
8. **The character is customizable and consistent** across all 100 games.
9. **Licence compliance.** The character base is allowed in games but cannot be
   reuploaded or repackaged. See §10.
10. **Web-first.** A single link is worth more than a native-only build.

---

## 3. Architecture

### 3.1 One core, ten kits, one hundred games

```text
core/            platform, input, render, audio, UI, save, RNG,
                 actor/animation, palette, particles, camera, catalog
kits/            10 genre kits (10–20 KB each)
games/           100 game modules (4–6 KB each)
character/       base atlas, overlays, masks, palettes, creator data
launcher/        100-game grid, search, favorites, character creator,
                 settings, high scores
```

The core is shared. A game module only contains its rules, level generation,
scoring, and presentation. It calls the core for everything else.

### 3.2 The ten genre kits

| Kit | Shared systems | Games |
|---|---|---|
| Platformer | gravity, jump, one-way platforms, hazards | 10 |
| Top-down action | 8-way movement, melee, waves, pickups | 10 |
| Beat-em-up | lock-on, punch combos, waves, health | 10 |
| Shooter | projectiles, gun overlay, waves, cover | 10 |
| Puzzle | grid, drag/place, match/clear, undo | 10 |
| Card/board | cards, turns, AI, board grid | 10 |
| Sports/party | ball physics, goals, timing, turns | 10 |
| Adventure/interaction | interactables, inventory, dialogue | 10 |
| Stealth/horror | vision cones, noise, light, chase | 10 |
| Rhythm/experimental | beat clock, timing windows, patterns | 10 |

Each kit is a library of systems, not a separate engine. The character actor,
renderer, audio, input, UI, and save systems are shared by all kits.

### 3.3 Game module API

A game is a small C module (or the equivalent in the chosen language) with:

```c
typedef struct {
    const char *title;
    const char *genre;
    const char *controls;
    int  byte_budget;
    void (*init)(void);
    void (*update)(float dt, Input in);
    void (*draw)(void);
    void (*leave)(void);
} Game;
```

Rules:

- No global engine state outside the core.
- No per-game runtime or asset pack.
- No blocking loads.
- No dynamic allocation after init (or a fixed arena).
- The game can request a character, a palette, and a small set of shared
  sprites/particles.
- The game must expose a deterministic seed and a replay-friendly input path.

### 3.4 Launcher and catalog

- Grid of 100 games, 10 per genre.
- Search by title, genre, or tag.
- Favorites and recently played.
- “Random game” button.
- Character creator and “change mascot.”
- High scores and best times.
- Settings: volume, screen scale, colour-blind palettes, controls.
- Accessibility: remappable keys, hold/toggle, reduced motion, high contrast.
- The launcher is part of the core, not a game.

### 3.5 Build and size pipeline

- One binary/bundle per platform.
- All game modules compiled in; no dynamic loading.
- Per-game size report from the linker map or module metadata.
- CI fails if the shipped artifact ≥ 1,000,000 bytes.
- Web: report both raw and Brotli transfer sizes.
- A `size` dashboard shows: core, kits, games, character, UI, audio, headroom.
- Per-PR byte delta and a short “what did we remove?” note.

### 3.6 Determinism and testing

- Fixed 60 Hz tick.
- Input-only replay.
- Headless mode: run a game for N ticks with a scripted input, capture a
  screenshot, assert no crash/NaN, and compare a state hash.
- 100-game smoke test in CI.
- Ghost runs and score sharing later.

---

## 4. The character (summary)

Full spec: [CHARACTER.md](CHARACTER.md).

### Base

- Eris Esra's Character Template 4.2, **16×32** variant.
- 8 actions, 5 source directions + mirror for 8-way facing.
- 193 frames, 5-colour flattened base.
- Original PNG sheets: ~30.7 KB. Trimmed/packed: ~17 KB PNG or ~64 KB raw
  4-bit.
- Base timing: 10 FPS, with custom Punch/Hit timings.

### Customization

| Layer | Options | Cost |
|---|---|---|
| Skin tone | 6 | palette |
| Hair style | 8 | overlay atlas |
| Hair colour | 8 | palette |
| Outfit | 8 | overlay atlas |
| Outfit colour | 8 | palette |
| Accessory | 8 | overlay atlas |
| Expression | 8 | tiny overlay |
| Personality | 6 | animation modifiers + quips |
| Palette | 12 curated | ~64 B each (16-colour RGBA) |
| Character code | shareable | 8 B |

Target 8 hairstyles/outfits/accessories; launch with 6 each if headroom is
tight. The system supports 8 from day one; the extra two are content, not code.

### Personality

Six archetypes — Sunny, Rusty, Nia, Rex, June, Pixel — change:

- idle bob and fidget
- walk/run cadence
- punch style and timing
- hit reaction
- default expression
- quip set
- default palette and accessory

Personality is primarily cosmetic. Any gameplay modifier must be tiny and
optional; it must not make one personality strictly better.

### The creator

- Live preview: idle, walk, punch, rotate.
- Randomize, reset, save code.
- The chosen character is stored once and used by every game.
- The creator is part of the launcher, not each game.

### Licence

The base is free for commercial and non-commercial games. It cannot be
resold, reuploaded, or repackaged, even modified. Keep raw and packed art out of
public repos; embed it in the game; credit ErisEsra; no merchandise.

---

## 5. The 100-game catalogue (summary)

Full catalogue: [CATALOG.md](CATALOG.md).

| Family | Games shipped | Status |
|---|---:|---|
| Classic 10 | 10 | shipped |
| Wave 2 arcade/puzzle | 10 | shipped |
| Wave 3 card/board | 10 | shipped |
| Wave 4 cozy/experimental | 10 | shipped |
| Wave 5 multiplayer | 9 | shipped |
| Bonus 3D | 2 | shipped |
| Bonus Sky Drift | 1 | shipped |
| Wave 7 character games | 3 | Lum, Mx. Borrow, Mugshot shipped |
| Wave 8 pure 3D | 5 | Null Sector, Gravity Run, Iron Bloom, Deep Six, Skyline Heist |
| Wave 9 textured 3D | 40 | Combat, Hero, Puzzle, Vehicle, Stealth, Sport, Tower, Dream families |

The collection is complete at 100. The last 48 are character anchors, standalone
3D games and eight textured-3D family kits. See
[docs/WAVE7-RESEARCH.md](docs/WAVE7-RESEARCH.md) and
[docs/WAVE9-3D.md](docs/WAVE9-3D.md).
---

## 6. Size budget

### 6.1 Layer budget

| Layer | Target |
|---|---:|
| Core | 120–160 KB |
| 10 genre kits | 120–180 KB |
| 100 games (average 5 KB) | 450–550 KB |
| Character (packed, compressed) | 40–80 KB |
| Launcher/UI | 20–30 KB |
| Font, audio synth, shared FX | 20–30 KB |
| Headroom | 50–100 KB |
| **Target total** | **~850–970 KB** |

The upper end of every range is not a target. The hard cap is 1,000,000 bytes;
aim for the lower half and keep 50 KB of headroom for the platform layer and
surprises.

### 6.2 Scenarios

| Scenario | Games | Core+kits | Character | UI/audio | Total |
|---|---:|---:|---:|---:|---:|
| 100 full games at 6 KB average | 600 KB | 300 KB | 80 KB | 50 KB | **1,030 KB — over** |
| 100 full games at 5 KB average | 500 KB | 300 KB | 80 KB | 50 KB | **930 KB** |
| 100 microgames at 2 KB | 200 KB | 300 KB | 80 KB | 50 KB | **630 KB** |
| 50 full games at 6 KB | 300 KB | 300 KB | 80 KB | 50 KB | **730 KB** |

A 6 KB **average** is over budget unless the core/kits are leaner or the
character is compressed hard. Treat 6 KB as a **per-game cap**, not the average.
The target average is **5 KB**. The microgame version is the comfortable
fallback if quality or size becomes a problem.

### 6.3 Character budget

| Item | Raw 4-bit | Packed PNG |
|---|---:|---:|
| Base 16×32 atlas (193 frames) | 64 KB | 17 KB |
| Hair overlays (8 styles) | 10–20 KB | 5–10 KB |
| Outfit overlays (8) | 20–40 KB | 10–20 KB |
| Accessories (8) | 5 KB | 2–3 KB |
| Expressions (8) | 2.5 KB | 1–2 KB |
| Region masks (optional) | 20–40 KB | 10–20 KB |
| Palettes + code | < 2 KB | < 2 KB |
| Character code/UI | 10–15 KB | 10–15 KB |
| **Total** | **~110–190 KB** | **~55–90 KB** |

At 1 MB, the character is **6–9%** of the budget when compressed. That is
acceptable for the signature feature. If it grows past 15%, cut options.

### 6.4 Measurement rules

- Native: stripped binary size.
- Web: raw WASM+JS+HTML; also Brotli transfer.
- Report both in CI.
- Never hide bytes by moving them to a separate download; the game must be one
  artifact.
- Every new feature proposes a byte cost and what it removes.

---

## 7. Art direction

- **Master palette:** 16 colours, pastel, warm; one palette for UI and
  environments, character palettes are subsets.
- **Character:** 16×32, 1px outline, 5–7 colours, readable at 2× and 3×.
- **Resolution:** 480×270 base, integer scaling; optional 320×180 mode.
- **Environments:** procedural tiles, simple shapes, strong silhouettes.
- **UI:** 8×8 bitmap font, chunky panels, minimal text.
- **Audio:** synthesized beeps, noise, tiny loops; no voice acting; text bubbles
  for quips.
- **Juice:** hit-stop, screen shake, particles, squash/stretch, dust, sparks.
- **Consistency:** every game uses the same character, font, palette, and
  transition style.
- **Avoid:** PNG backgrounds, large music files, per-game fonts, realistic
  textures, 3D, licensed characters.

Quality references (for taste, not copying): PICO-8 carts, Game Boy Color
palettes, modern pixel-art indies, arcade attract modes.

---

## 8. Quality bar

### 8.1 Per-game checklist

- [ ] Goal understood in < 15 seconds
- [ ] Controls shown once, then out of the way
- [ ] Keyboard, gamepad, touch (or documented subset)
- [ ] Win and lose states
- [ ] Instant restart
- [ ] Score / best run
- [ ] Sound effects and one music/ambience loop
- [ ] One juice element (shake, hit-stop, particles)
- [ ] Pause and return to launcher
- [ ] 60 FPS on a mid-range laptop and a phone
- [ ] No crash, soft-lock, or NaN in 10 minutes
- [ ] Size within budget
- [ ] Passes the automated smoke test
- [ ] A reason to play again

### 8.2 Curation

- **10 anchor games** must be excellent; these are the trailer.
- **30 solid games** round out the genres.
- **60 good games** complete the set.
- Weak games are cut and replaced. The number 100 is fixed; the list is not.
- No game ships just to fill a slot.

### 8.3 Testing

- Headless deterministic run per game.
- Screenshot per game for visual regression.
- 100-game smoke test in CI.
- Size check per game and per layer.
- Manual playtest with at least 3 people per anchor game.
- A “first 60 seconds” test: can a new player understand and enjoy it?

### 8.4 Definition of done for v1

- 100 games pass the checklist.
- Character creator works and persists.
- Launcher is fast and readable.
- Web build is under 1 MB raw and transfer.
- No game is a placeholder.
- A 60–90 second trailer can be cut from real gameplay.

---

## 9. Roadmap

### Phase 0 — Character and core skeleton (1–2 weeks)

- Build the sprite importer/packer (trim, 4-bit, metadata, palette).
- Build the actor/viewer: 8 actions, 8 directions, palette swaps.
- Prototype the character creator with 3 personalities, 3 hairstyles,
  3 outfits, 3 accessories.
- Define the core API and the game module API.
- Build 3 genre kits (platformer, top-down, puzzle).

**Exit:** one character walks, runs, jumps, punches, interacts, rotates, and
swaps outfits in a test scene; exact byte cost measured.

### Phase 1 — Vertical slice (2–3 weeks)

- Core + 3 kits + 10 games (one per genre where possible).
- Launcher with a 10-game grid.
- Character creator v1.
- Web build and size dashboard.
- Playtest the 10 games.

**Exit:** 10 complete games, 10 different genres, one character, under 250 KB;
at least 3 games are genuinely fun.

### Phase 2 — 10 kits, 30 games (4–6 weeks)

- All 10 genre kits.
- 30 games (3 per genre).
- Save/high scores, gamepad, touch.
- Character customization expanded to 6 personalities, 6 hairstyles,
  6 outfits, 6 accessories, 8 expressions.
- Automated smoke tests.

**Exit:** 30 complete games under 500 KB; creator feels good; no game is a
placeholder.

### Phase 3 — 100 games (8–12 weeks)

- Fill to 100 games.
- Curate, cut, replace.
- Polish anchor games.
- Accessibility, localization-ready text, colour-blind palettes.
- Optimize bytes; measure every layer.
- External playtests.

**Exit:** 100 games under 1 MB, 10 anchor games excellent, no crashes.

### Phase 4 — Release (2–3 weeks)

- Web release and trailer.
- Native builds if time allows.
- Postmortem and size breakdown.
- Open-source code (art handled separately; see §10).

**Total:** roughly 4–6 months part-time, or 2–3 months full-time with heavy
AI assistance and discipline. The content marathon is the schedule risk.

---

## 10. Licence and provenance

The character base is **Eris Esra's Character Template 4.2**.

Allowed:

- Use in commercial and non-commercial games.
- Modify it for use in your game.
- Credit is appreciated.

Not allowed:

- Resell, reupload, or repackage the templates, even modified, as asset packs,
  add-ons, or commissions.
- Claim the original template as your own.
- Sell merchandise of the character.

Practical rules:

- Keep `assets/eris/` and packed character atlases **out of public repos**.
- The released game may embed the atlas; that is use in a game.
- If the code is public, the build script should expect the user to download the
  template locally.
- Credit ErisEsra with a link in the game and README.
- No merchandise.
- If the art must be in a public repo, ask ErisEsra for permission first.

The game code, overlays, masks, and original art created for this project are
separate from the base template. The base remains Eris's work.

---

## 11. Risks

| Risk | Impact | Mitigation |
|---|---|---|
| 100 games becomes a content marathon | High | Vertical slice first; 10 anchors; cut/replace weak games |
| Quality dilution | High | Quality gate; only 10 need to be excellent; no filler |
| Size creep | High | Per-layer budget; CI gate; 4-bit atlases; synth audio; one font |
| Character system grows too large | Medium | Cap options; overlays not full atlases; measure every layer |
| Licence problem | High | Keep art out of public repo; credit; ask permission if needed |
| Web audio/touch issues | Medium | Test early on Chrome/Android/iOS; fallbacks |
| Art consistency | Medium | One master palette, one character, one font, one UI kit |
| Burnout | High | Phased milestones; 10-game slice; stop at 50 if needed |
| “100 mediocre games” | High | Curation; anchor games; playtests; cut ruthlessly |
| Character customization looks like tints | Medium | Hand-authored hair/outfits/accessories; expressions; personality |
| AI-generated code quality | Medium | Tests, review, small modules, deterministic harness |

---

## 12. Open decisions

1. **Full games or microgames?** The plan assumes 1–5 minute full games.
   Microgames are the fallback if time or size becomes a problem.
2. **16×16 or 16×32?** Recommendation: 16×32.
3. **Personalities cosmetic or gameplay?** Recommendation: cosmetic + tiny
   timing differences, never strict upgrades.
4. **Web-first or native-first?** Recommendation: web-first.
5. **Public code, private art?** Recommendation: yes, until permission.
6. **How many customization options at launch?** Recommendation: 6
   personalities, 6 hairstyles, 6 outfits, 6 accessories, 8 expressions,
   12 palettes. Expand after the slice.
7. **Name/brand?** Decide before the public demo.
8. **Eris base or a custom character?** Recommendation: Eris base for v1; a
   custom character only if the licence blocks the release plan.
9. **100 or 50?** Recommendation: build 10, then 30, then decide. The
   architecture supports 100; the schedule may not.

---

## 13. Immediate next actions

1. Approve this plan and the character direction.
2. ~~Build the sprite importer/packer and actor viewer.~~ **Done.**
3. ~~Build the character creator prototype with 3 personalities, 3 hairstyles,
   3 outfits, 3 accessories.~~ **Done** (plus 4 faces).
4. Build 3 genre kits and 3 games.
5. Measure the real bytes and playtest.
6. Decide: full games vs microgames; 100 vs 50; web-first vs native.

Prototype 01 is at [prototype/](prototype/). The next milestone is **three genre
kits + three games** using the same character.
