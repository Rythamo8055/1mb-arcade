# Character Lab — Prototype 01

A runnable paper-doll character prototype for **1MB Arcade**.

**Base art:** Eris Esra's Character Template 4.2 (16×32).
**Prototype only.** The base licence allows use in games but not reuploading or
repackaging the template. See the main [NOTICE](../NOTICE.md) and the original
Read Me.

## Run it

```bash
cd prototype
python3 -m http.server 8000
```

Open **http://localhost:8000/web/**.

Or:

```bash
./serve.sh
```

Do not open `index.html` directly with `file://`; the JSON/metadata fetch needs a
local server.

## What is implemented

- **Importer/packer**: 193 frames from the 16×32 sheets, trimmed, packed into a
  256×512 atlas, with per-frame offsets and durations.
- **3 personalities**: Sunny (cheerful), Rusty (grumpy), Nia (nervous).
  Each changes palette, defaults, idle bob, timing, and quips.
- **3 hairstyles**: short, bob, ponytail.
- **3 outfits**: tee, hoodie, overalls.
- **4 faces**: neutral, happy, angry, surprised.
- **8 actions**: idle, walk, run, jump, punch, hit, interact, rotate.
- **8 directions**: 5 source rows + horizontal mirror.
- **Creator UI**: live preview, personality/hair/outfit/face/action/direction,
  2×/3× lineup, shareable URL hash.
- **Static lineups**: [lineup-3x.png](lineup-3x.png), [lineup-2x.png](lineup-2x.png).
- **Preview**: [preview.png](preview.png).

## What to judge

1. Do the three personalities read as different people?
2. Are the hair and outfit silhouettes distinct at 2× and 3×?
3. Do the faces read at game scale?
4. Does the paper-doll hold up in walk, jump, punch, and rotate?
5. Which combinations look best, and which look wrong?

Use the URL hash to share an exact look, e.g.:

```text
http://localhost:8000/web/#rusty.bob.hoodie.angry.idle.0.5
http://localhost:8000/web/#nia.ponytail.overalls.surprised.walk.2.5
```

Format: `personality.hair.outfit.face.action.direction.scale`.

## Asset budget

| Item | Bytes |
|---|---:|
| Base atlas (193 frames, PNG) | 15,112 |
| Hair overlays (3) | 1,152 |
| Outfit overlays (3) | 1,277 |
| Face overlays (4) | 1,152 |
| Metadata (prototype JSON) | 11,692 |
| **Total prototype payload** | **30,385** |

The final game will use a **4-bit atlas** (64 KB raw) and compact binary
metadata, compressed with the existing LZMA/RLE approach. The prototype JSON is
larger than the shipping format on purpose; it is easy to inspect.

The atlas is 256×512 RGBA in browser memory (~512 KB VRAM). A final 8-bit
indexed texture + palette shader would be ~128 KB VRAM.

## Known limits

- Hair/outfit/face are **static attachments** per direction, not per-frame cloth.
  They follow the head/chest anchor; long coats would need per-frame overlays.
- Side/back faces are approximate. The face overlay covers Down, Down-Side, and
  Side; the back directions show the hair/back of the head.
- Only 3 personalities, 3 hairstyles, 3 outfits, 4 faces. The plan targets 6–8
  of each.
- Colours are driven by the personality palette; there is no per-part colour
  picker yet.
- The metadata is JSON; the final game needs a compact binary format.
- The base template is **not** redistributable as an asset pack. Keep the art
  out of public repos; embed it in the game; credit ErisEsra.
- The base sprite's grey is treated as **skin shadow** in this prototype, so the
  tee/hoodie variants read as bare legs. The final version needs a leg/arm mask
  or a shorts/pants overlay.

## Next steps

1. Add 3 more personalities, 3 more hairstyles, 3 more outfits.
2. Add palette variants (hair/outfit colours independent of personality).
3. Add region masks or per-frame overlays for long coats and capes.
4. Port the actor/atlas loader to the C/WASM core.
5. Pack the atlas as 4-bit + LZMA; add a CI byte report.
6. Drop the actor into 3 genre kits and 3 games; test at 1×/2×/3×.

## Source layout

```text
prototype/
  tools/import_eris.py      # sheets -> trimmed atlas + metadata
  tools/make_overlays.py    # hair/outfit/face overlays
  tools/render_lineup.py    # static 2x/3x lineup sheets
  web/index.html
  web/style.css
  web/app.js
  web/assets/               # generated; do not publish as an asset pack
  lineup-3x.png
  lineup-2x.png
  preview.png
  serve.sh
```
