# Wave 9 — 40 Textured 3D Games (Shipped)

**Status:** complete. The collection is **100 games**, **864,408 B (844.1 KiB)**,
with **61 tests passing**.

Every game uses:

- `Camera3D` + `BeginMode3D`;
- textured floors, walls and props through the shared procedural packs in
  `src/core3d.c`;
- a named character with its own opening and ending beat;
- a distinct objective. No game is a palette swap of another.

## Family 1 — First-person combat (`combat3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Ashfall | Cinder | Defend a brazier from ash husks for 75 seconds |
| Tide Break | Marlow | Shoot three flooded valves while eels hunt you |
| Static Saint | Saint-7 | Escort a drone across a railgun arena |
| Glass Warden | Wren | Protect a crystal from orb-firing cultists |
| Last Lamp | Ivy | Activate three lamps in a dark maze while a stalker hunts |

## Family 2 — Third-person action (`hero3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Moss Knight | Briar | Sword-and-shield boss with three bulbs |
| Tin Courier | Pip | Deliver three parcels across rooftops |
| Dune Tow | Sable | Tow a broken rover across a drone desert |
| Crown of Rust | Crown | Arena mech duel |
| Orchard 9 | Nine | Collect seeds and repair a metal orchard |

## Family 3 — First-person puzzle (`puzzle3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Room 404 | Oda | Rearrange a room with pressure plates |
| Salt Machine | Brine | Route water through three valves |
| Lightwell | Sol | Rotate mirrors to hit three receivers |
| Deep Archive | Index | Scan four memory glyphs in the dark |
| Tiny Giant | Mote | Change scale to fit doors and ledges |

## Family 4 — 3D vehicles (`vehicle3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Dust Run | Kick | Hoverbike canyon run |
| Hull Diver | Nix | Submarine tunnel with mines |
| Mag Lev | Line | Switch tracks on a magnetic train |
| Orbit Scoop | Peri | Collect debris around a planet |
| Tower Lift | Otis | Vertical cargo lift |

## Family 5 — 3D stealth (`stealth3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Night Shift 3D | Vale | Collect files under a guard's flashlight |
| Hollow Floor | Ash | Find three keys while a walker stalks |
| Signal Lost | Static | Reach the antenna through noise creatures |
| The Tenant | Rook | Steal three objects from an apartment |
| Cold Room | Floe | Light three heaters before freezing |

## Family 6 — 3D sports (`sport3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Zero-G Football | Kick | Score three goals in a 3D arena |
| Drone Derby | Zip | Race six gates |
| Splash Court | Wave | 3D volleyball to five |
| Ring Toss | Loop | Throw rings onto five pegs |
| Bowling 3D | Ten | Five frames on a 3D lane |

## Family 7 — 3D strategy (`tower3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Antenna | Relay | Defend a tower through five waves |
| Swarm Garden | Moss | Place three turrets, survive the swarm |
| Bridge Builder | Span | Place six blocks to cross a gap |
| Signal Tower | Beam | Route a beam to three receivers |
| Foundry | Ingot | Sort six crates into chutes |

## Family 8 — 3D dream rooms (`dream3d_kit`)

| Game | Character | Loop |
|---|---|---|
| Moth Museum | Moth | Light three exhibits without touching lamps |
| Paper Moon | Fold | Rotate a paper world to align the path |
| Tape Loop | Rewind | Use a 20-second rewind to collect three tapes |
| Small God | Sprout | Terraform three biomes on a tiny planet |
| The Last Window | June | Choose three memories through windows |

## Texture packs

The five existing runtime packs are reused by the new games:

- pack 0: dark industrial / circuit
- pack 1: neon mass-driver
- pack 2: moss, stone and metal
- pack 3: flooded tile and rust
- pack 4: rooftop concrete and windows

`src/core3d.c` generates 32×32 tiles at runtime; no external image files.
