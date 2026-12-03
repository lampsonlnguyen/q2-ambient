#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Generate Q2 Ambient's Zen enso and stacked-stone icons."""
from pathlib import Path
from PIL import Image, ImageDraw
import math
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
        d.rounded_rectangle((0,0,n-1,n-1), radius=round(.22*n),
                            fill=(49,48,91,255))
    ink = (255,255,255,255)
    # Open enso: tapered brush silhouette, without fine texture that
    # disappears at 40 px. The opening is near the upper right.
    outer, inner = [], []
    for i in range(241):
        t = i/240
        angle = math.radians(-48+338*t)
        thickness = .018+.067*math.sin(math.pi*t)**.75
        thickness *= .9+.1*math.cos(angle-.7)
        radius = .365
        for points, r in ((outer,radius+thickness/2),
                          (inner,radius-thickness/2)):
            points.append((round(n*(.5+r*math.cos(angle))),
                           round(n*(.5+r*math.sin(angle)))))
    d.polygon(outer+inner[::-1], fill=ink)
    # Four smooth, separated stones. Large gaps preserve the silhouette
    # at the small list-icon size.
    for bounds in ((.425,.30,.575,.395),(.37,.415,.63,.51),
                   (.32,.53,.68,.64),(.265,.66,.735,.78)):
        d.ellipse(box(*bounds),fill=ink)
    return im.resize((size,size),Image.Resampling.LANCZOS)

for name,size,pane in (("icon.png",52,False),("icon-40.png",40,False),
                       ("pane.png",96,True)):
    render(size,pane).save(out/name,optimize=True)
