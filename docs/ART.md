# Art Direction — Pastel Pixel Arcade

The first presentation pass used a native-resolution TTF and rounded cards. It
was readable, but it read as a web dashboard. The current direction is the
opposite: **one pixel-art language, pastel, no cards, no web panels.**

## Palette

| Role | Hex | Use |
|---|---|---|
| Cream | `#FAF0E2` | panels, text on dark, HUD |
| Cream 2 | `#EBDBC9` | panel shade, checkerboard |
| Plum | `#3D2F42` | outlines, dark text, board |
| Plum 2 | `#65526C` | secondary text, screws |
| Peach | `#F4B19B` | selected rows, stands, skin |
| Mint | `#A8D8C9` | courts, LCDs, positive accents |
| Lavender | `#BEAEDD` | sky, wallpaper, panels |
| Butter | `#F6D691` | sun, highlights, player |
| Sky | `#B0DCE2` | windows, water, blocks |
| Rose | `#E28E96` | food, CPU, danger, accents |
| Sage | `#80A892` | snake body, hills, plants |

Use a small palette per screen. Do not add neon glows or pure black.

## Rules

- **Hard edges.** No rounded web cards. Pixel panels have 2–3 px outlines and a
  hard offset shadow.
- **Integer type.** The 8×8 font is drawn at 2×, 3×, 4×, 6×… Never at a fractional
  scale.
- **Chunky primitives.** Backgrounds are made of bands, blocks, checkerboards and
  stepped hills. Avoid smooth gradients except inside the CRT texture.
- **Limited detail.** A 480×270 playfield cannot hold a painting; a few strong
  shapes read better than many small ones.
- **Pastel, not washed out.** Keep plum outlines and cream highlights so the
  pastel fills still have contrast.
- **One composition.** Menu and game share the palette, font, panel language and
  shadow direction.

## Menu

The menu is an **arcade room**, not a landing page:

- banded sunset sky, sun, drifting clouds, stepped hills;
- checkerboard floor;
- a hanging **1MB ARCADE** plaque;
- a tall cream **selection board** with seven full-width rows and small pixel
  icons;
- a large cream **CRT** on the right with a live procedural preview of the
  selected game;
- a **NOW PLAYING** plaque, and a two-line control strip.

No card grid, no progress dashboard, no native TTF.

## 3D texture packs

The five 3D games use runtime-generated **32×32 texture packs**, four tiles per
pack: floor, wall, hazard/trim and prop. They are rendered with tiled UVs on
textured quads, so panels repeat at world scale instead of stretching one image
across a whole wall. No external image files are shipped; `src/core3d.c`
generates all twenty tiles from palette hashes at first draw.

| Game | Pack |
|---|---|
| Null Sector | dark metal floor, circuit-panel wall, hazard pillars, drone plate |
| Gravity Run | mass-driver floor, ribbed tunnel panel, chevron trim, circuit prop |
| Iron Bloom | moss/stone ground, block wall, metal planter, petal band |
| Deep Six | flooded tile, rusted bulkhead, caution trim, valve prop |
| Skyline Heist | rooftop concrete, lit facade, neon trim, vent panel |

## Game worlds

| Game | World | Key colors |
|---|---|---|
| Paddle Duel | peach tennis arena, mint court, crowd pixels, cream lines | Peach, Mint, Sage, Butter, Rose |
| Nibble | mint LCD handheld in a peach shell, cream bezel, speaker holes | Mint, Sage, Peach, Cream, Rose |
| Block Drop | plum toy cabinet in a lavender workshop, candy blocks, window, plant | Plum, Cream, Lavender, Mint, Peach, Butter |
| Brick Buster | lavender hall, candy-brick wall, mint paddle | Lavender, Peach, Mint, Cream, Butter |
| Rock Storm | dark plum space, pastel asteroid outlines, cream ship | Plum, Mint, Sky, Butter, Cream |
| Space Raiders | dark plum starfield, rose/mint invaders, mint shields | Plum, Rose, Mint, Cream, Butter |
| Number Merge | lavender board, cream/butter/peach tiles | Lavender, Cream, Butter, Peach, Rose |
| Minefield | lavender field, mint/sky hidden tiles, cream open tiles | Lavender, Mint, Sky, Cream, Rose |
| Blackjack | sage table, cream/peach cards, butter chips | Sage, Cream, Peach, Butter, Rose |
| Road Hopper | mint start, sky river, plum road, pastel traffic | Mint, Sky, Plum, Peach, Lavender, Sage |
| Gem Swap | cream board, six pastel gem shapes, plum cursor | Cream, Mint, Peach, Butter, Sky, Lavender, Rose |
| Lights Out | lavender toy board, butter lights, plum dark cells | Lavender, Butter, Plum, Cream, Rose |
| Simon Says | cream toy console, four large pastel pads, plum symbols | Cream, Mint, Peach, Butter, Sky, Plum |
| Box Push | lavender walls, peach crates, mint pads, sage keeper | Lavender, Peach, Mint, Sage, Cream, Plum |
| Jump Kid | layered pastel hills, lavender ledges, sage hero, butter stars | Lavender, Peach, Mint, Sage, Butter, Rose |
| Star Swarm | dark plum space, scattering stars, rose/peach swarm, mint ship | Plum, Rose, Peach, Mint, Butter, Cream |
| Garden Dig | peach soil, cream tunnels, mint gems, lavender rocks, sage digger | Peach, Cream2, Mint, Lavender, Sage, Plum |
| Turbo Lane | mint fields, plum curved road, butter dashes, rose player car | Mint, Sage, Plum, Cream, Butter, Peach, Rose |
| Number Grid | lavender desk, cream paper grid, plum givens, sky user digits | Lavender, Cream, Plum, Sky, Rose, Peach |
| Tiny Towers | mint lawn, cream path, lavender castle, pastel tower types | Mint, Sage, Cream2, Lavender, Butter, Peach, Sky |
| Crown Chase | lavender room, plum/cream checkerboard, rose and cream draughts | Lavender, Plum, Cream, Rose, Mint |
| Flip Field | sage field, mint board, plum/cream reversi discs | Sage, Mint, Plum, Cream, Peach |
| Four Drop | lavender room, sky board, rose/cream discs | Lavender, Sky, Rose, Cream, Plum |
| Sea Search | two sky/ lavender grids, cream ships, rose hits | Lavender, Sky, Cream, Rose, Plum |
| Deep Field | lavender field, mint/sky 16×16 tiles, plum mines | Lavender, Mint, Sky, Plum, Rose |
| Poker Dice | cream table, plum pips, peach held die | Cream2, Cream, Plum, Peach, Rose |
| Word Hunt | lavender desk, cream letter grid, butter found word | Lavender, Cream, Cream2, Butter, Plum |
| Pixel Nonogram | lavender desk, cream paper, plum pixels, rose cursor | Lavender, Cream, Plum, Rose, Sage |
| Heart Trick | sage card table, cream cards, rose hearts | Sage, Cream, Plum, Rose, Butter |
| Pair Pyramid | sage table, dark card backs, cream/rose faces | Sage, Plum, Cream, Rose, Butter |
| Tiny Catch | sky over banded pond, peach boat, pastel fish | Sky, Cream, Peach, Rose, Mint |
| Tower Stack | lavender sky, city silhouette, candy blocks | Lavender, Peach, Butter, Mint, Rose |
| Bounce Up | sky/lavender gradient, cream/mint/peach platforms | Sky, Lavender, Mint, Peach, Cream |
| Boom Garden | mint hedge maze, plum walls, butter blasts | Mint, Sage, Plum, Lavender, Butter |
| Rhythm Tap | dark plum lanes, four pastel note colors | Plum, Rose, Peach, Mint, Sky |
| Dungeon Byte | plum dungeon, cream floors, sage hero, rose bugs | Plum, Cream, Lavender, Sage, Rose |
| Cloud Cafe | lavender wall, cream counter, peach/mint cups | Lavender, Cream, Peach, Mint, Butter |
| Pixel Garden | mint field, peach soil, rose/butter blooms | Mint, Sage, Peach, Rose, Butter |
| One Button Dungeon | dark brick dungeon, lavender ground, sage hero | Plum, Lavender, Sage, Rose, Butter |
| Endless Lift | lavender building, cream floors, butter lift | Lavender, Cream, Peach, Butter, Rose |
| Tic Tac Toe | lavender desk, cream paper grid, rose X and sky O | Lavender, Cream, Plum, Rose, Sky |
| Memory Match | lavender table, patterned plum card backs, cream faces | Lavender, Cream, Plum, Rose, Peach |
| Dots & Boxes | lavender room, cream dot paper, rose/sky claimed edges | Lavender, Cream, Plum, Rose, Sky |
| Snakes & Ladders | lavender room, mint/cream 100-square board, peach ladders, rose snakes | Lavender, Mint, Cream, Peach, Rose |
| Mancala | cream table, peach board, sage pits, rose/sky seeds | Cream2, Peach, Sage, Rose, Sky, Plum |
| Go Fish | sage table, cream cards, plum card backs, rose/sky suits | Sage, Cream, Plum, Rose, Sky |
| Old Maid | lavender table, cream/plum cards, rose queen | Lavender, Cream, Plum, Rose, Butter |
| Dominoes | lavender table, sage play mat, cream tiles with plum pips | Lavender, Sage, Cream, Plum, Rose |
| Nine Men's Morris | lavender room, cream ring board, rose/sky pieces | Lavender, Cream, Plum, Rose, Sky |
| Hell Byte | dark foundry/stone/tech corridors, raycast walls, floor and ceiling textures, fog, red-lit HUD | Plum, Cream, Rose, Mint, Butter |
| Byte City 3D | third-person 3D city, textured asphalt/sidewalks, brick and tech roofs, lit facades, low-poly cars and police lights | Plum, Cream, Peach, Mint, Rose, Butter |
| Lum | dark lighthouse ribs, warm wax pools, peach platforms, one candle body | Plum, Cream, Butter, Peach, Rose |
| Mx. Borrow | dusk wallpaper, wooden floor, half-ghost lavender, object faces | Plum, Lavender, Sky, Sage, Peach, Cream |
| Mugshot | photo-booth curtain, cream target card, peach faces, camera flash | Plum, Peach, Cream, Rose, Butter, Sky |
| Null Sector | dark relay hall, grid floor, neon pillars, low-poly drones | Plum, Rose, Mint, Butter, Cream |
| Gravity Run | square neon mass-driver tunnel, speed streaks, block obstacles | Sky, Rose, Lavender, Butter, Plum |
| Iron Bloom | circular garden arena, sage stem, pastel bulbs, repair robot | Sage, Rose, Butter, Sky, Mint, Cream |
| Deep Six | flooded teal station, pipework, cyan bulkheads, glowing cores | Sky, Mint, Plum, Butter, Cream |
| Skyline Heist | night rooftops, distant lit towers, butter edges, glider courier | Plum, Sky, Butter, Rose, Mint, Cream |
| Wave 9 combat 3D | dark relay halls, hazard panels, ash/ember enemies | Rose, Butter, Plum, Mint, Cream |
| Wave 9 hero 3D | moss arenas, neon quays, rust mechs, metal orchards | Sage, Peach, Mint, Sky, Butter |
| Wave 9 puzzle 3D | cream rooms, relay beams, archives, tiny scale pads | Cream, Sky, Rose, Mint, Plum |
| Wave 9 vehicle 3D | canyons, flooded tunnels, maglev tracks, orbit, lift shafts | Sky, Rose, Lavender, Butter, Plum |
| Wave 9 stealth 3D | dark apartments, freezer rooms, flashlight cones | Plum, Rose, Sky, Cream, Mint |
| Wave 9 sport 3D | zero-g courts, gates, splash courts, lanes | Mint, Sage, Cream, Rose, Sky |
| Wave 9 tower 3D | antenna masts, garden plots, bridges, beams, foundry belts | Lavender, Sage, Plum, Butter, Cream |
| Wave 9 dream 3D | paper moons, museum cases, tape rooms, tiny planets | Plum, Butter, Lavender, Mint, Cream |
| Sky Drift | 500-stripe star sky with a pastel sun, climbing block road, marble player | Lavender, Peach, Cream, Mint, Sky, Rose, Sage |

## Screen furniture

- **Top bar:** cream, plum rule, peach status square, pixel title and score.
- **Bottom bar:** cream, plum rule, game controls, `M SOUND`, volume, menu hints.
- **Bezel:** thick cream frame with plum outline and a soft hard shadow.
- **CRT:** subtle scanlines and vignette, not a heavy blur.

## Scaling

Most playfields are 480×270; Sky Drift renders at 960×540. Fit mode fills the
window; Integer mode uses whole pixels. The menu and HUD are native-resolution but built from the same pixel
grid and font, so the interface stays crisp without becoming a web page.

## Checklist for a new game

- [ ] Uses the shared palette, not neon.
- [ ] Draws with rectangles, circles, lines and the 8×8 font only.
- [ ] Has a pastel background/world, not a flat dark rectangle.
- [ ] Has at least one animated detail (crowd, plant, stars, scanline, spark).
- [ ] Uses hard outlines and a consistent shadow direction.
- [ ] Has a native top bar and control strip.
- [ ] Uses shared SFX and `M` / `[` / `]` controls.
- [ ] Looks like a game screen at 720p and 4K.
