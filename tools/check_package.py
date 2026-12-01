#!/usr/bin/env python3
import io
import sys
import zipfile
from PIL import Image
with zipfile.ZipFile(sys.argv[1]) as z:
    names=set(z.namelist())
    required={".ambient/"+n for n in ("q2-ambient","q2app","LICENSE.txt","CREDITS.md","icon.png","icon-40.png","pane.png")}
    required |= {f".ambient/wallpapers/{i}.rgb565" for i in list(range(6))+[37,38,39,40,41,42]}
    required.add(".ambient/wallpapers/world-names.txt")
    assert required <= names, required-names
    assert {n for n in names if n.startswith('.ambient/wallpapers/') and n.endswith('.rgb565')}=={f'.ambient/wallpapers/{i}.rgb565' for i in list(range(6))+[37,38,39,40,41,42]}
    titles=z.read(".ambient/wallpapers/world-names.txt").decode("ascii").splitlines()
    assert titles==["SIGIRIYA SRI LANKA","NEW YORK USA","COZY SNOWY CABIN","HUANGSHAN CHINA","VIETNAM BEACH","SAKURA JAPAN"]
    assert all(0<len(n)<=31 and all(c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -&" for c in n) for n in titles)
    manifest=z.read(".ambient/q2app").decode().splitlines()
    assert {"game=1","audio=1","row=library"} <= set(manifest)
    assert z.getinfo(".ambient/q2-ambient").external_attr >> 16 & 0o111
    for name,size in (("icon.png",52),("icon-40.png",40),("pane.png",96)):
        im=Image.open(io.BytesIO(z.read(".ambient/"+name)))
        assert im.mode=="RGBA" and im.size==(size,size)
        assert im.getchannel("A").getextrema()==(0,255)
        if name=="pane.png":
            assert all(p[:3]==(255,255,255) for p in im.getdata() if p[3])
    seen=set()
    for i in list(range(6))+[37,38,39,40,41,42]:
        data=z.read(f".ambient/wallpapers/{i}.rgb565")
        assert len(data)==320*375*2, f"wallpaper {i}: unexpected size {len(data)}"
        assert data not in seen, f"duplicate wallpaper {i}"
        seen.add(data)
print("Q2 package and 12 RGB565 wallpapers verified")
