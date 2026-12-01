# Wallpaper assets

Six built-in landscapes are included as editable PNG originals (0.png through 5.png) and Q2-ready RGB565 files (0.rgb565 through 5.rgb565).

- Runtime format: 320 x 375 pixels, little-endian RGB565.
- Runtime size: exactly 240,000 bytes per wallpaper.
- The Makefile automatically copies all `.rgb565` files into `.ambient/wallpapers/` in the install package.
- Keep the PNG files as editable source artwork; regenerate RGB565 files with `tools/wallpaper.py` when artwork changes.

Users can replace numbered wallpapers on the SD card at `.ambient/wallpapers/0.rgb565` through `5.rgb565`, or add `custom.rgb565` for the CUSTOM slot.
## World collection

IDs 7–36 are generated at build time by `tools/world_wallpapers.py` as native logical 375×320 little-endian RGB565, with optional PNG previews. ID 6 stays reserved for the legacy custom slot. The generator is the editable source for these original illustrations. No external images are used.

## Detailed world artwork source packs

An optional `assets/world-wallpapers/` directory containing exactly `7.png` through `36.png` (375×320 RGB) and a 30-line ASCII `names.txt` overrides the procedural world artwork. Source images are converted during the normal build to little-endian RGB565. All 30 names are included as `world-names.txt` and read by the picker; the first six classic assets are unchanged. The custom slot remains separate. If the optional source pack is absent, the original procedural world collection is used. No external artwork is fetched during builds.

To install a supplied detailed source pack, unzip it into the repository root, run `make clean && make`, and run `make host && python3 tests/wallpapers.py`. Commit the source directory to ensure future CI releases include the detailed artwork. To install a runtime wallpaper-only pack, extract it into the SD card root, merging `.ambient/wallpapers/`; updated firmware card-app code is required for the new names to appear.
