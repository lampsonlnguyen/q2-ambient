#!/usr/bin/env python3
"""Convert the retained original landscape artwork, with stable file IDs."""
import struct
import sys
from pathlib import Path
from PIL import Image, ImageDraw

WORLD_IDS = (37, 38, 39, 40, 41, 42)
WORLD_NAMES = ["SIGIRIYA SRI LANKA","NEW YORK USA","COZY SNOWY CABIN","HUANGSHAN CHINA","VIETNAM BEACH","SAKURA JAPAN"]

def main():
    dest = Path(sys.argv[1])
    dest.mkdir(parents=True, exist_ok=True)
    preview = Path(sys.argv[2]) if len(sys.argv) > 2 else None
    source = Path(__file__).resolve().parents[1] / "assets/world-wallpapers"
    names = (source / "names.txt").read_text(encoding="ascii").splitlines()
    assert names == WORLD_NAMES, "Unexpected landscape catalog"
    assert {p.name for p in source.glob("*.png")} == {f"{i}.png" for i in WORLD_IDS}
    # Remove stale generated assets from an older build without touching user artwork.
    for p in dest.glob("*.rgb565"):
        if p.stem.isdecimal() and int(p.stem) not in (*range(6), *WORLD_IDS):
            p.unlink()
    if preview:
        preview.mkdir(parents=True, exist_ok=True)
        sheet = Image.new("RGB", (2*188, ((len(WORLD_IDS)+1)//2)*180), (20,24,34))
        draw = ImageDraw.Draw(sheet)
    (dest / "world-names.txt").write_text("\n".join(names)+"\n", encoding="ascii")
    for index, (i, name) in enumerate(zip(WORLD_IDS, names)):
        with Image.open(source / f"{i}.png") as art:
            assert art.size == (375,320), f"Invalid source dimensions: {i}"
            im = art.convert("RGB")
        data = bytearray()
        for r,g,b in im.getdata():
            data.extend(struct.pack("<H", ((r>>3)<<11)|((g>>2)<<5)|(b>>3)))
        (dest / f"{i}.rgb565").write_bytes(data)
        if preview:
            im.save(preview / f"{i}.png")
            x,y = index%2*188,index//2*180
            sheet.paste(im.resize((188,160), Image.Resampling.NEAREST),(x,y))
            draw.text((x+4,y+163),name,fill="white")
    if preview:
        sheet.save(preview / "world-contact-sheet.png")

if __name__ == "__main__":
    main()
