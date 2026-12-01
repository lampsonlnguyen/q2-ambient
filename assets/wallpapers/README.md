# Wallpaper assets

Eleven built-in wallpapers remain: six classic RGB565 files (IDs 0–5) and five detailed landscape PNGs (IDs 37–41). ID 6 is reserved for optional custom artwork. The classic and custom layout is 320×375; the four detailed landscapes use logical landscape 375×320. All runtime files are little-endian RGB565, 240,000 bytes.

The original source files for IDs 37–41 are in `assets/world-wallpapers/`. The normal build converts them without resizing and packages matching names. IDs are stable: the picker uses a dense index mapped to the actual file ID, so retained saved selections continue to work and unavailable selections fall back to Dusk Lake. Removed artwork is not loaded, rotated or browsed. Future additions must update the catalog mapping, source manifest, build and validation lists together.
