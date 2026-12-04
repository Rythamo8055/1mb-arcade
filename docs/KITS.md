# Shared Genre Kits and the 1.5 KB Game Budget

The 1.5 KB target is **not** a self-contained game with its own engine, renderer
and rules. That would be impossible without deleting features. It is the
**unique per-game payload** once the shared mechanics live in a reusable kit.

## Three layers

| Layer | What lives there | Counted as |
|---|---|---|
| **Core** | raylib, window, input, pixel font, panel/CRT drawing, pastel palette, audio synth, menu, HUD | Core, not per-game |
| **Kit** | One genre's mechanics and drawing: Pong kit, Snake kit, falling-block kit | Shared by all games in that genre |
| **Game module** | Title, rules text, palette overrides, tuning constants, optional hooks | The 1.5 KB budget |

This is the only honest way to reach 100 games: genre kits reused by many
games each, not 100 copies of the same collision, scoring and drawing code.
Wave 2 added ten kits (match-3, flip, memory, Sokoban, platform, shmup, dig,
racer, Sudoku, tower). Wave 3 added board and card kits: checkers, Reversi,
connect-four, battleship, dice, word search, nonogram, hearts, pyramid and a
shared card renderer. Wave 5 added nine multiplayer-classic kits: tic-tac-toe,
memory, dots and boxes, snakes and ladders, mancala, Go Fish, Old Maid,
dominoes and Nine Men's Morris. The 3D bonus added a software-raycast FPS kit
for Hell Byte; the city bonus added a third-person 3D open-city kit for Byte City 3D. The
48 kit-reskin games after that point were removed. Wave 7 added three bespoke
character kits: Lum, Mx. Borrow and Mugshot. Wave 8 added five dedicated 3D
kits: Null Sector, Gravity Run, Iron Bloom, Deep Six and Skyline Heist. Wave 9
added eight family kits that each carry five textured 3D games.

## Current split

The unique payload includes `.text.*`, `.rodata.*` and `.data.rel.ro.*` (the
64-byte `Game` descriptor).

| Game | Unique payload | Shared kit |
|---|---:|---:|
| Paddle Duel | **208 B** | **5,369 B** |
| Nibble | **211 B** | **2,589 B** |
| Brick Buster | **198 B** | **2,893 B** |
| Block Drop | **266 B** | **6,908 B** |
| Rock Storm | **228 B** | **5,341 B** |
| Space Raiders | **199 B** | **4,149 B** |
| Number Merge | **202 B** | **2,430 B** |
| Minefield | **231 B** | **3,144 B** |
| Blackjack | **217 B** | **3,471 B** |
| Road Hopper | **217 B** | **4,083 B** |
| Gem Swap | **200 B** | **2,955 B** |
| Lights Out | **206 B** | **1,515 B** |
| Simon Says | **206 B** | **2,696 B** |
| Box Push | **199 B** | **3,503 B** |
| Jump Kid | **221 B** | **6,961 B** |
| Star Swarm | **202 B** | **6,128 B** |
| Garden Dig | **193 B** | **4,518 B** |
| Turbo Lane | **216 B** | **4,448 B** |
| Number Grid | **205 B** | **3,366 B** |
| Tiny Towers | **216 B** | **7,810 B** |
| Crown Chase | **215 B** | **5,358 B** |
| Flip Field | **213 B** | **4,096 B** |
| Four Drop | **202 B** | **2,960 B** |
| Sea Search | **200 B** | **3,170 B** |
| Deep Field | **236 B** | **3,144 B** |
| Poker Dice | **204 B** | **2,958 B** |
| Word Hunt | **207 B** | **2,639 B** |
| Pixel Nonogram | **211 B** | **2,839 B** |
| Heart Trick | **194 B** | **3,179 B** |
| Pair Pyramid | **215 B** | **2,896 B** |
| Tiny Catch | **212 B** | **2,600 B** |
| Tower Stack | **194 B** | **2,458 B** |
| Bounce Up | **189 B** | **2,648 B** |
| Boom Garden | **208 B** | **4,817 B** |
| Rhythm Tap | **196 B** | **2,288 B** |
| Dungeon Byte | **196 B** | **3,506 B** |
| Cloud Cafe | **219 B** | **3,483 B** |
| Pixel Garden | **195 B** | **3,142 B** |
| One Button Dungeon | **207 B** | **3,266 B** |
| Endless Lift | **208 B** | **2,888 B** |
| Tic Tac Toe | **196 B** | **2,392 B** |
| Memory Match | **188 B** | **2,202 B** |
| Dots & Boxes | **193 B** | **3,146 B** |
| Snakes & Ladders | **199 B** | **3,109 B** |
| Mancala | **192 B** | **2,480 B** |
| Go Fish | **195 B** | **2,878 B** |
| Old Maid | **199 B** | **2,332 B** |
| Dominoes | **191 B** | **4,284 B** |
| Nine Men's Morris | **205 B** | **4,134 B** |
| Hell Byte | **225 B** | **15,763 B** |
| Byte City 3D | **245 B** | **14,685 B** |
| Sky Drift | **251 B** | **5,079 B** |
| Lum | **238 B** | **8,831 B** |
| Mx. Borrow | **243 B** | **7,136 B** |
| Mugshot | **259 B** | **5,846 B** |
| Null Sector | **244 B** | **8,448 B** |
| Gravity Run | **225 B** | **6,134 B** |
| Iron Bloom | **221 B** | **6,039 B** |
| Deep Six | **232 B** | **6,862 B** |
| Skyline Heist | **227 B** | **7,755 B** |

### Wave 9 3D family kits

| Kit | Games | Module range | Kit payload |
|---|---:|---|---:|
| Combat 3D | Ashfall, Tide Break, Static Saint, Glass Warden, Last Lamp | 224–249 B | **12,139 B** |
| Hero 3D | Moss Knight, Tin Courier, Dune Tow, Crown of Rust, Orchard 9 | 224–263 B | **12,247 B** |
| Puzzle 3D | Room 404, Salt Machine, Lightwell, Deep Archive, Tiny Giant | 225–246 B | **12,423 B** |
| Vehicle 3D | Dust Run, Hull Diver, Mag Lev, Orbit Scoop, Tower Lift | 221–249 B | **18,643 B** |
| Stealth 3D | Night Shift 3D, Hollow Floor, Signal Lost, The Tenant, Cold Room | 250–263 B | **11,717 B** |
| Sport 3D | Zero-G Football, Drone Derby, Splash Court, Ring Toss, Bowling 3D | 215–237 B | **12,245 B** |
| Tower 3D | Antenna, Swarm Garden, Bridge Builder, Signal Tower, Foundry | 216–253 B | **12,122 B** |
| Dream 3D | Moth Museum, Paper Moon, Tape Loop, Small God, The Last Window | 221–251 B | **12,239 B** |

| Summary | Value |
|---|---:|
| **100 unique modules** | **22,207 B** |
| **Average unique module** | **222 B** |
| Largest module (Block Drop) | **266 B** |
| **68 unique kits** | **370,867 B** |
| Largest kit (Vehicle 3D) | **18,643 B** |
| **Runnable binary** | **864,408 B** |

Minefield and Deep Field share the mine kit; Heart Trick and Pair Pyramid share
the card kit. The table above counts the kit next to each game for readability;
the total row counts each kit file once.

The binary did **not** shrink when the split happened. The logic still exists;
it moved into the kits. What changed is the marginal cost of the next game:

- a second Pong-like game is ~212 B plus a config;
- a second Snake-like game is ~212 B plus a config;
- a second falling-block game is ~270 B plus a config;
- a second card/board game is ~200 B plus a rules hook;
- a character game is **not** a config reskin. Lum, Mx. Borrow and Mugshot each
  got a bespoke kit (5.5–8.8 KB) because their body rules do not share verbs or
  camera. The five Wave 8 3D games are standalone kits too; the 40 Wave 9
  games share eight family kits, five distinct modes per kit.

## Amortized cost at ten games per kit

| Kit | Kit + 10 modules | Per game |
|---|---:|---:|
| Paddle Duel | 5,369 + 10 × 208 = 7,449 B | **745 B** |
| Nibble | 2,589 + 10 × 211 = 4,699 B | **470 B** |
| Brick Buster | 2,893 + 10 × 198 = 4,873 B | **487 B** |
| Block Drop | 6,908 + 10 × 266 = 9,568 B | **957 B** |
| Rock Storm | 5,341 + 10 × 228 = 7,621 B | **762 B** |
| Space Raiders | 4,149 + 10 × 199 = 6,139 B | **614 B** |
| Number Merge | 2,430 + 10 × 202 = 4,450 B | **445 B** |
| Minefield | 3,144 + 10 × 231 = 5,454 B | **545 B** |
| Blackjack | 3,471 + 10 × 217 = 5,641 B | **564 B** |
| Road Hopper | 4,083 + 10 × 217 = 6,253 B | **625 B** |
| Gem Swap | 2,955 + 10 × 200 = 4,955 B | **496 B** |
| Lights Out | 1,515 + 10 × 206 = 3,575 B | **358 B** |
| Simon Says | 2,696 + 10 × 206 = 4,756 B | **476 B** |
| Box Push | 3,503 + 10 × 199 = 5,493 B | **549 B** |
| Jump Kid | 6,961 + 10 × 221 = 9,171 B | **917 B** |
| Star Swarm | 6,128 + 10 × 202 = 8,148 B | **815 B** |
| Garden Dig | 4,518 + 10 × 193 = 6,448 B | **645 B** |
| Turbo Lane | 4,448 + 10 × 216 = 6,608 B | **661 B** |
| Number Grid | 3,366 + 10 × 205 = 5,416 B | **542 B** |
| Tiny Towers | 7,810 + 10 × 216 = 9,970 B | **997 B** |
| Crown Chase | 5,358 + 10 × 215 = 7,508 B | **751 B** |
| Flip Field | 4,096 + 10 × 213 = 6,226 B | **623 B** |
| Four Drop | 2,960 + 10 × 202 = 4,980 B | **498 B** |
| Sea Search | 3,170 + 10 × 200 = 5,170 B | **517 B** |
| Deep Field | 3,144 + 10 × 236 = 5,504 B | **550 B** |
| Poker Dice | 2,958 + 10 × 204 = 4,998 B | **500 B** |
| Word Hunt | 2,639 + 10 × 207 = 4,709 B | **471 B** |
| Pixel Nonogram | 2,839 + 10 × 211 = 4,949 B | **495 B** |
| Heart Trick | 3,179 + 10 × 194 = 5,119 B | **512 B** |
| Pair Pyramid | 2,896 + 10 × 215 = 5,046 B | **505 B** |
| Tiny Catch | 2,600 + 10 × 212 = 4,720 B | **472 B** |
| Tower Stack | 2,458 + 10 × 194 = 4,398 B | **440 B** |
| Bounce Up | 2,648 + 10 × 189 = 4,538 B | **454 B** |
| Boom Garden | 4,817 + 10 × 208 = 6,897 B | **690 B** |
| Rhythm Tap | 2,288 + 10 × 196 = 4,248 B | **425 B** |
| Dungeon Byte | 3,506 + 10 × 196 = 5,466 B | **547 B** |
| Cloud Cafe | 3,483 + 10 × 219 = 5,673 B | **567 B** |
| Pixel Garden | 3,142 + 10 × 195 = 5,092 B | **509 B** |
| One Button Dungeon | 3,266 + 10 × 207 = 5,336 B | **534 B** |
| Endless Lift | 2,888 + 10 × 208 = 4,968 B | **497 B** |
| Tic Tac Toe | 2,392 + 10 × 196 = 4,352 B | **435 B** |
| Memory Match | 2,202 + 10 × 188 = 4,082 B | **408 B** |
| Dots & Boxes | 3,146 + 10 × 193 = 5,076 B | **508 B** |
| Snakes & Ladders | 3,109 + 10 × 199 = 5,099 B | **510 B** |
| Mancala | 2,480 + 10 × 192 = 4,400 B | **440 B** |
| Go Fish | 2,878 + 10 × 195 = 4,828 B | **483 B** |
| Old Maid | 2,332 + 10 × 199 = 4,322 B | **432 B** |
| Dominoes | 4,284 + 10 × 191 = 6,194 B | **619 B** |
| Nine Men's Morris | 4,134 + 10 × 205 = 6,184 B | **618 B** |
| Hell Byte | 15,763 + 10 × 225 = 18,013 B | **1,801 B** |
| Byte City 3D | 14,685 + 10 × 245 = 17,135 B | **1,714 B** |
| Sky Drift | 5,079 + 10 × 251 = 7,589 B | **759 B** |
| **Average** | — | **612 B** |

The first 50 games are under 1 KB amortized. The two bonus games carry larger
kits: Hell Byte is 1.8 KB amortized and Byte City 3D is 1.71 KB. Their unique
modules are still only 225 B and 245 B; the 1.5 KB target is the module, not the
shared kit. A 100-game artifact with the kits reused ten times each should land
around **750–850 KB**, well under 1 MB.

## Rules for a new game

1. **Pick an existing kit only when the character’s body rule is the same.**
   A new character game gets a dedicated kit when its body, verbs or camera do
   not fit. Do not ship a config-file reskin as a new game; that is what the
   removed Wave 6 did.
2. **Put new mechanics in the kit**, never in a per-game copy. If two games need
   a mechanic, it belongs in the kit.
3. **Keep the module under 1.5 KB** of `.text + .rodata + .data.rel.ro`.
   Measure it with `make modules`.
4. **Keep the total artifact under 1,000,000 B**, kits and core included.
5. **No per-game fonts, audio banks or sprite sheets.** Use the shared pixel
   font, synth bank and palette.
6. **Optional hooks are small.** A unique rule is a callback or a few constants;
   it is not a second draw loop.

## Kit roadmap

| Kit | Reuses | Example games |
|---|---|---|
| Paddle | Pong variants, wall-ball | Paddle Duel, Paddle Twins |
| Snake | grid movement, growth, death | Nibble, Garden Gum |
| Block | falling pieces, bag, SRS | Block Drop, Crate Fall |
| Sky | pseudo-3D road, lanes, gaps, jump | Sky Drift |
| Breakout | bricks, paddle, ball | Brick Buster |
| Shooter | waves, bullets, invaders | Space Raiders |
| Rock | vector rocks, thrust, wrap | Rock Storm |
| Merge | 4×4 grid, slide/merge | Number Merge |
| Mine | grid, counts, flood fill | Minefield |
| Cards | deck, hands, bets | Blackjack |
| Hopper | lanes, traffic, goal rows | Road Hopper |
| Match | 8×8 match-3, cascades | Gem Swap |
| Flip | 5×5 cross-flip | Lights Out |
| Memory | pad sequence, playback | Simon Says |
| Sokoban | crates, pads, undo | Box Push |
| Platform | run, jump, coins, doors | Jump Kid |
| Shmup | waves, aimed bullets, drops | Star Swarm |
| Dig | soil grid, gems, falling rocks | Garden Dig |
| Racer | road curves, traffic, finish | Turbo Lane |
| Sudoku | 9×9 grid, givens, hints | Number Grid |
| Tower | path, towers, waves, base | Tiny Towers |
| Checkers | 8×8 draughts, captures, kings | Crown Chase |
| Reversi | 8×8 flips, passes | Flip Field |
| Connect | 7×6 column drops | Four Drop |
| Battleship | 10×10 fleet, shots, hunt | Sea Search |
| Mines (XL) | 16×16/40 config | Deep Field |
| Dice | five dice, holds, poker hands | Poker Dice |
| Word | 10×10 grid, hidden words | Word Hunt |
| Nonogram | 10×10 clues, fill/X | Pixel Nonogram |
| Hearts | 52-card trick game | Heart Trick |
| Pyramid | 28-card pair-to-13 | Pair Pyramid |
| Fishing | pond, hook, depth score | Tiny Catch |
| Stack | sliding blocks, overlap | Tower Stack |
| Bounce | auto-bounce platforms | Bounce Up |
| Bomb maze | cross blasts, hedges | Boom Garden |
| Rhythm | lanes, beat windows | Rhythm Tap |
| Roguelike | rooms, key, stairs | Dungeon Byte |
| Cafe | orders, patience | Cloud Cafe |
| Garden | plots, growth, pests | Pixel Garden |
| One-button | auto-run, jump/attack | One Button Dungeon |
| Lift | floors, passengers | Endless Lift |
| Tic-tac-toe | 3×3 lines, win check | Tic Tac Toe |
| Memory pairs | 4×4 cards, turn logic | Memory Match |
| Dots | dot grid, edge claims, boxes | Dots & Boxes |
| Race board | 100 squares, snakes/ladders | Snakes & Ladders |
| Mancala | pits, stores, sowing | Mancala |
| Go Fish | rank asks, books | Go Fish |
| Old Maid | pair shedding, blind draw | Old Maid |
| Dominoes | double-six tiles, open ends | Dominoes |
| Morris | rings, mills, placement/move | Nine Men's Morris |
| Raycaster | software 3D, billboards, textures | Hell Byte |
| City | third-person 3D city, cars, traffic, radar | Byte City 3D |

The kits are deliberately genre-sized, not game-sized: one kit supports ten
variations, and each variation keeps its own rules text and tuning.
