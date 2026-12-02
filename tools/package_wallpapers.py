#!/usr/bin/env python3
"""Stage source artwork and generate missing RGB565 wallpapers."""
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SUFFIXES = {".png", ".rgb565"}
BUILTINS = "built-in-wallpapers.txt"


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


def png_rgb565(source):
    from PIL import Image

    stem = source.stem
    portrait = stem.casefold() == "custom" or (
        stem.isascii() and stem.isdecimal() and len(stem) <= 5 and int(stem) <= 6
    )
    width, height = (320, 375) if portrait else (375, 320)
    if source.stat().st_size > 8 * 1024 * 1024:
        raise ValueError(f"PNG exceeds the device file-size limit: {source}")
    with Image.open(source) as image:
        sw, sh = image.size
        if image.format != "PNG" or sw > 4096 or sh > 4096 or sw * sh > 2000000:
            raise ValueError(f"Unsupported wallpaper PNG: {source}")
        image = image.convert("RGBA")

    crop_w, crop_h = sw, sh
    if sw * height > sh * width:
        crop_w = max(1, sh * width // height)
    else:
        crop_h = max(1, sw * height // width)
    left, top = (sw - crop_w) // 2, (sh - crop_h) // 2
    pixels = image.load()
    result = bytearray()
    for y in range(height):
        sy = top + y * crop_h // height
        for x in range(width):
            r, g, b, a = pixels[left + x * crop_w // width, sy]
            r, g, b = r * a // 255, g * a // 255, b * a // 255
            result.extend(struct.pack("<H", ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)))
    return result


def generated_assets(files):
    provided = {name.casefold() for name in files}
    return {
        source.stem + ".rgb565": source for source in files.values()
        if source.suffix.lower() == ".png" and (source.stem + ".rgb565").casefold() not in provided
    }


def builtin_index(files, generated):
    return "".join(
        name + "\n" for name in sorted(set(files) | set(generated))
        if Path(name).suffix.lower() == ".rgb565"
    )


def stage(dest):
    files = discover_assets()
    generated = generated_assets(files)
    dest.mkdir(parents=True, exist_ok=True)
    # This directory is generated build output, never the user's SD card.
    for path in dest.iterdir():
        if path.is_file() and (path.suffix.lower() in SUFFIXES or path.name in (BUILTINS, "world-names.txt")):
            path.unlink()
    for name, source in files.items():
        shutil.copyfile(source, dest / name)
    for name, source in generated.items():
        (dest / name).write_bytes(png_rgb565(source))
    (dest / BUILTINS).write_text(builtin_index(files, generated), encoding="utf-8", newline="\n")
    print(f"Staged {len(files)} source assets and generated {len(generated)} RGB565 wallpapers")


if __name__ == "__main__":
    stage(Path(sys.argv[1]))
