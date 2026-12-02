#!/usr/bin/env python3
"""Build compact UI translations and bitmap glyphs; no runtime font dependency."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import sys
root=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
rows=[]
for path in sorted((root/"lang").glob("*.tsv")):
    if path.name=="translations.tsv": continue
    rows += [line.split("\t") for line in path.read_text(encoding="utf-8").splitlines() if line and not line.startswith("#")]
latin=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",10)
cjk=ImageFont.truetype("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",11)
chars=set("".join(t for _,_,t in rows))
# Common Latin, Greek, Cyrillic, Vietnamese and CJK punctuation/Kana/Hangul.
for a,b in [(0xa0,0x250),(0x370,0x530),(0x1e00,0x2000),(0x3000,0x3100),(0xac00,0xd7a4)]:
    chars.update(chr(cp) for cp in range(a,b))
chars=sorted(ch for ch in chars if ord(ch)>=128)
lines=["/* generated glyphs only, no embedded translations */","static const struct {unsigned cp;unsigned char width;unsigned short bits[12];} ui_glyphs[]={"]
for ch in chars:
    font=cjk if ord(ch)>=0x2e80 else latin
    width=min(12,max(4,round(font.getlength(ch))+1))
    im=Image.new("L",(width,12));draw=ImageDraw.Draw(im)
    draw.text((0,0),ch,font=font,fill=255,anchor="lt")
    bits=[sum((1<<x) for x in range(width) if im.getpixel((x,y))>=96) for y in range(12)]
    lines.append("{%d,%d,{%s}},"%(ord(ch),width,",".join(map(str,bits))))
lines+=["};"]
out.write_text("\n".join(lines)+"\n",encoding="utf-8")
