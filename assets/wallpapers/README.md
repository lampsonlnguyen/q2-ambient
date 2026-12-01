# Wallpaper assets

Six built-in landscapes are included as editable PNG originals (0.png through 5.png) and Q2-ready RGB565 files (0.rgb565 through 5.rgb565).

- Runtime format: 320 x 375 pixels, little-endian RGB565.
- Runtime size: exactly 240,000 bytes per wallpaper.
- The Makefile automatically copies all `.rgb565` files into `.ambient/wallpapers/` in the install package.
- Keep the PNG files as editable source artwork; regenerate RGB565 files with `tools/wallpaper.py` when artwork changes.

Users can replace numbered wallpapers on the SD card at `.ambient/wallpapers/0.rgb565` through `5.rgb565`, or add `custom.rgb565` for the CUSTOM slot.
## World collection

IDs 7–36 are generated at build time by `tools/world_wallpapers.py` as native logical 375×320 little-endian RGB565, with optional PNG previews. ID 6 stays reserved for the legacy custom slot. The generator is the editable source for these original illustrations. No external images are used.
