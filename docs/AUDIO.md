# Audio — Procedural Sound Bank

The classic build has **no audio files**. Every sound is generated at startup
from oscillators and noise, then reused by all games.

Implementation: [`classics/src/audio.c`](../classics/src/audio.c)

## Controls

| Key | Action |
|---|---|
| `M` | Mute / unmute |
| `[` | Volume down 10% |
| `]` | Volume up 10% |

A short pixel toast confirms the change. The menu footer and the in-game control
panel show the current state.

## Sound table

| ID | Sound | Synthesis |
|---|---|---|
| `SFX_SELECT` | menu move | short soft square blip |
| `SFX_CONFIRM` | confirm | two-note triangle rise |
| `SFX_HIT` | paddle / impact | filtered noise + low tone |
| `SFX_SCORE` | point / line clear | three-note triangle arpeggio |
| `SFX_GAME_OVER` | loss | descending three-note phrase |
| `SFX_START` | game launch | four-note rising arpeggio |
| `SFX_COIN` | food / coin | two high triangle notes |
| `SFX_ERROR` | invalid action | low square buzz |
| `SFX_LEVEL` | level up | four-note rise |
| `SFX_TICK` | rotate / wall | very short high tick |
| `SFX_LOCK` | piece lock | low sine thud + noise |
| `SFX_MOVE` | soft movement | quiet short triangle |

All sounds are mono 16-bit at 44.1 kHz, converted by raylib to the device format
at load time. The bank is a few hundred KB of temporary buffers during startup;
the loaded sounds are much smaller.

## Design rules

1. **Short.** Most effects are 20–300 ms. Game-over is the longest at ~0.5 s.
2. **Soft attack.** No click at the start; every tone has an attack and release.
3. **Pastel, not harsh.** Triangle and sine dominate; square is mixed down.
4. **Cooldowns.** Repeated move/tick sounds have a small cooldown so held keys
   and fast rotations do not machine-gun.
5. **One bank for 100 games.** A new game picks from the shared IDs or adds one
   short generated sound; it does not ship a sample.
6. **Failure is silent.** If no audio device is available, the game runs normally
   and all sound calls become no-ops.

## Adding a sound

1. Add an ID to `Sfx` in `classics/src/audio.h`.
2. Add a generator block in `build_sounds()` in `classics/src/audio.c`.
3. Add a cooldown value in `a_play()`.
4. Call `c_sfx(SFX_YOUR_SOUND)` from the game.

Keep the source short and reuse `buf_tone` / `buf_noise_hit`; do not add a WAV,
OGG or MP3 file.

## Current hooks

- Menu: move, confirm, start.
- Paddle Duel: wall tick, paddle hit, point, game over.
- Nibble: food coin, level rise, death.
- Block Drop: move, rotate, hold, lock, line clear, game over.
- Sky Drift: jump tick, land thud, distance milestone, fall.
- Brick Buster: paddle hit, wall tick, brick score, lost ball, wall clear.
- Rock Storm: fire, rock hit, saucer/satellite, extra ship, death.
- Space Raiders: fire, invader hit, UFO, extra base, death.
- Number Merge: slide, merge, 2048, no-moves.
- Minefield: flag, reveal, mine, win.
- Blackjack: card, hit, win/push/loss.
- Road Hopper: hop, home, lady/fly, level, death.
- Gem Swap: select tick, invalid swap, cascade coin, out of moves.
- Lights Out: flip tick, solved level.
- Simon Says: one distinct tick per pad, progress, failure.
- Box Push: step, push, pad score, undo, room clear.
- Jump Kid: jump, star, stomp, hurt, room clear.
- Star Swarm: fire tick, enemy hit, kill score, hurt, power-up.
- Garden Dig: dig, gem, rock lock, crush, garden clear.
- Turbo Lane: overtake coin, crash, finish.
- Number Grid: move, fill tick, hint coin, solved level.
- Tiny Towers: place, sell, shot hit, kill score, base hit, wave start.
- Crown Chase: select, move, capture, promote, win/loss.
- Flip Field: place, pass, end count.
- Four Drop: drop, win, loss.
- Sea Search: miss, hit, ship down, fleet win/loss.
- Deep Field: same mine bank: flag, reveal, mine, win.
- Poker Dice: hold, reroll, score, game over.
- Word Hunt: select, invalid, word coin, clear.
- Pixel Nonogram: fill, mark, solve.
- Heart Trick: card play, trick win, hand result.
- Pair Pyramid: select, pair, stock draw, redeal, clear.
- Tiny Catch: cast tick, catch coin, pond timer end.
- Tower Stack: drop lock, perfect level, collapse.
- Bounce Up: bounce tick, fall game over.
- Boom Garden: bomb lock, blast score, hurt, level clear.
- Rhythm Tap: lane hit score, wrong tap, miss combo reset.
- Lum: jump tick, wax drip move, torch level rise, moth hit, beacon clear.
- Mx. Borrow: possession confirm, object release tick, memory level rise,
  forgotten game over.
- Mugshot: shutter tick, flash score, perfect-face level rise, booth close.
- Null Sector: fire tick, orb hit, wave rise, relay clear.
- Gravity Run: fire tick, obstacle hit, charge coin, tunnel finish.
- Iron Bloom: prune hit, bulb level rise, seed hit, garden quiet.
- Deep Six: core coin, air pocket, sentry hit, surfaced.
- Skyline Heist: jump tick, shard coin, drone hit, extracted.
- Wave 9 combat/hero/stealth: fire tick, hit, objective, wave clear, catch.
- Wave 9 puzzle/vehicle: valve tick, beam score, gate hit, cargo coin, crash.
- Wave 9 sport/tower/dream: kick, ring score, build, beam, terraform, memory.
- Dungeon Byte: step, attack, key coin, potion, stairs.
- Cloud Cafe: add item tick, serve score, wrong order, customer leave.
- Pixel Garden: plant coin, water tick, harvest score, pest hit.
- One Button Dungeon: jump tick, slash hit, coin, hurt.
- Endless Lift: move, doors, delivery coin, shift end.
- Tic Tac Toe: place move, win level, draw/loss.
- Memory Match: flip tick, pair score, miss error.
- Dots & Boxes: edge tick, box score, all-boxes level.
- Snakes & Ladders: roll lock, snake/ladder tick, win level.
- Mancala: sow tick, store score, capture coin, game over.
- Go Fish: ask tick, received card coin, go-fish tick.
- Old Maid: draw tick, pair tick, win/loss.
- Dominoes: tile lock, pass tick, blocked pip count, win/loss.
- Nine Men's Morris: place/move, mill score, capture hit.
- Hell Byte: shotgun blast, enemy hit, pickup coin, portal level, death.
- Byte City 3D: car enter, crash, pedestrian hit, delivery level, wasted.

## Future

- A tiny procedural music loop per game (bass + arpeggio), using the same
  oscillators and a scheduled pattern.
- Persist mute/volume between launches.
- A sound test page in the menu.
