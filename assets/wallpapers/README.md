# Q2 Ambient wallpaper assets

Ambient bundles one wallpaper per factory preset. Keep those nine source PNGs directly in this folder. Additional artwork belongs in the separate [Q2 Wallpapers library](https://github.com/lampsonlnguyen/q2-wallpapers) so users can download it separately. Use unique, descriptive names like `Hoi An.png`. The picker shows the filename without its extension.

## Factory preset themes

[wallpaper-themes.json](wallpaper-themes.json) records each theme's factory preset, default wallpaper, four-color palette in hex, and member filenames. For example, **Summer** is the artwork theme for the **Auto Mix** audio preset, which uses `Dusk Lake.png` by default.

The build validates theme membership and packages preset defaults as `preset-wallpapers.tsv`. To replace a preset wallpaper, update both `default_wallpaper` and its single entry in `wallpapers`, then rebuild and install the package. The app uses that default for the preset preview and when applying the preset. If the packaged setting or artwork is missing, the app falls back to [the built-in defaults](../../src/factory.h). The palette values describe the artwork, and the picker shows one combined list.

## Building and importing

- Use **375 × 320 PNGs** for new Q2 artwork. `make` packages the source PNGs and generates matching little-endian RGB565 files when a preconverted file is absent. Each RGB565 file is 240,000 bytes.
- To import a PNG on the device, copy it into `.ambient/wallpapers/` on the SD card. The app creates a matching RGB565 cache at startup or when the picker opens. It keeps the original PNG and any existing RGB565 file. Delete the old cache when replacing an imported PNG.
- PNGs can be up to 8 MiB, 2 million pixels total, and 4096 pixels on either side. The picker supports up to 128 distinct wallpapers.
- Legacy numeric filenames `0` through `6` and `custom.rgb565` use the original 320 × 375 portrait layout.

### Full-color rendering

Ambient loads the original PNG when available, retaining 8 bits per RGB channel in its 32-bit canvas. JPG/JPEG files in the local wallpaper folder and PNG/JPG/JPEG files at the SD card's `lockscreenimage/` root are also selectable. System originals are read-only. Existing RGB565 packs and cache identities remain supported; raw-only artwork cannot recover lost color precision. Only the selected full-size wallpaper is decoded at a time.
