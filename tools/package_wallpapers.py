#!/usr/bin/env python3
"""Stage all PNG/RGB565 wallpaper assets, unchanged, from the assets tree."""
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUFFIXES = {".png", ".rgb565"}


def discover_assets(root=ROOT / "assets"):
    result = {}
    folded = set()
    stems = set()
    for path in sorted(root.rglob("*")):
        if path.suffix.lower() not in SUFFIXES or not path.is_file():
            continue
        if path.is_symlink():
            raise ValueError(f"Wallpaper symlink is not supported: {path}")
        name = path.name
        if (name.startswith(".") or len(name.encode("utf-8")) > 180
                or any(ord(c) < 32 or ord(c) == 127 for c in name)
                or any(c in '<>:"/\\|?*' for c in name)
                or not path.stem):
            raise ValueError(f"Invalid wallpaper filename: {path}")
        key = name.casefold()
        if key in folded:
            raise ValueError(f"Duplicate wallpaper filename: {name}")
        folded.add(key)
        stems.add(path.stem.casefold())
        result[name] = path
    if len(stems) > 128:
        raise ValueError("At most 128 distinct wallpaper names fit the catalog")
    return result


def stage(dest):
    files = discover_assets()
    dest.mkdir(parents=True, exist_ok=True)
    # This directory is generated build output, never the user's SD card.
    for path in dest.iterdir():
        if path.is_file() and (path.suffix.lower() in SUFFIXES or path.name == "world-names.txt"):
            path.unlink()
    for name, source in files.items():
        shutil.copyfile(source, dest / name)
    print(f"Staged {len(files)} PNG/RGB565 assets")


if __name__ == "__main__":
    stage(Path(sys.argv[1]))
