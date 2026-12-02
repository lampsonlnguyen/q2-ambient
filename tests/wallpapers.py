#!/usr/bin/env python3
"""Walk every built-in wallpaper through the actual SDL picker and compare pixels."""
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
IDS=list(range(6))+[37,38,39,40,41,42]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    shutil.copytree(ROOT/"build/host/wallpapers",d/"wallpapers")
    custom=d/"wallpapers/custom.rgb565"
    if custom.exists(): custom.unlink()
    script=d/"walk.txt"
    # V7: Menu button at x=262..324; Wallpaper is row 2 after Quick Controls.
    lines=["0 t d 290 30","100 t d 180 108"]
    for j,i in enumerate(IDS):
        t=200+j*200
        if j: lines.append(f"{t} k d 223")
        lines.append(f"{t+100} shot wall_{i}")
    lines.append(f"{200+len(IDS)*200} k d 218")
    script.write_text("\n".join(lines)+"\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    seen=set()
    for i in IDS:
        raw=(d/f"wallpapers/{i}.rgb565").read_bytes()
        assert len(raw)==240000,i
        im=Image.open(d/f"frames/wall_{i}.ppm").convert("RGB")
        assert im.size==(375,320)
        # Compare a large untouched center area to the expected RGB565 source.
        # Top and footer overlays are excluded; host replay does not run audio.
        count=0
        for y in range(60,250,7):
            for x in range(40,335,7):
                index=y*375+x if i>=7 else ((375-320*320//375)//2+y*(320*320//375)//320)*320+x*320//375
                v=struct.unpack_from("<H",raw,2*index)[0]
                rgb=((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
                assert im.getpixel((x,y))==rgb,(i,x,y,im.getpixel((x,y)),rgb)
                count+=1
        assert count>1000
        fingerprint=im.crop((40,60,335,250)).tobytes()
        assert fingerprint not in seen,("duplicate rendered wallpaper",i)
        seen.add(fingerprint)
    assert (d/"wallpaper.txt").read_text().split()[0]=="42"
print("All 12 built-in wallpapers rendered through actual picker and persisted")
