#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate original Q2 Ambient moon-and-ripple icons."""
from pathlib import Path
from PIL import Image, ImageDraw
import sys
out = Path(sys.argv[1] if len(sys.argv)>1 else ".")
out.mkdir(parents=True, exist_ok=True)
S = 8
def render(size, pane):
    n = size*S
    im = Image.new("RGBA", (n,n), (255,255,255,0))
    d = ImageDraw.Draw(im)
    def box(*v):
        return tuple(round(x*n) for x in v)
    if not pane:
        d.rounded_rectangle((0,0,n-1,n-1),radius=round(.22*n),fill=(49,48,91,255))
    white=(255,255,255,255)
    clear=(255,255,255,0) if pane else (49,48,91,255)
    d.ellipse(box(.31,.14,.70,.53),fill=white)
    d.ellipse(box(.46,.09,.76,.39),fill=clear)
    for y,w in ((.63,.68),(.74,.49),(.84,.30)):
        d.rounded_rectangle(box(.5-w/2,y,.5+w/2,y+.047),radius=round(.023*n),fill=white)
    return im.resize((size,size),Image.Resampling.LANCZOS)
for name,size,pane in (("icon.png",52,False),("icon-40.png",40,False),("pane.png",96,True)):
    render(size,pane).save(out/name,optimize=True)
