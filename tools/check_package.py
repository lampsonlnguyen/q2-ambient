#!/usr/bin/env python3
import io
import sys
import zipfile
from PIL import Image
from package_wallpapers import BUILTINS, PRESET_WALLPAPERS, builtin_index, discover_assets, generated_assets, png_rgb565, preset_wallpaper_index
with zipfile.ZipFile(sys.argv[1]) as z:
    names=set(z.namelist())
    required={".ambient/"+n for n in ("q2-ambient","q2app","LICENSE.txt","CREDITS.md","icon.png","icon-40.png","pane.png")}
    assert not any(n.startswith(".ambient/lang/") for n in names), "App-local language files must not be shipped"
    assets=discover_assets()
    prefix=".ambient/wallpapers/"
    generated=generated_assets(assets)
    expected=set(assets) | set(generated) | {BUILTINS, PRESET_WALLPAPERS}
    required |= {prefix+n for n in expected}
    nature_names=('thunder','rain','creek','waterfall','birds','wind','chimes','bells')
    required |= {'.ambient/nature/'+name+'.wav' for name in nature_names}
    assert required <= names, required-names
    import wave
    for name in nature_names:
        with wave.open(io.BytesIO(z.read('.ambient/nature/'+name+'.wav')),'rb') as f:
            assert f.getnchannels()==1 and f.getsampwidth()==2 and f.getframerate()==22050
            assert 22050<=f.getnframes()<=264600
    assert {n for n in names if n.startswith(prefix) and not n.endswith("/")} == {prefix+n for n in expected}
    assert z.read(prefix+BUILTINS).decode("utf-8")==builtin_index(assets, generated)
    assert z.read(prefix+PRESET_WALLPAPERS).decode("utf-8")==preset_wallpaper_index(assets, generated)
    for name,source in generated.items():
        assert z.read(prefix+name)==png_rgb565(source), f"Incorrect generated RGB565: {name}"
    for name,source in assets.items():
        data=z.read(prefix+name)
        assert data==source.read_bytes(), f"Asset modified in package: {name}"
        if source.suffix.lower()==".rgb565":
            assert len(data)==240000, f"Invalid RGB565 length: {name}"
        else:
            assert len(data)<=8*1024*1024, f"PNG too large: {name}"
            with Image.open(io.BytesIO(data)) as im:
                assert im.format=="PNG"
                w,h=im.size
                assert 0<w<=4096 and 0<h<=4096 and w*h<=2000000, name
                im.verify()
    manifest=z.read(".ambient/q2app").decode().splitlines()
    assert {"game=1","audio=1","row=library"} <= set(manifest)
    assert z.getinfo(".ambient/q2-ambient").external_attr >> 16 & 0o111
    for name,size in (("icon.png",52),("icon-40.png",40),("pane.png",96)):
        im=Image.open(io.BytesIO(z.read(".ambient/"+name)))
        assert im.mode=="RGBA" and im.size==(size,size)
        assert im.getchannel("A").getextrema()==(0,255)
        if name=="pane.png":
            assert all(p[:3]==(255,255,255) for p in im.getdata() if p[3])
print("Q2 package and discovered wallpaper assets verified")
