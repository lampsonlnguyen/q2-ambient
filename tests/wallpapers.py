#!/usr/bin/env python3
"""Verify discovery and pixel rendering of every packaged wallpaper."""
import shutil
import struct
import subprocess
import tempfile
from pathlib import Path
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]

def legacy_id(stem):
    if stem.lower()=="custom":
        return 6
    if stem.isascii() and stem.isdecimal() and len(stem)<=5:
        return int(stem)
    return -1

def raw_order(path):
    i=legacy_id(path.stem)
    return (i if i>=0 else 100000,path.name)

with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    shutil.copytree(ROOT/"build/host/wallpapers",d/"wallpapers")
    w=d/"wallpapers"
    expected={p.name:p.read_bytes() for p in w.iterdir() if p.suffix.lower()==".rgb565"}
    for p in w.iterdir():
        if p.suffix.lower()!=".png":
            continue
        name=p.stem+".rgb565"
        if name in expected:
            continue
        dw,dh=(320,375) if 0<=legacy_id(p.stem)<=6 else (375,320)
        with Image.open(p) as source:
            im=source.convert("RGBA")
        sw,sh=im.size
        cw,ch=sw,sh
        if sw*dh>sh*dw:
            cw=max(1,sh*dw//dh)
        else:
            ch=max(1,sw*dh//dw)
        ox,oy=(sw-cw)//2,(sh-ch)//2
        data=bytearray()
        for y in range(dh):
            for x in range(dw):
                r,g,b,a=im.getpixel((ox+x*cw//dw,oy+y*ch//dh))
                r,g,b=r*a//255,g*a//255,b*a//255
                data.extend(struct.pack("<H",((r>>3)<<11)|((g>>2)<<5)|(b>>3)))
        expected[name]=bytes(data)
    paths=sorted((w/n for n in expected),key=raw_order)
    script=d/"walk.txt"
    lines=["0 k d 170","20 k u 170","100 t d 180 150"]
    for j,p in enumerate(paths):
        t=200+j*200
        if j: lines.append(f"{t} k d 223")
        lines.append(f"{t+100} shot wall_{j}")
    lines.append(f"{200+len(paths)*200} k d 218")
    script.write_text("\n".join(lines)+"\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert {p.name for p in w.iterdir() if p.suffix.lower()==".rgb565"}==set(expected)
    for j,p in enumerate(paths):
        raw=p.read_bytes()
        assert len(raw)==240000,p
        assert raw==expected[p.name],p
        im=Image.open(d/f"frames/wall_{j}.ppm").convert("RGB")
        assert im.size==(375,320)
        portrait=0<=legacy_id(p.stem)<=6
        source=p.with_suffix(".png")
        if not source.exists(): source=p.with_suffix(".PNG")
        original=None
        if source.exists():
            with Image.open(source) as src: original=src.convert("RGBA")
            dw,dh=(320,375) if portrait else (375,320)
            sw,sh=original.size
            cw,ch=sw,sh
            if sw*dh>sh*dw: cw=max(1,sh*dw//dh)
            else: ch=max(1,sw*dh//dw)
            ox,oy=(sw-cw)//2,(sh-ch)//2
        for y in range(60,250,7):
            for x in range(40,335,7):
                index=((375-320*320//375)//2+y*(320*320//375)//320)*320+x*320//375 if portrait else y*375+x
                v=struct.unpack_from("<H",raw,2*index)[0]
                rgb=((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31)
                if original is not None:
                    iy,ix=divmod(index,dw)
                    r,g,b,a=original.getpixel((ox+ix*cw//dw,oy+iy*ch//dh))
                    rgb=(r*a//255,g*a//255,b*a//255)
                assert im.getpixel((x,y))==rgb,(p.name,x,y,im.getpixel((x,y)),rgb)
    if paths:
        assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/"+paths[-1].name
print("All discovered packaged wallpapers imported, rendered and persisted")

# Discover sparse files, import a PNG, and reject corrupt/short files.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers"
    w.mkdir()
    Image.new("RGB",(750,640),(255,0,0)).save(w/"new scene.png")
    (w/"broken.png").write_bytes(b"not a png")
    (w/"bad.rgb565").write_bytes(b"short")
    (w/"42.rgb565").write_bytes(struct.pack("<H",0x07e0)*120000)
    script=d/"walk.txt"
    script.write_text("0 k d 170\n20 k u 170\n100 t d 180 150\n200 shot first\n300 k d 223\n400 shot second\n500 k d 223\n600 shot end\n700 k d 218\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert (w/"new scene.rgb565").read_bytes()==struct.pack("<H",0xf800)*120000
    assert not (w/"broken.rgb565").exists()
    for name,color in [("first",(0,255,0)),("second",(255,0,0)),("end",(255,0,0))]:
        assert Image.open(d/f"frames/{name}.ppm").convert("RGB").getpixel((187,160))==color,name
    assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/new scene.rgb565"
    # Filename-based selection survives added numeric entries; empty folder is safe.
    (w/"7.rgb565").write_bytes(struct.pack("<H",0x001f)*120000)
    script.write_text("0 k d 170\n20 k u 170\n100 t d 180 150\n200 shot selected\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert Image.open(d/"frames/selected.ppm").convert("RGB").getpixel((187,160))==(255,0,0)
    for p in w.iterdir(): p.unlink()
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
print("Sparse wallpaper discovery, PNG import, invalid files, persistent filename and empty catalog passed")

# Swipe on the clean home screen; release must not advance twice.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers"
    w.mkdir()
    for name,value in [("A",0xf800),("B",0x07e0),("C",0x001f)]:
        (w/(name+".rgb565")).write_bytes(struct.pack("<H",value)*120000)
    script=d/"arrows.txt"
    script.write_text("0 shot first\n100 t d 300 126\n120 t u 70 126\n1120 shot blend\n2200 shot next\n2300 t d 70 126\n2320 t u 300 126\n4400 shot prev\n4500 t d 70 126\n4520 t u 300 126\n6600 shot wrap\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    mid=Image.open(d/"frames/blend.ppm").convert("RGB").getpixel((187,160))
    assert mid==(127,127,0),mid
    for name,color in [("first",(255,0,0)),("next",(0,255,0)),("prev",(255,0,0)),("wrap",(0,0,255))]:
        assert Image.open(d/f"frames/{name}.ppm").convert("RGB").getpixel((187,160))==color,name
    assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/C.rgb565"
print("Main-screen swipes, release handling, wraparound and persistence passed")

# Reopen after changing the wallpaper, playback and animation controls.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers"
    w.mkdir()
    for name,color in [("A",0xf800),("B",0x07e0)]:
        (w/(name+".rgb565")).write_bytes(struct.pack("<H",color)*120000)
    script=d/"session.txt"
    script.write_text("0 t d 300 126\n20 t u 70 126\n100 k d 218\n120 k u 218\n600 k d 222\n700 t d 69 249\n800 w -28\n900 k d 171\n1000 k d 170\n1020 k u 170\n1100 shot saved\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    wall=(d/"wallpaper.txt").read_text()
    state=(d/"state.txt").read_text()
    assert wall.splitlines()[1]=="wallpapers/B.rgb565"
    session=next(line.split() for line in state.splitlines() if line.startswith("SESSION1 "))
    assert session[1]=="0" and session[6]=="0",session
    assert int(wall.splitlines()[0].split()[2])>0,wall
    assert len(wall.splitlines()[2].split())==4,wall
    # A file inserted before the saved wallpaper must not change the selection.
    (w/"0.rgb565").write_bytes(struct.pack("<H",0x001f)*120000)
    script.write_text("0 shot reopened\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert (d/"wallpaper.txt").read_text()==wall
    assert (d/"state.txt").read_text()==state
    assert Image.open(d/"frames/reopened.ppm").convert("RGB").getpixel((187,160))==(0,255,0)
print("Session preferences and wallpaper filename persist across relaunch")

# The first menu row opens factory presets directly, not brightness.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers"
    w.mkdir()
    (w/"Sakura Japan.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    (w/"Aurora Ice.rgb565").write_bytes(struct.pack("<H",0x07e0)*120000)
    script=d/"factory.txt"
    script.write_text("0 k d 170\n20 k u 170\n100 t d 180 55\n200 t d 180 55\n250 shot gallery\n300 t d 180 70\n400 shot applied\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/Sakura Japan.rgb565"

    # Personal slot 2 saves only its own preset and loads from the same slot.
    script.write_text("0 k d 170\n20 k u 170\n100 t d 180 55\n200 t d 180 150\n300 t d 180 82\n400 shot saved\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert (d/"preset2.txt").is_file()
    assert not (d/"preset1.txt").exists()

    # The wallpaper a preset is set to is found whatever the case of its name.
    (w/"preset-wallpapers.tsv").write_text("SPA & MASSAGE\tAurora Ice.rgb565\n")
    script.write_text("0 k d 170\n20 k u 170\n100 t d 180 55\n200 t d 180 55\n300 t d 180 70\n400 shot applied\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/Aurora Ice.rgb565"

    # Saving over a personal preset asks, Cancel first; Return goes back one level at a time.
    def run(*taps):
        lines,t=[],0
        for tap in taps:
            for line in ("k d 170","k u 170") if tap=="return" else ("k d 218","k u 218") if tap=="centre" else ("w -28",) if tap=="wheel" else (tap,):
                t+=200 if tap!="return" else 50
                lines.append(f"{t} {line}")
            t+=500
        script.write_text("\n".join(lines)+"\n")
        subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    def same(x,y):
        return (d/f"frames/{x}.ppm").read_bytes()==(d/f"frames/{y}.ppm").read_bytes()
    slot=["return","centre","wheel","wheel","centre","wheel"]
    (d/"preset2.txt").write_text("old")
    run(*slot,"centre","shot ask","centre","shot cancelled")
    assert not same("ask","cancelled") and (d/"preset2.txt").read_text()=="old"
    run(*slot,"shot before","centre","return","shot after")
    assert same("before","after") and (d/"preset2.txt").read_text()=="old"
    run(*slot,"centre","wheel","centre","shot replaced")
    assert (d/"preset2.txt").read_text()!="old"
    run("shot home","return","shot menu","centre","shot presets","centre","shot factory","return","shot presets2","return","shot menu2","return","shot home2")
    assert same("presets","presets2") and same("menu","menu2") and same("home","home2")
    run("return",*["wheel"]*5,"centre","shot topics","centre","shot topic","return","shot topics2")
    assert same("topics","topics2") and not same("topics","topic")
    assert not same("menu","presets") and not same("presets","factory") and not same("home","menu")

print("Factory gallery and personal slot navigation passed")

# Standalone Wallpapers app installs data-only collections under lockscreenimage/packs.
# Native PNG/JPG lock-screen images are read-only; raw root files and staging are ignored.
with tempfile.TemporaryDirectory() as tmp:
    import os
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    (d/"wallpapers"/"Local.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    shared=d/"lockscreenimage"
    pack=shared/"packs"/"space-1"
    pack.mkdir(parents=True)
    (pack/".pack").write_text("a"*64+"\n")
    (pack/"space-moon.rgb565").write_bytes(struct.pack("<H",0x07e0)*120000)
    (shared/"native.rgb565").write_bytes(struct.pack("<H",0x001f)*120000)
    Image.new("RGB",(375,320),"blue").save(shared/"native.png")
    pending=shared/"packs"/".stage-unfinished"
    pending.mkdir()
    (pending/".pack").write_text("a"*64+"\n")
    (pending/"other.rgb565").write_bytes(struct.pack("<H",0x001f)*120000)
    script=d/"shared.txt"
    script.write_text("0 shot first\n100 t d 300 126\n120 t u 70 126\n2200 shot downloaded\n2300 t d 300 126\n2320 t u 70 126\n4400 shot wrap\n")
    env=dict(os.environ,AMBIENT_MEDIA=str(d))
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True,env=env)
    for name,rgb in [("first",(0,255,0)),("downloaded",(0,0,255)),("wrap",(255,0,0))]:
        assert Image.open(d/f"frames/{name}.ppm").convert("RGB").getpixel((187,160))==rgb,name
    assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/Local.rgb565"
    assert (shared/"native.png").exists()
print("Shared packs and native lock-screen images discovered; staging ignored")

# Shared favorites are stable pack/image IDs and restrict manual browsing.
with tempfile.TemporaryDirectory() as tmp:
    import os
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers";w.mkdir()
    (w/"Local.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    packs=d/"lockscreenimage"/"packs";packs.mkdir(parents=True)
    digest="a"*64
    for pid,value in [("space",0x07e0),("night",0x001f)]:
        pack=packs/(pid+"-1");pack.mkdir()
        (pack/".pack").write_text(digest+"\n"+pid+"\t"+pid+"\t1\t1\t100\t"+digest+"\tpack-"+pid+"-1\n")
        (pack/(pid+"-moon.rgb565")).write_bytes(struct.pack("<H",value)*120000)
    (packs/".favorites.tsv").write_text("space/moon\n")
    (d/"wallpaper.txt").write_text("-1 0 0\nshared/space-1/space-moon.rgb565\n50 50 6 0\nVISUALIZER 0\nFILTER favorites\n")
    script=d/"favorites.txt"
    script.write_text("0 shot first\n100 t d 300 126\n120 t u 70 126\n2200 shot next\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True,env=dict(os.environ,AMBIENT_MEDIA=str(d)))
    for name in ["first","next"]:
        assert Image.open(d/f"frames/{name}.ppm").convert("RGB").getpixel((187,160))==(0,255,0),name
    assert "FILTER favorites" in (d/"wallpaper.txt").read_text()
print("Shared favorites filtering and persistence passed")

# Exact non-RGB565 colors survive PNG and JPEG loading; system files stay untouched.
with tempfile.TemporaryDirectory() as tmp:
    import os
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers";w.mkdir()
    Image.new("RGB",(375,320),(19,73,141)).save(w/"Color.png")
    shared=d/"lockscreenimage";shared.mkdir()
    jpg=shared/"Photo.jpg"
    Image.new("RGB",(375,320),(31,92,157)).save(jpg,quality=100,subsampling=0)
    expected=Image.open(jpg).convert("RGB").getpixel((187,160))
    before=jpg.read_bytes()
    script=d/"color.txt";script.write_text("0 shot first\n100 t d 300 126\n120 t u 70 126\n2200 shot next\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True,env=dict(os.environ,AMBIENT_MEDIA=str(d)))
    for name,rgb in [("first",expected),("next",(19,73,141))]:
        assert Image.open(d/f"frames/{name}.ppm").convert("RGB").getpixel((187,160))==rgb,name
    assert jpg.read_bytes()==before and list(shared.iterdir())==[jpg]
print("Full-color PNG/JPEG and read-only system wallpaper discovery passed")

# Shared RGBA8888 retains exact 8-bit channel values and stable favorite IDs.
with tempfile.TemporaryDirectory() as tmp:
    import os
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    pack=d/"lockscreenimage"/"packs"/"space-2-abc"
    pack.mkdir(parents=True)
    digest="a"*64
    (pack/".pack").write_text(digest+"\nspace\tSpace\t2-abc\t1\t100\t"+digest+"\tpack-space-2-abc\n")
    (pack/"space-moon.rgba8888").write_bytes(bytes([19,123,231,255])*120000)
    (pack.parent/".favorites.tsv").write_text("space/moon\n")
    (d/"wallpaper.txt").write_text("-1 0 0\nshared/space-2-abc/space-moon.rgba8888\n50 50 6 0\nVISUALIZER 0\nFILTER favorites\n")
    script=d/"rgba.txt";script.write_text("0 shot rgba\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True,env=dict(os.environ,AMBIENT_MEDIA=str(d)))
    assert Image.open(d/"frames/rgba.ppm").convert("RGB").getpixel((187,160))==(19,123,231)
    assert "FILTER favorites" in (d/"wallpaper.txt").read_text()
print("Shared RGBA8888 exact channels and favorites passed")

# Old pixel-art settings must not alter original artwork after removal.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp);shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    p=d/"wallpapers"/"Original.rgba8888"
    original=bytes([19,73,141,255])*120000;p.write_bytes(original)
    (d/"wallpaper.txt").write_text("-1 0 0\nwallpapers/Original.rgba8888\n50 50 6 0\nVISUALIZER 0\nFILTER all\nPIXELART 1 4 32 1\n")
    script=d/"original.txt";script.write_text("0 shot original\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert Image.open(d/"frames/original.ppm").convert("RGB").getpixel((187,160))==(19,73,141)
    assert "PIXELART" not in (d/"wallpaper.txt").read_text()
    assert p.read_bytes()==original
print("Legacy pixel-art settings ignored; original artwork preserved")

# A tap on clean artwork opens the same control overlay as Centre.
# A horizontal swipe or a vertical drag must not open it.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    w=d/"wallpapers";w.mkdir()
    (w/"A.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    script=d/"tap.txt"
    script.write_text("0 shot home\n100 t d 180 150\n120 t u 184 152\n200 shot tap\n300 k d 170\n320 k u 170\n400 shot hidden\n500 t d 180 100\n520 t m 180 160\n540 t u 180 100\n600 shot drag\n700 k d 218\n710 shot centre_down\n720 k u 218\n740 shot centre\n1250 shot centre_settled\n1300 k d 218\n1310 shot editing\n1320 k u 218\n1850 shot editing_settled\n1900 k d 218\n1910 shot finished\n1920 k u 218\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    def frame(name):
        return Image.open(d/f"frames/{name}.ppm").convert("RGB")
    # The instrument panel tints the lower part of the wallpaper.
    point=(10,240)
    assert frame("home").getpixel(point)==(255,0,0)
    assert frame("hidden").getpixel(point)==frame("home").getpixel(point)
    assert frame("drag").getpixel(point)==frame("home").getpixel(point)
    assert frame("tap").getpixel(point)!=frame("home").getpixel(point)
    assert frame("tap").getpixel(point)==frame("centre_down").getpixel(point)==frame("centre").getpixel(point)
    # The edit hint must change immediately, survive the double-press timeout,
    # and return to its original appearance on the next single press.
    def hint(name):return frame(name).crop((40,206,335,222)).tobytes()
    assert hint("centre")==hint("centre_settled")==hint("finished")
    assert hint("editing")!=hint("centre")
    assert hint("editing")==hint("editing_settled")
print("Artwork tap, immediate Centre reveal and edit, timeout and drag passed")

# Animation switches retain the existing rotation settings.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp);shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    (d/"wallpapers"/"A.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    script=d/"switches.txt"
    script.write_text("0 t d 180 150\n20 t u 180 150\n100 k d 222\n200 shot off\n300 t d 150 300\n320 t u 150 300\n400 t d 300 300\n420 t u 300 300\n500 shot on\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    state=(d/"wallpaper.txt").read_text().splitlines()
    assert state[0].split()[1]=="2",state
    assert state[2].split()[3]=="1",state
    for x in (142,297):
        assert Image.open(d/"frames/off.ppm").getpixel((x,302))!=Image.open(d/"frames/on.ppm").getpixel((x,302))
print("Animation Auto and Random switches persist")

# Exit from the menu uses the normal saved-session shutdown path.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp);shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    (d/"wallpapers"/"Exit.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    script=d/"exit.txt"
    lines=["0 k d 170","20 k u 170"]
    for i in range(7):lines.append(f"{100+i*100} w -28")
    lines += ["1000 k d 218","1020 k u 218","1200 shot should_not_exist"]
    script.write_text("\n".join(lines)+"\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert not (d/"frames/should_not_exist.ppm").exists()
    assert (d/"state.txt").exists()
    assert "wallpapers/Exit.rgb565" in (d/"wallpaper.txt").read_text()
print("Menu Exit saves session and returns on Centre release")

# Water area: migrate a legacy rectangle, move two corners, save and reopen.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp);shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    for name in ("A","B"):
        (d/"wallpapers"/(name+".rgba8888")).write_bytes(bytes([19,73,141,255])*120000)
    (d/"wallpaper.txt").write_text("-1 0 6\nwallpapers/A.rgba8888\n50 50 6 0\nVISUALIZER 0\nFILTER all\n")
    # FNV-1a key matches the existing rectangle record format.
    key="path:wallpapers/A.rgba8888"
    digest=14695981039346656037
    for byte in key.encode():digest=((digest^byte)*1099511628211)&((1<<64)-1)
    (d/"wave-areas").mkdir()
    record=d/"wave-areas"/f"{digest:016x}.txt"
    record.write_text(key+"\n20 80 30 90\n")
    script=d/"waves.txt"
    script.write_text("0 t d 180 150\n20 t u 180 150\n100 k d 222\n200 t d 180 211\n220 t u 180 211\n300 t d 75 96\n320 t m 94 128\n340 t u 94 128\n400 t d 300 96\n420 t m 281 64\n440 t u 281 64\n500 t d 340 15\n520 t u 340 15\n600 shot saved\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert record.read_text().splitlines()==[key,"POLY1 25 40 75 20 80 90 20 90"]
    script.write_text("0 shot reopened\n100 t d 300 150\n120 t u 70 150\n3400 shot second\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    im=Image.open(d/"frames/reopened.ppm").convert("RGB")
    base=(19,73,141)
    assert all(im.getpixel((x,y))==base for x in range(70) for y in range(80,240))
    assert all(im.getpixel((x,y))==base for x in range(80,155) for y in range(80,100))
    assert any(im.getpixel((x,y))!=base for x in range(100,280) for y in range(130,220))
    second=Image.open(d/"frames/second.ppm").convert("RGB")
    assert all(second.getpixel((x,y))==base for x in range(80,295) for y in range(80,214))
    assert any(second.getpixel((x,y))!=base for x in range(80,295) for y in range(215,240))
    assert (d/"wallpaper.txt").read_text().splitlines()[1]=="wallpapers/B.rgba8888"
    assert list((d/"wave-areas").glob("*.txt"))==[record]
    # Cancel leaves the migrated polygon intact.
    (d/"wallpaper.txt").write_text("-1 0 6\nwallpapers/A.rgba8888\n50 50 6 0\nVISUALIZER 0\nFILTER all\n")
    before=record.read_bytes()
    script.write_text("0 t d 180 150\n20 t u 180 150\n100 k d 222\n200 t d 180 211\n220 t u 180 211\n300 t d 94 128\n320 t m 113 144\n340 t u 113 144\n400 k d 170\n420 k u 170\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    assert record.read_bytes()==before
print("Polygon wave editor, legacy migration, cancellation and wallpaper-specific persistence passed")

# The new shader must be opt-in and preserve source artwork.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp);shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    p=d/"wallpapers"/"Shader.rgba8888"
    original=bytes(c for y in range(320) for x in range(375) for c in (x*255//374,y*255//319,(x+y)%256,255))
    p.write_bytes(original)
    script=d/"shader.txt";script.write_text("0 shot shader\n")
    def render_shader(mode):
        (d/"wallpaper.txt").write_text(f"-1 0 0\nwallpapers/Shader.rgba8888\n50 50 6 0\nVISUALIZER 0\nFILTER all\nSHADER1 {mode}\n")
        subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
        assert f"SHADER1 {mode}" in (d/"wallpaper.txt").read_text()
        return Image.open(d/"frames/shader.ppm").convert("RGB").crop((80,80,295,240)).tobytes()
    plain=render_shader(0);retro=render_shader(2)
    assert plain!=retro and render_shader(0)==plain
    assert p.read_bytes()==original
print("Pixel shader opt-in, persistence and reversible source rendering passed")

# Screen-off shortcut and explicit menu command must consume their activation
# release, keep playback unchanged and wake on a subsequent key.
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp);shutil.copy2(ROOT/"build/host/q2-ambient",d/"q2-ambient")
    (d/"wallpapers").mkdir()
    (d/"wallpapers"/"Screen.rgb565").write_bytes(struct.pack("<H",0xf800)*120000)
    (d/"wallpaper.txt").write_text("-1 0 0\nwallpapers/Screen.rgb565\n50 50 6 0\nVISUALIZER 0\nFILTER all\n")
    script=d/"screen.txt"
    script.write_text("0 shot lit\n100 k d 218\n130 k u 218\n420 k d 218\n450 k u 218\n600 shot dark\n800 k d 171\n820 k u 171\n1000 shot awake\n1100 k d 170\n1120 k u 170\n"+"".join(f"{1200+i*100} w -28\n" for i in range(8))+"2200 k d 218\n2220 k u 218\n2400 shot menu_dark\n2600 t d 180 150\n2620 t u 180 150\n2800 shot menu_awake\n")
    subprocess.run([str(d/"q2-ambient"),"--script",str(script),str(d/"frames")],check=True)
    def pixel(name):return Image.open(d/f"frames/{name}.ppm").convert("RGB").getpixel((180,150))
    assert pixel("lit")==pixel("awake")==pixel("menu_awake")== (255,0,0)
    assert pixel("dark")==pixel("menu_dark")== (0,0,0)
print("Screen off: double Centre and menu activation, release and wake passed")
