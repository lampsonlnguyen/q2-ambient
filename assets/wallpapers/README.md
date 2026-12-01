# Wallpaper assets

Ambient includes 40 built-in wallpapers: six classic RGB565 assets (IDs 0–5) and 34 original landscape PNGs (IDs 7–40) in `assets/world-wallpapers/`. ID 6 is reserved for the optional custom image.

The original six use the legacy portrait source layout (320×375); the detailed world artwork uses logical landscape 375×320. All runtime files are little-endian RGB565, exactly 240,000 bytes. The build converts the 34 PNGs, includes the matching `world-names.txt` manifest, and refuses incomplete source sets. No external artwork is downloaded. Legacy duplicate world RGB565 files in `assets/wallpapers/` are ignored by the build.

IDs 37–40: Sigiriya, New York, Cozy Snowy Cabin, Huangshan. Existing IDs 0–36 are unchanged.

Run `make host && python3 tests/wallpapers.py` to verify every image through the actual picker. Run `make` to build and validate the installation ZIP.
