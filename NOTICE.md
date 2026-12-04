# Notice and provenance

## Character base

**Eris Esra's Character Template 4.2** — https://www.erisesra.com/socials

The original Read Me grants:

- Use in **commercial and non-commercial games**
- Modification for use in your game
- Credit is appreciated, not required

It does **not** grant:

- Reselling, reuploading, or repackaging the templates, even modified, as asset
  packs, add-ons, or commissions
- Claiming the original template as your own
- Selling merchandise of the character

Practical rules for this project:

- Keep the raw template and packed character atlases **out of public repos**.
- The released game may embed the atlas; that is use in a game.
- If the code is public, the build script should expect the user to download the
  template locally.
- Credit **ErisEsra** with a link in the game and README.
- No merchandise.
- If the art must be in a public repo, ask ErisEsra for permission first.

## Original work

The 1MB Arcade plan, the 100-game catalogue, the character system, the overlays,
the masks, the importer/packer, and the creator UI are original work for this
project. The base character remains Eris's work.

## Third-party tools

- 8x8 bitmap font: font8x8 by Daniel Hepper, based on IBM VGA, public domain.
- All sound effects are generated procedurally at runtime; no samples or audio
  files are shipped.
- Python + Pillow for the asset pipeline.
- Chromium for headless preview screenshots.
- The final game will reuse size-discipline lessons from *Out on Parole*
  (raylib, LZMA, procedural textures), but this project is not a fork of it.

The 100-game build, the Linux binary and the Windows executable are published
in this repository. Raw Eris template files and packed atlases remain untracked;
the character prototype expects `ERIS_DIR` to point at a local copy of the
template. No Eris art is redistributed here.
