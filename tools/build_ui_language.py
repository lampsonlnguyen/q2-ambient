#!/usr/bin/env python3
"""Build compact UI translations and bitmap glyphs; no runtime font dependency."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import json, sys
root=Path(__file__).resolve().parents[1]
out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
rows=[line.split("\t") for line in (root/"lang/translations.tsv").read_text(encoding="utf-8").splitlines() if line and not line.startswith("#")]
latin=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",10)
cjk=ImageFont.truetype("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",11)
chars=sorted(set("".join(t for _,_,t in rows))-set(chr(i) for i in range(128)))
def lit(s): return json.dumps(s,ensure_ascii=False)
lines=["/* generated, do not edit */","static const struct {const char *code,*en,*tr;} ui_table[]={"]
lines += ["{"+",".join(map(lit,r))+"}," for r in rows]
lines += ["};","static const struct {unsigned cp;unsigned char width;unsigned short bits[12];} ui_glyphs[]={"]
for ch in chars:
    font=cjk if ord(ch)>=0x2e80 else latin
    width=min(12,max(4,round(font.getlength(ch))+1))
    im=Image.new("L",(width,12));draw=ImageDraw.Draw(im)
    draw.text((0,0),ch,font=font,fill=255,anchor="lt")
    bits=[sum((1<<x) for x in range(width) if im.getpixel((x,y))>=96) for y in range(12)]
    lines.append("{%d,%d,{%s}},"%(ord(ch),width,",".join(map(str,bits))))
lines+=["};"]
out.write_text("\n".join(lines)+"\n",encoding="utf-8")
