# Wallpaper assets

Add any PNG or RGB565 image under the repository's assets directory. The build recursively discovers these files and copies them to the release's .ambient/wallpapers directory and generates matching RGB565 files during the build. Use unique, descriptive filenames such as Hoi An.png; the picker displays the filename without its extension.

At launch and on opening the picker Ambient imports PNG files to matching RGB565 caches if one does not already exist. New landscape artwork is 375 x 320; RGB565 is little-endian and 240,000 bytes. Existing legacy numeric filenames 0–6 and custom.rgb565 retain their 320 x 375 portrait interpretation. Do not add generated caches unless you intend to ship preconverted artwork. The original PNG is preserved.

PNG limits: 8 MiB, 2 million pixels, 4096 pixels per dimension. The picker supports 128 distinct wallpapers. Existing numeric IDs remain compatible with saved selections and legacy Auto effects; no catalog update is required.
