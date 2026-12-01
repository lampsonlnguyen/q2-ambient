#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Original deterministic pixel-art travel collection. No external artwork."""
import math, random, struct, sys
from pathlib import Path
from PIL import Image, ImageDraw
PLACES = [["MT FUJI JAPAN","fuji","e5a2a0","382c54","78628b","e8c7b0"],["KYOTO JAPAN","torii","edb1aa","372e4c","8a5575","ffd5ae"],["HA LONG VIETNAM","karst","f3c994","254b55","608d83","fff0bf"],["HOI AN VIETNAM","lantern","e8b078","322c51","945d6a","ffdb82"],["SAPA VIETNAM","terrace","c7d6ad","274b49","67946b","ffe6aa"],["BALI INDONESIA","temple","e8b993","344c50","728c72","ffe4b2"],["HIMALAYAS NEPAL","snow","c5b9d9","303e61","7a8ca7","fff0df"],["GOBI MONGOLIA","dunes","f2c68e","6c3e59","bd795e","ffedc5"],["SANTORINI GREECE","village","f3b7a3","354e83","7397be","fff0c9"],["DOLOMITES ITALY","snow","f5b9b1","464164","8c7995","ffe8ca"],["VENICE ITALY","canal","e7a9a7","4b3c61","a7767e","ffdfad"],["PARIS FRANCE","tower","d5b6d6","423751","a580a7","ffe0b0"],["SWISS ALPS","snow","b6d3d9","344b63","7799ad","f9e9c9"],["LOFOTEN NORWAY","aurora","83bda8","182d4a","4b7183","d7f3c9"],["ICELAND","falls","a8c5d2","34435d","668b95","e4e6cc"],["SCOTLAND","castle","c5bdc7","3e4959","7f8b83","f2d9b7"],["SAHARA MOROCCO","dunes","f5bc80","6d4051","bc765c","ffebae"],["SERENGETI TANZANIA","savanna","f2ba76","56394a","ad7254","ffedb0"],["GIZA EGYPT","pyramid","f3c68e","70465a","bf8b69","ffebbf"],["CAPE TOWN","table","e6b0ae","314b63","7799a0","fce1b4"],["MACHU PICCHU PERU","ruins","d0d4b0","2d5357","739b76","fff0bb"],["PATAGONIA","snow","c7bad7","364965","7596a6","ffe7c9"],["BANFF CANADA","snow","b4d0cd","284b64","5b8b98","e9e9c8"],["YOSEMITE USA","falls","e5bfa8","3c465d","8e9e96","fff0c2"],["MONUMENT VALLEY USA","mesa","f3ae88","63374c","bc6d59","ffe2a8"],["HAWAII USA","island","f1b6a3","344c68","719f9c","ffe1a5"],["MILFORD NEW ZEALAND","karst","b3cfc8","23454e","609087","f6e5bd"],["ULURU AUSTRALIA","mesa","efb18a","693e52","b96a55","ffebba"],["SYDNEY AUSTRALIA","sails","d9b3ca","354969","8390b0","ffe1b1"],["FIJI","island","f3b9aa","28566d","70b6b0","fff2bb"]]
def rgb(h): return tuple(bytes.fromhex(h))
def mix(a,b,t): return tuple(round(x+(y-x)*t) for x,y in zip(a,b))
def render(index, spec):
    name, kind, sky, dark, mid, light = spec
    sky,dark,mid,light=map(rgb,(sky,dark,mid,light))
    rng=random.Random(8401+index*1777)
    w,h=188,160
    im=Image.new("RGB",(w,h)); d=ImageDraw.Draw(im)
    for y in range(h):
        d.line((0,y,w,y),fill=mix(dark,sky,min(1,y/102)*.87))
    sunx=42+index*23%102; suny=35+index*7%19
    d.ellipse((sunx-13,suny-13,sunx+13,suny+13),fill=light)
    for i in range(22):
        x=rng.randrange(w); y=rng.randrange(10,68); n=rng.randrange(4,30)
        d.line((x,y,min(w,x+n),y),fill=mix(sky,light,.25))
    if kind=="aurora":
        for j in range(7):
            points=[(x,22+j*3+int(9*math.sin(x*.05+j*.16))) for x in range(w)]
            d.line(points,fill=mix(dark,light,.42-j*.035),width=2)
    horizon=99
    for layer in range(3):
        pts=[(0,h)]
        for x in range(0,w+8,8):
            y=82+layer*7+int(10*math.sin(x*.045+index+layer)+7*math.cos(x*.093+layer))
            pts.append((x,y))
        pts.extend([(w,h),(0,h)])
        d.polygon(pts,fill=mix(mid,dark,layer*.28))
    def poly(pts,c): d.polygon(pts,fill=c)
    def line(pts,c,width=1): d.line(pts,fill=c,width=width)
    def rect(box,c): d.rectangle(box,fill=c)
    def mountain(x,y,b,base,snow=True):
        poly([(x-b,base),(x-15,y+21),(x,y),(x+10,y+12),(x+b,base)],mid)
        poly([(x,y),(x+10,y+12),(x+b,base),(x+5,base)],mix(mid,dark,.52))
        if snow: poly([(x-15,y+21),(x,y),(x+10,y+12),(x+23,y+31),(x+6,y+22),(x-2,y+29),(x-8,y+19)],light)
    if kind in ("fuji","snow","falls"):
        mountain(99,28 if kind=="fuji" else 18,77,108)
        if kind!="fuji": mountain(34,43,48,106); mountain(155,49,42,108)
    if kind in ("karst","island"):
        for x,y,b in [(18,60,27),(53,46,24),(135,52,29),(175,42,25)]:
            poly([(x-b,104),(x-b+7,y+17),(x-9,y),(x+6,y-3),(x+b-5,y+23),(x+b,104)],mix(mid,dark,.4))
            line([(x-8,y+2),(x-14,y+23),(x-18,100)],mid,2)
    if kind in ("dunes","pyramid","mesa","savanna","table"):
        for j in range(3):
            pts=[(x,84+j*13+int(10*math.sin(x*.032+j*1.7))) for x in range(w+1)]
            poly(pts+[(w,h),(0,h)],mix(mid,dark,j*.23))
        horizon=120
    if kind in ("mesa","table"):
        poly([(22,103),(36,65),(48,61),(55,47),(128,47),(139,63),(158,103)],mid)
        poly([(91,47),(128,47),(139,63),(158,103),(102,103)],mix(mid,dark,.46))
        for y in (57,65,76,85): line([(57,y),(132,y)],mix(mid,light,.22))
    if kind=="pyramid":
        for x,y,b in [(43,58,34),(105,40,50),(153,76,24)]:
            poly([(x,y),(x-b,107),(x+b,107)],light)
            poly([(x,y),(x+b,107),(x,107)],mid)
    if kind=="terrace":
        for j in range(7):
            y=80+j*10
            pts=[(x,y+int(7*math.sin(x*.044+j*.6))) for x in range(w+1)]
            poly(pts+[(w,h),(0,h)],mix(mid,dark,j*.08))
            line(pts,mix(mid,light,.5),2)
        horizon=148
    if kind not in ("dunes","pyramid","mesa","savanna","terrace","ruins"):
        for y in range(horizon,h):
            d.line((0,y,w,y),fill=mix(mid,dark,(y-horizon)/(h-horizon)*.75))
        for j in range(100):
            y=rng.randrange(horizon,h);x=rng.randrange(w); n=rng.randrange(2,17)
            line([(x,y),(min(w,x+n),y)],mix(mid,light,.27 if j%4 else .57))
    if kind=="torii":
        x=94; red=(155,65,66)
        rect((x-26,61,x-21,120),red);rect((x+21,61,x+26,120),red)
        poly([(x-38,55),(x-22,59),(x+22,59),(x+38,55),(x+34,63),(x-34,63)],dark)
        rect((x-32,72,x+32,76),red)
        for i in range(24):
            xx=rng.randrange(10,60); yy=rng.randrange(35,86)
            rect((xx,yy,xx+2,yy+1),mix(sky,light,.6))
    if kind in ("temple","ruins","castle"):
        if kind=="temple":
            for j in range(5):
                y=47+j*10; b=10+j*6
                poly([(94,y-10),(94-b,y),(94+b,y)],dark);rect((94-b+3,y,94+b-3,y+8),mid)
            rect((68,96,120,113),dark)
        elif kind=="castle":
            rect((61,66,129,108),dark)
            for x in (57,83,112,132):
                rect((x,50,x+12,109),dark)
                for dx in (0,5,10):rect((x+dx,46,x+dx+2,52),dark)
        else:
            for j in range(5):
                y=77+j*9; x=38+j*5;rect((x,y,155-j*3,y+5),mix(mid,dark,.22));line([(x,y),(155-j*3,y)],light)
            for x in (67,91,116):
                rect((x,63,x+17,78),mid);poly([(x-3,63),(x+8,53),(x+20,63)],dark)
    if kind in ("lantern","village","canal"):
        for side in (0,1):
            for j in range(5):
                x=j*16 if side==0 else 172-j*16
                y=66+rng.randrange(-12,9); c=light if kind=="village" else mix(mid,light,.46)
                rect((x,y,x+16,112),c)
                poly([(x-2,y),(x+8,y-7),(x+18,y)],dark)
                for yy in range(y+8,106,12):rect((x+5,yy,x+9,yy+5),mix(dark,mid,.2))
                if kind=="lantern":rect((x+12,91,x+15,96),light)
        if kind=="village":
            d.ellipse((118,48,142,72),fill=(75,121,176));rect((118,60,142,78),light)
        if kind=="canal":
            poly([(74,132),(90,132),(96,128),(99,133),(92,137),(78,137)],dark)
            line([(94,131),(101,119)],light)
    if kind=="tower":
        poly([(91,25),(95,25),(98,58),(111,104),(105,104),(96,77),(90,77),(81,104),(75,104),(88,58)],dark)
        for y,b in [(55,8),(72,13),(87,18)]:rect((93-b,y,93+b,y+2),mid)
    if kind=="sails":
        rect((57,97,141,102),dark)
        for x,y in [(70,60),(91,48),(115,64)]:
            poly([(x,y),(x+16,y+13),(x+22,96),(x-12,96),(x-4,82)],light)
            line([(x,y),(x+7,96)],mid)
    if kind=="falls":
        for x in (65,68,72,75):line([(x,77),(x-2,99),(x+3,114)],mix(light,sky,.28),2)
        for i in range(15):
            x=57+rng.randrange(28);y=111+rng.randrange(5);rect((x,y,x+2,y),light)
    if kind in ("island","savanna"):
        for x,y in [(19,91),(165,96),(35,112)]:
            line([(x,y+26),(x+4,y)],dark,3)
            for dx,dy in [(-17,-5),(-12,-12),(0,-16),(14,-10),(19,1)]:
                line([(x+4,y),(x+4+dx,y+dy)],dark,3)
    # Foreground silhouettes and scattered lights, with quiet center for controls.
    for side in (0,1):
        x=0 if side==0 else w-1
        pts=[(x,h),(x,124),(x+(18 if side==0 else -18),134),(x+(36 if side==0 else -36),h)]
        poly(pts,dark)
    if kind not in ("dunes","pyramid","mesa","village","canal","lantern","terrace"):
        for x in (8,19,171,181):
            y=112+rng.randrange(17);b=rng.randrange(5,10)
            rect((x-1,y,x+1,159),dark)
            for dy in (0,9,17):poly([(x,y-21+dy),(x-b,y+dy),(x+b,y+dy)],dark)
    return im.resize((375,320),Image.Resampling.NEAREST)
def main():
    dest=Path(sys.argv[1]);dest.mkdir(parents=True,exist_ok=True)
    preview=Path(sys.argv[2]) if len(sys.argv)>2 else None
    source=Path(__file__).resolve().parents[1]/"assets/world-wallpapers"
    names=(source/"names.txt").read_text(encoding="ascii").splitlines()
    assert len(names)==34 and len(set(names))==34 and all(0<len(n)<=31 and all(c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -&" for c in n) for n in names), "Expected 34 distinct world wallpaper names"
    assert names[-4:]==["SIGIRIYA SRI LANKA","NEW YORK USA","COZY SNOWY CABIN","HUANGSHAN CHINA"], "Unexpected expansion order"
    assert {p.name for p in source.glob("*.png")}=={f"{i}.png" for i in range(7,41)}, "All 34 original source PNGs required"
    if preview:
        preview.mkdir(parents=True,exist_ok=True)
        sheet=Image.new("RGB",(5*188,7*180),(20,24,34)); sd=ImageDraw.Draw(sheet)
    (dest/"world-names.txt").write_text("\n".join(names)+"\n",encoding="ascii")
    for i,name in enumerate(names):
        with Image.open(source/f"{i+7}.png") as art:
            assert art.size==(375,320), f"Invalid source dimensions: {i+7}"
            im=art.convert("RGB")
        data=bytearray()
        for r,g,b in im.getdata():data.extend(struct.pack("<H",((r>>3)<<11)|((g>>2)<<5)|(b>>3)))
        (dest/f"{i+7}.rgb565").write_bytes(data)
        if preview:
            im.save(preview/f"{i+7}.png")
            x=i%5*188;y=i//5*180;sheet.paste(im.resize((188,160)),(x,y));sd.text((x+4,y+163),name,fill="white")
    if preview:sheet.save(preview/"world-contact-sheet.png")
if __name__=="__main__":main()
