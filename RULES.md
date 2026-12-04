# Classic 10 — Official Rules Lock

This is the source of truth for the first ten games. Each game uses the
**mechanics and scoring of its official/manual ruleset**, not invented
power-ups or extra modes. Where a classic has several official variants, the
chosen variant is named. Where a single-player collection requires an
adaptation (CPU opponent, shorter match), it is marked **Adaptation**.

The games use **original titles, art, audio and code**. The mechanics are not
copyrightable; the original names, logos, characters and music are. Do not copy
protected expression. See the source links for the rules, not for assets.

All games run at a fixed 60 Hz simulation, 480×270 virtual resolution. Controls:
keyboard and gamepad; pause and restart always available.

---

## 1. Paddle Duel — Pong rules

**Official source:** Atari *Ultra Pong* owner's manual (1977), first-to-15
rules; Atari 2600 *Pong Sports* manual for the 21-point variant and speed ramp.

**Rules implemented (default: Ultra Pong, first to 15):**

- Two vertical paddles; the ball bounces between them.
- A player scores when the opponent misses the ball or hits it out of bounds.
- **First to 15 points wins.**
- After a point, the ball is served automatically to the player who **lost**
  the point.
- The ball speeds up after the 4th and 8th volley; deflection angle depends on
  where the paddle strikes the ball.
- Paddles move only vertically.
- Optional long match: first to 21 (Atari 2600 *Pong Sports*).

**Adaptation:** the official game is two-player; the collection uses a CPU
opponent for single-player. A local two-player mode can use the same rules.
No barriers, hockey variants or multi-paddle modes in v1.

Sources:
- https://archive.org/stream/UltraPongOwnersManualAtari/Ultra_Pong_Owners_Manual_Atari_djvu.txt
- https://www.digitpress.com/library/manuals/atari2600/pong_sports.pdf

---

## 2. Nibble — Snake rules

**Official source:** Nokia 3285 *Snake* manual.

**Rules implemented:**

- The snake moves continuously on a grid; the player steers toward food.
- Eating food makes the snake longer and increases the score.
- Hitting the wall or the snake's own tail ends the game.
- Higher levels make the snake move faster.
- The longer the snake, the higher the score.
- No wrap-around, obstacles, power-ups or portals; those are not in Nokia Snake.

**Adaptation:** none; Nokia Snake is already single-player.

Sources:
- https://nokia-3285.helpdoc.net/en/20-games/snake/

---

## 3. Brick Buster — Breakout rules

**Official source:** Atari *Breakout* TM-058 arcade operation/maintenance manual;
Atari 2600 *Breakout* manual for the five-ball home version.

**Rules implemented (arcade wall):**

- Paddle at the bottom; ball; brick wall above.
- The wall is **8 rows × 14 columns**.
- Row values from the paddle upward: **1, 1, 3, 3, 5, 5, 7, 7** points.
- One wall is worth **448 points**; two walls are played per game.
- **5 balls** per game; missing the ball loses a ball.
- The paddle's contact point changes the ball's angle.
- The ball speeds up as the rally continues.
- Destroying two walls completes the game; highest score wins.

**Adaptation:** none; the arcade game is single-player. The two-wall maximum
score is 896 in the arcade manual (the 2600 home version has its own 864
maximum; we use the arcade wall).

Sources:
- https://files.stardustarcade.com/PDF_Arcade_Manuals_and_Schematics/Breakout.pdf
- https://manualslb.info/document/breakout-operation-maintenance-and-service-manual-atari/p/11
- https://www.atariage.com/2600/manuals_old/breakout.html

---

## 4. Block Drop — Tetris Guideline rules

**Official source:** The Tetris Guideline (TetrisWiki summary and the 2009
Tetris Design Guideline); TetrisWiki scoring. The game is **not branded
Tetris**, uses original art/colors/music, and does not use the Tetris logo or
Korobeiniki.

**Rules implemented:**

- **10×20 visible matrix**, plus a hidden buffer above.
- Seven tetrominoes; pieces spawn flat side down.
- **7-bag randomizer**: one of each piece per bag, shuffled.
- **SRS rotation and wall kicks**; rotations are reversible.
- **Hold**: one piece, once per lock.
- **Ghost piece** and **Next Queue** (5 pieces).
- **0.5 s lock delay** with move reset (up to 15 moves/rotations).
- Soft drop and hard drop.
- Line clears: single, double, triple, tetris.
- Level increases with lines cleared; gravity speeds up.
- Top-out when a piece spawns overlapping or locks above the visible field.

**Scoring (Guideline base):**

| Action | Points |
|---|---:|
| Single | 100 × level |
| Double | 300 × level |
| Triple | 500 × level |
| Tetris | 800 × level |
| Soft drop | 1 per cell |
| Hard drop | 2 per cell |
| Back-to-Back difficult clear | ×1.5 |
| Combo | 50 × combo × level |

**v1 scope:** the core Guideline mechanics above are required. T-spin
recognition, perfect-clear bonuses and garbage are **not** in v1; they are
advanced scoring/multiplayer features, not changes to the core rules. The
rules screen states this. If we add them later, they follow the same Guideline.

**Adaptation:** none; the Guideline is a single-player-compatible ruleset.

Sources:
- https://tetris.wiki/Tetris_Guideline
- https://dn720004.ca.archive.org/0/items/2009-tetris-variant-concepts_202201/2009%20Tetris%20Design%20Guideline.pdf
- https://tetris.wiki/Scoring

---

## 5. Rock Storm — Asteroids rules

**Official source:** Atari *Asteroids* TM-143 arcade manual; Atari 2600
*Asteroids* manual; Ed Logg's original design notes (scoring/saucer values).

**Rules implemented (arcade):**

- Rotate left/right, thrust, fire; the ship wraps around the screen.
- **3 ships**; one extra ship at **10,000 points**.
- Large asteroid = **20**, medium = **50**, small = **100**.
- A large asteroid splits into two medium; a medium splits into two small.
- Satellites = **200**; large saucer = **200**; small saucer = **1000**
  (arcade design notes; the 2600 version uses 1000 for UFOs).
- Hyperspace: random teleport with a risk of destruction.
- Game over when all ships are lost.

**Adaptation:** none; the arcade game is single-player. The 2600 version's
four-ship variant and difficulty switches are not the default.

Sources:
- https://arcarc.xmission.com/PDF_Arcade_Atari_Kee/Asteroids/Asteroids_TM-143_6th_Printing.pdf
- https://www.ataricompendium.com/archives/manuals/vcs/asteroids-sears.pdf
- https://www.gamedeveloper.com/design/check-out-the-handwritten-game-design-doc-for-i-asteroids-i-

---

## 6. Space Raiders — Space Invaders rules

**Official source:** Taito America *Space Invaders* TRIMLINE manual; Atari 2600
*Space Invaders* manual.

**Rules implemented (arcade):**

- **55 invaders**: 5 rows × 11.
- Player cannon moves left/right; one player shot on screen at a time.
- Invaders move left/right and step down; they speed up as their number
  decreases.
- Shields/fortresses absorb shots.
- **3 lives**; extra laser base at **1,500 points**.
- Invader values: **10** points for the first two rows, **20** for the middle
  row, **30** for the top two rows.
- UFO bonus: **50, 100, 150 or 300** points.
- Game over when all lives are lost or the invaders reach the bottom.

**Adaptation:** none; the arcade game is single-player. The exact UFO
shot-count pattern is not printed in the manual; the implementation chooses one
of the manual's listed values per UFO.

Sources:
- https://adb.arcadeitalia.net/download_file.php?codice=invaders&entity=manual&filler=invaders.pdf&oper=view&tipo=mame_current
- https://www.mamechannel.it/files_free/arcade_manuals_unpacked/invaders.pdf
- https://www.ataricompendium.com/archives/manuals/vcs/space_invaders.pdf

---

## 7. Number Merge — 2048 rules

**Official source:** Gabriele Cirulli's original 2048 (play2048.co and the
original GitHub repository).

**Rules implemented:**

- **4×4 board**.
- Start with two tiles; each is a 2 or a 4.
- A move slides every tile in one direction.
- Two equal tiles that collide merge into one tile with their sum; each tile
  merges at most once per move.
- After a valid move, a new 2 or 4 appears.
- Score increases by the value of every merged tile.
- Win at **2048**; the player may continue after winning.
- Game over when no move is possible.
- No undo, power-ups or special tiles in the official mode.

**Adaptation:** none; the original is single-player.

Sources:
- https://play2048.co/about
- https://github.com/gabrielecirulli/2048

---

## 8. Minefield — Minesweeper rules

**Official source:** Microsoft Minesweeper classic rules; Minesweeper rules
reference.

**Rules implemented:**

- Hidden mines in a grid; safe squares show the number of adjacent mines.
- Left click reveals; right click flags; flag again cycles to a question mark.
- **First click is always safe.**
- Opening a zero square automatically opens adjacent squares.
- Chording on a satisfied number opens the remaining adjacent squares.
- Difficulty: Beginner **9×9 / 10 mines**, Intermediate **16×16 / 40**,
  Expert **30×16 / 99**.
- Timer and mine counter; win when every safe square is open.
- Hitting a mine loses the game.

**Adaptation:** none; Minesweeper is single-player. Beginner is the default.

Sources:
- https://minesweepergame.com/strategy/how-to-play-minesweeper.php
- https://www.microsoftcasualgames.com/minesweeper

---

## 9. Blackjack — standard casino rules

**Official source:** ALC Live Blackjack published rules; Washington State
Gambling Commission Blackjack Game Rules as a cross-check. Blackjack has many
legal house variants, so this game **locks one published variant**:

**Rules implemented (ALC Live Blackjack variant):**

- **8 decks**; no jokers.
- Card values: 2–10 face value; J/Q/K = 10; Ace = 1 or 11.
- Dealer **stands on 17**.
- Player actions: **Hit, Stand, Double** on any two initial cards, **Split**
  initial equal-value cards.
- **No double after split.**
- **One split per hand**; split Aces receive one card only.
- Blackjack pays **3:2**; a winning hand pays 1:1; equal totals push.
- Dealer blackjack beats all player hands except a player blackjack, which
  pushes.
- No insurance and no surrender in this variant (not part of the selected
  ruleset).
- Single player against the dealer; fixed table bet and bankroll.

**Adaptation:** one player at the table instead of a full casino table; the
dealer/player rules are unchanged.

Sources:
- https://www.alc.ca/content/dam/alc/images/casino/live-blackjack/How%20to%20Play%20-%20Blackjack%20Live%20-%20EN.pdf
- https://wsgc.wa.gov/sites/default/files/2023-11/Blackjack%20Game%20Rules%20Revised%20April%202018%20cc.pdf

---

## 10. Road Hopper — Frogger rules

**Official source:** Hasbro *Frogger* manual for the 3-frog/5-home/30-second
rules; Konami arcade instructions and the arcade scoring reference for points.

**Rules implemented (arcade-style):**

- Start with **3 frogs/lives** (Hasbro manual; arcade operators could set
  3/5/7, but 3 is the chosen default).
- **5 home bays** at the top. Fill all five to complete the level.
- **30-second timer** per frog; when it expires, lose a life.
- Roadway: dodge cars; river: ride logs/turtles; avoid alligators and water.
- Movement is one hop up/down/left/right.
- **Scoring:** 10 points per forward hop, 50 per frog safely home, 1000 for
  completing all five homes, 200 for a lady frog or fly, and a time bonus of
  10 points per unused half-second.
- Completing a level increases the hazard speed. Levels are endless: after
  filling all five homes, the next level's river and road traffic are generated
  from the level number instead of using a fixed layout.
- Game over when all lives are lost.

**Adaptation:** the arcade game is single-player. The collection uses endless
procedural levels while keeping the 5-home, 30-second and 3-frog rules. The
5/7-life operator settings are not the default.

Sources:
- https://www.hasbro.com/common/instruct/FROGGER.PDF
- https://20goto10.co.uk/frogger/instructions.html
- https://gamefaqs.gamespot.com/arcade/563976-frogger/faqs/28293

---

## Rules tests

Each module must have automated tests against the rules:

| Game | Tests |
|---|---|
| Paddle Duel | serve to loser; score at 15; angle changes with contact; speed ramp |
| Nibble | wall death; self death; growth; speed level; score |
| Brick Buster | row values; 448/wall; 5 balls; two-wall completion |
| Block Drop | 7-bag has all 7; SRS kicks; hold once; lock delay; line scoring |
| Rock Storm | split counts; 20/50/100; wrap; extra ship at 10,000 |
| Space Raiders | 55 invaders; 10/20/30; UFO values; extra base at 1,500 |
| Number Merge | merge once per move; spawn 2/4; 2048 win; no-move loss |
| Minefield | first click safe; counts; chord; win/lose |
| Blackjack | ace 1/11; dealer stands 17; 3:2; split/double restrictions |
| Road Hopper | 5 homes; 30s; 10/hop; 50/home; 1000/level; time bonus |
