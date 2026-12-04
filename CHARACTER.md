# The Character — Customization, Personality, and Technical Spec

**Base:** Eris Esra's Character Template 4.2, 16×32 variant
**Role:** the shared mascot for all 100 games
**Goal:** a character that looks good, feels alive, and can be customized
without exploding the 1 MB budget.

---

## 0. The design thesis

Most “customization” in tiny games is palette swaps. That is cheap, but it does
not create a character. This project uses a **paper-doll mascot**:

- One animated base body.
- A 5-colour palette that can be swapped globally.
- Hand-authored **hair, outfit, accessory, and expression overlays** attached to
  the head, torso, and hand.
- **Personality** expressed through idle behaviour, timing, expressions,
  quips, and default style.
- A character creator that previews the result in motion.

The base is only 16×32. The overlays are small. The personality is data and
code, not new art. That is how we get a character that feels authored while
staying inside the budget.

> **One body, many people. One character, one hundred games.**

---

## 1. The base asset

### 1.1 What it is

- 16×32 pixel art inside a 48×48 cell.
- 8 actions: Idle, Walk, Run, Jump, Punch, Hit, Interact, Rotate.
- 5 source directions: Down, Down-Side, Side, Up-Side, Up.
- The right half is mirrored → 8 directions.
- 193 frames in the 16×32 set.
- 5-colour flattened layer: cream (skin/hair/shirt), dark outline, grey-beige
  (pants/shoes/hair shadow), pink blush, peach shadow.
- Base timing: 100 ms/frame (10 FPS), with custom Punch/Hit timings.
- Original sheets: ~30.7 KB. Trimmed/packed: ~17 KB PNG or 64 KB raw 4-bit.

### 1.2 Action inventory

| Action | Frames/direction | Total | Timing | Use |
|---|---:|---:|---|---|
| Idle | 4 | 20 | 100 ms | breathing, waiting, menus |
| Walk | 4 | 20 | 100 ms | normal movement |
| Run | 6 | 30 | 100 ms | fast movement, chase |
| Jump | 5 | 25 | 100 ms | jump/fall; last frame can land |
| Punch | 7 | 35 | 100,100,200,50,100,100,100 ms | attack, dig, press |
| Hit | 7 | 35 | 100,100,50,25–50,25–50,25–50,50–100 ms | damage, knockdown, death |
| Interact | 4 | 20 | 100 ms | doors, pickups, dialogue, shops |
| Rotate | 8 | 8 | 100 ms | turn, spin, dance, teleport |

The Punch wind-up is 200 ms; the impact is 50 ms. That is where hit-stop and
screen shake go. The Hit animation is a flinch/knockdown with recovery; hold
the knockdown frame and fade for a death.

### 1.3 Directions

| Row | Name | Angle | Use |
|---|---|---|---|
| 0 | Down | 0° | front, facing camera |
| 1 | Down-Side | 45° | front-left |
| 2 | Side | 90° | left profile |
| 3 | Up-Side | 135° | back-left |
| 4 | Up | 180° | back |

Mirror rows 1–3 for the right half. For 4-way games use Down, Side (mirrored),
Up. For side-scrollers use Side (mirrored). For top-down use all five plus
mirror.

---

## 2. Customization layers

### 2.1 What the player can change

| Layer | Target options | Cost | Notes |
|---|---:|---|---|
| Skin tone | 6 | palette | global base colour |
| Hair style | 8 (launch 6) | overlay atlas | hand-authored silhouettes |
| Hair colour | 8 | palette | independent from skin |
| Outfit | 8 (launch 6) | overlay atlas | vests, tees, jackets, dresses, overalls, uniforms |
| Outfit colour | 8 | palette | independent from skin/hair |
| Accessory | 8 (launch 6) | overlay atlas | cap, beanie, headphones, glasses, scarf, mask, backpack, none |
| Expression | 8 | tiny overlay | neutral, happy, angry, sad, surprised, wink, sleepy, determined |
| Personality | 6 | data + code | idle behaviour, timing, quips, defaults |
| Palette | 12 curated | ~64 B each | full-character colour sets |
| Character code | shareable | 8 B | stores the choices |

This is enough for **tens of thousands of visible combinations** without
thousands of full atlases.

### 2.2 How the paper doll works

The base is flattened, so colour alone cannot separate hair from shirt. The
solution is layered:

1. **Base body** — animation and silhouette.
2. **Global palette** — recolours the base’s five colours: cream
   (skin/hair/shirt), dark outline, grey (pants/shoes/hair shadow), pink blush,
   peach shadow.
3. **Hair overlay** — covers the base hair; anchored to the head. Hair colour is
   independent.
4. **Outfit overlay** — covers the torso; anchored to the chest. Outfit colour is
   independent. The base arms/legs remain skin/pants.
5. **Accessory overlay** — hat, glasses, scarf, etc.; anchored to the head or
   back.
6. **Expression overlay** — eyes/mouth; anchored to the face.
7. **Personality** — animation modifiers and quips.

The hair and outfit overlays cover the cream regions they replace, so the
remaining cream reads as skin. The overlays are **static attachments per
direction**, not redrawn for every animation frame. They follow the head/chest
anchor as the body animates. This is the key byte saving: 8 hairstyles × 5
directions = 40 sprites, not 8 × 5 × 193.

Trade-off: a static outfit does not deform with every arm swing. Design outfits
that work with the base motion: vests, tees, jackets, dresses, overalls,
uniforms. Avoid long coats that need per-frame cloth. If a specific outfit needs
it, author per-frame overlays for that outfit only.

### 2.3 Optional upgrade: region masks

If the static overlays are not enough, add a **4-bit region map** per frame that
assigns each pixel to a material: skin, hair, shirt, pants, shoes, outline,
blush. Then the shader colours each region independently. This allows outfit
colours without overlays, but the mask atlas is larger and needs per-frame
authoring.

Recommendation: **start with the overlay paper doll**, add region masks only if
a specific game or outfit needs them.

---

## 3. Personality

Personality is what turns a sprite into a character. It is mostly data:

| Personality | Vibe | Idle | Walk/Run | Punch | Hit | Quips | Default |
|---|---|---|---|---|---|---|---|
| **Sunny** | cheerful, bouncy | bob, look around | light, quick | wild | dramatic | optimistic | bright palette, cap |
| **Rusty** | grumpy, heavy | slouch, tap foot | heavy, slow | heavy | stoic | deadpan | muted palette, beanie |
| **Nia** | nervous, twitchy | glance, fidget | fast, jittery | quick | flinch | anxious | cool palette, headphones |
| **Rex** | cocky, stylish | lean, smirk | swagger | showy | annoyed | boastful | bold palette, sunglasses |
| **June** | kind, calm | gentle sway | steady | measured | patient | warm | soft palette, scarf |
| **Pixel** | chaotic, glitchy | jitter/glitch | erratic | random | comic | absurd | neon palette, visor |

### 3.1 What personality changes

- **Idle:** vertical bob amplitude, speed, lean, fidget frequency, blink rate.
- **Walk/Run:** speed multiplier (0.9–1.1), cadence, lean.
- **Punch:** wind-up/recovery scale, squash/stretch, hit-stop.
- **Hit:** knockback distance, spin, expression.
- **Expression:** default face; reaction faces.
- **Quips:** 4–8 short lines per personality, shown as text bubbles.
- **Sound:** synth blip pitch/timbre.
- **Defaults:** palette, accessory, hair.

### 3.2 Balance rule

Personality is **cosmetic + tiny timing**, never a strict upgrade. If a
personality gets a gameplay modifier, it must be a trade-off (e.g., +5% speed,
−5% punch) and must be optional. The 100 games should not be balanced around
personality.

### 3.3 Quips

- 4–8 lines per personality, 2–6 words each.
- Shown on idle, punch, hit, win, lose.
- Text bubbles, no voice acting.
- Examples:
  - Sunny: “Let’s go!”, “Easy!”, “Oops!”
  - Rusty: “Fine.”, “Typical.”, “Really?”
  - Nia: “Okay okay okay.”, “We’re fine.”, “Nope!”
  - Rex: “Too easy.”, “Watch this.”, “Rude.”
  - June: “Careful.”, “Nice one.”, “You okay?”
  - Pixel: “Bzzt.”, “Again!”, “404.”
- Keep the text short; it is part of the character.

---

## 4. Character creator

### 4.1 Flow

1. Launch the creator from the main menu or pause menu.
2. Left: live preview on a small stage.
3. Right: categories (Body, Hair, Outfit, Accessory, Face, Personality, Palette).
4. Preview actions: Idle, Walk, Punch, Rotate.
5. Randomize, reset, save.
6. Character code: 8 bytes, shown as a short string.
7. The character is saved and used by every game.

### 4.2 UI requirements

- Keyboard, gamepad, and touch.
- Large hit targets; no tiny arrows.
- A “surprise me” button that produces good combinations, not noise.
- A “lineup” view showing 6 saved characters.
- A “test drive” button that drops the character into a tiny playground.
- No confirm dialog for every change; live preview.
- The creator must be fun on its own; it is part of the product.

### 4.3 Character code

- Store: skin, hair style, hair colour, outfit, outfit colour, accessory,
  expression, personality, palette.
- 8 bytes is enough; encode as base32 or hex.
- The code does not contain art, only indices. It is safe to share.
- Save to localStorage (web) or a small file (native).
- Version the format; migrate old codes.

---

## 5. Technical spec

### 5.1 Atlases

| Atlas | Size | Format | Notes |
|---|---|---|---|
| Base body | 256×512 | 4-bit indexed | 193 frames, trimmed/packed |
| Hair | 128×128 | 4-bit | 8 styles × 5 directions |
| Outfits | 256×128 | 4-bit | 8 outfits × 5 directions |
| Accessories | 128×128 | 4-bit | 8 × 5 directions |
| Expressions | 64×64 | 4-bit | 8 × 5 directions |
| Palette | 16×1 | RGBA | 16 colours |

Sizes are targets; pack tightly and measure.

### 5.2 Rendering

- Low-res framebuffer (480×270 or 320×180), integer scale.
- Nearest-neighbour sampling.
- 1px outline; soft shadow ellipse; no anti-aliasing.
- Palette shader: indexed texture + 16-colour palette texture.
- Mirror via negative UV or flipped draw; no duplicate right-side art.
- Draw order: shadow → base → outfit → hair → accessory → expression → FX.
- Squash/stretch and lean are draw transforms; no new frames.
- Secondary motion: hair/accessory offset by 1–2 px with a short lag.
- Blink: expression overlay every 3–5 seconds.
- Hit-stop: freeze 2–4 ticks on punch impact.
- Screen shake: 1–3 px, 2–6 ticks.
- Particles: dust, sparks, stars, sweat; shared FX atlas.

### 5.3 Attachment points

Per direction and frame, store:

- `head_x, head_y` — hair/hat/expression anchor.
- `chest_x, chest_y` — outfit anchor.
- `hand_x, hand_y` — weapon/tool anchor.
- `feet_x, feet_y` — shadow/ground anchor.
- `body_offset_x, body_offset_y` — jump/fall offset from the 48×48 cell.

Metadata: ~8 bytes per frame for base; overlays can share the base anchors.
193 × 8 = 1.5 KB. Fine.

### 5.4 Animation state machine

States: Idle, Walk, Run, Jump, Punch, Hit, Interact, Rotate.

Rules:

- Idle ↔ Walk ↔ Run based on speed.
- Jump from ground; fall/land.
- Punch/Interact/Rotate are one-shots; return to locomotion.
- Hit interrupts; can chain to death.
- Direction quantized to 8; choose source row + mirror.
- Crossfade 50–100 ms between locomotion states.
- Personality modifies timings and draw transforms.
- Game kits can override speeds, but not the core state machine.

### 5.5 Frame timing at 60 Hz

| Source | Ticks |
|---|---:|
| 100 ms | 6 |
| 50 ms | 3 |
| 25 ms | 2 (or 1 for snap) |
| 200 ms | 12 |

Punch: 6,6,12,3,6,6,6 ticks. Hit: 6,6,3,1–3,1–3,1–3,3–6 ticks.
Tune by feel; the source timing is a guide.

### 5.6 Memory

- Base 4-bit atlas: 64 KB raw; uploaded as 8-bit indexed: 128 KB VRAM.
- Overlays: ~40–80 KB raw; 80–160 KB VRAM.
- Palette: 64 B.
- Metadata: ~4 KB.
- Code: 10–15 KB.
- Total runtime: ~300–400 KB RAM/VRAM; negligible on desktop and fine on mobile.

### 5.7 Build pipeline

1. Read the Eris PNG sheets from a local, gitignored folder.
2. Trim each frame to its alpha bbox; keep offsets.
3. Quantize to 4-bit; pack into atlases.
4. Generate metadata: action, direction, frame, duration, atlas rect, offsets,
   anchors.
5. Pack overlays (hair, outfits, accessories, expressions) separately.
6. Generate palettes and a default character.
7. Compress with RLE/LZMA; measure.
8. Write a C/JS/WASM-friendly blob + header.
9. A viewer plays all actions/directions and all customization options.

---

## 6. Budget

| Item | Raw 4-bit | Packed |
|---|---:|---:|
| Base body | 64 KB | 17 KB |
| Hair (8) | 10–20 KB | 5–10 KB |
| Outfits (8) | 20–40 KB | 10–20 KB |
| Accessories (8) | 5 KB | 2–3 KB |
| Expressions (8) | 2.5 KB | 1–2 KB |
| Region masks (optional) | 20–40 KB | 10–20 KB |
| Palettes + code | < 2 KB | < 2 KB |
| Creator UI + code | 10–15 KB | 10–15 KB |
| **Total** | **~110–190 KB** | **~55–90 KB** |

The character is **6–9%** of a 1 MB budget when packed. That is the right
range for the signature feature. If it grows past 15%, cut options or drop the
region masks.

---

## 7. Art quality bar

A character “looks good” when:

- The silhouette reads at 1×, 2×, and 3×.
- The outline is clean; no stray pixels.
- The palette is cohesive; no muddy colours.
- The face is expressive; eyes and mouth read at 16×32.
- Hair and outfit silhouettes are distinct, not just recolours.
- The idle has personality; it is not a static frame.
- Walk/run have weight; punch has impact; hit has reaction.
- Secondary motion (hair, scarf, accessory) adds life.
- The character reads on a busy background.
- A lineup of 12 variants looks like a cast, not clones.

Quality techniques:

- Hand-author 6–8 hair/outfit silhouettes; do not rely on tints.
- Use a 16-colour master palette; 5–7 colours per character.
- Add a signature accessory (scarf, headphones, cap) that moves.
- Blink, fidget, and expression changes.
- Squash/stretch on jump/punch; hit-stop; dust; sparks.
- Preview in all 8 directions and all 8 actions.
- Test at 320×180 and 480×270.

---

## 8. Licence and provenance

Base: **Eris Esra's Character Template 4.2**.

Allowed:

- Use in commercial and non-commercial games.
- Modify for use in your game.
- Credit is appreciated.

Not allowed:

- Resell, reupload, or repackage the template, even modified, as asset packs,
  add-ons, or commissions.
- Claim the template as your own.
- Sell merchandise of the character.

Practical rules:

- Keep the raw pack and packed character atlases out of public repos.
- Embed the atlas in the released game; that is use in a game.
- If the code is public, the build script expects the user to download the
  template locally.
- Credit ErisEsra with a link.
- No merchandise.
- If the art must be public, ask ErisEsra for permission first.

The overlays, masks, palettes, creator UI, and code created for this project are
original work. The base remains Eris's.

---

## 9. Stretch goals

- Region masks for independent base colours without overlays.
- Per-frame outfit overlays for long coats and capes.
- Hats with hair variants (hat + hair combination).
- Pets/companions (a tiny 8×8 sprite that follows).
- Voice beeps with per-personality pitch.
- Dance emotes using Rotate + timing.
- Seasonal outfits and palette packs.
- Character cards/share images (rendered, not stored as assets).
- A “lineup” screen for the player’s saved characters.

---

## 10. Open questions

1. **16×32 or 16×16?** Recommendation: 16×32.
2. **Static overlays or per-frame clothing?** Recommendation: static attachments
   first; per-frame only for a specific outfit.
3. **How many options at launch?** Recommendation: 6 personalities, 6 hair,
   6 outfits, 6 accessories, 8 expressions, 12 palettes.
4. **Personality cosmetic or gameplay?** Recommendation: cosmetic + tiny timing.
5. **Region masks?** Only if the overlay paper doll is not enough.
6. **Public art or private art?** Private until permission; see §8.
7. **Commission a custom base?** Consider if the licence blocks the release
   plan or if the art style needs to be fully owned.
8. **Name and voice?** Decide before the creator UI is final.


---

## 11. Prototype 01 results

Built and runnable: [prototype/README.md](prototype/README.md).

- Importer/packer: **193 frames** → **256×512 atlas**, 15,112-byte PNG,
  per-frame offsets and durations.
- **3 personalities** (Sunny, Rusty, Nia), **3 hairstyles**, **3 outfits**,
  **4 faces**, **8 actions**, **8 directions**.
- **Prototype payload: 30,385 bytes** — base 15,112 · overlays 3,581 ·
  JSON metadata 11,692. The final binary format will be much smaller.
- What works: the paper-doll reads; 2×2 eye whites + pupils make the faces
  legible; palette + static attachments are enough to sell three personalities;
  the 2×/3× lineup is useful for judging silhouettes.
- What needs work: side/back faces are approximate; hoodies/overalls can read as
  tunics; static attachments do not deform with long coats; the base grey is
  treated as skin shadow, so tee/hoodie legs read as bare; JSON metadata is
  larger than the shipping format; only 3/3/3/4 options are in.
- Next: 6 personalities and 6 of each look, independent colour variants, region
  masks or per-frame overlays where needed, then the C/WASM actor port.
