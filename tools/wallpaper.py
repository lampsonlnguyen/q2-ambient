#!/usr/bin/env python3
"""Convert a user image to Q2 Ambient's 320x375 little-endian RGB565."""
import argparse
from pathlib import Path
from PIL import Image, ImageOps
import struct
p=argparse.ArgumentParser()
p.add_argument("image")
p.add_argument("output")
p.add_argument("--center",type=float,default=.5)
a=p.parse_args()
if not 0<=a.center<=1: p.error("center must be between 0 and 1")
with Image.open(a.image) as im:
    im=ImageOps.fit(im.convert("RGB"),(320,375),method=Image.Resampling.LANCZOS,centering=(a.center,.5))
    out=Path(a.output)
    out.parent.mkdir(parents=True,exist_ok=True)
    out.write_bytes(b"".join(struct.pack("<H",((r>>3)<<11)|((g>>2)<<5)|(b>>3)) for r,g,b in im.getdata()))
