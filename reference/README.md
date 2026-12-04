# Reference: KilledByAPixel / TinyCode

A **local study clone** of
[KilledByAPixel/TinyCode](https://github.com/KilledByAPixel/TinyCode),
kept at `reference/TinyCode/` and excluded from this project's git index.

- Commit: `8f50f12` (shallow clone)
- License: **All rights reserved. View/study only.**
- The license explicitly forbids use, copying, modification, merging,
  publishing, distribution, sublicensing, selling, or derivative works
  without written permission.
- Some individual files carry a different header (for example the FreeCell
  source mentions CC BY-NC-SA 3.0); check each file before doing anything.
- We do **not** copy any TinyCode source into 1MB Arcade. The study notes in
  `docs/` are original summaries of techniques, with links back to the source.

## Why it is here

To study size-coding technique:

- 64–512 byte canvas demos
- 256-byte games (Frogger, Minesweeper, platformer, 3D maze)
- 1K games and demos (Skydreams, pinball, FreeCell, ZzFX, shoot-em-ups)
- 2K/13K games with generated levels and richer presentation

Read the notes first:

- [../docs/SKYDREAMS.md](../docs/SKYDREAMS.md)
- [../docs/TINYCODE.md](../docs/TINYCODE.md)
- [../docs/SIZE-CODING.md](../docs/SIZE-CODING.md)

## Refresh

```bash
cd reference/TinyCode
git fetch --depth 1 origin
git reset --hard origin/main
```

Do not commit this folder. `reference/TinyCode/` is in `.gitignore` on purpose.

## Open locally

Most demos are self-contained HTML files. Open the readable `index.html` and
the packed `index1k.html` side by side, or serve the folder:

```bash
cd reference/TinyCode
python3 -m http.server 8081
```

Then browse `http://localhost:8081/1K/Skydreams/` and compare the readable
and packed versions.
