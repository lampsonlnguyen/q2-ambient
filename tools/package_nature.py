#!/usr/bin/env python3
"""Fetch openly licensed original recordings and prepare bounded PCM clips."""
import hashlib
import array
import math
import pathlib
import subprocess
import sys
import tempfile
import wave

ROOT=pathlib.Path(__file__).resolve().parents[1]
SOURCES=(
    ("birds","https://upload.wikimedia.org/wikipedia/commons/2/2f/Birds_chirping_in_a_garden.ogg","53e7cac9a45f2d680f5ead2e4a42892c21a69ac0"),
    ("chimes","https://upload.wikimedia.org/wikipedia/commons/a/a6/Windglockenspiel.Koshi.ogg",None),
    ("rain","https://upload.wikimedia.org/wikipedia/commons/3/3d/Rain.ogg",None),
    ("creek","https://upload.wikimedia.org/wikipedia/commons/3/32/Hemlock_stream.ogg","547b822b715fd83544fc0f156f719ed54967c761"),
    ("waterfall","https://upload.wikimedia.org/wikipedia/commons/5/5d/Water_fall.ogg","a41e9813f53124634b77549bc013a7258da1a736"),
    ("wind","https://upload.wikimedia.org/wikipedia/commons/2/2d/Howling_wind.ogg","90958205859310a279d03cd0d77e4d467f4805d5"),
    ("thunder","https://upload.wikimedia.org/wikipedia/commons/5/54/Thunder_Claps.ogg",None),
    ("bells","https://upload.wikimedia.org/wikipedia/commons/0/04/St._Paul%E2%80%99s_bell-ringing_practice.oga","0dd8887e51fb189ef5d6f8b795dfe89218fb9353"),
)
LOOPS={"rain","creek","waterfall","wind"}
def prepare_pcm(target,loop,thunder=False):
    with wave.open(str(target),"rb") as f:
        assert f.getnchannels()==1 and f.getsampwidth()==2 and f.getframerate()==22050
        a=array.array("h",f.readframes(f.getnframes()))
    if sys.byteorder!="little":a.byteswap()
    if not 22050<=len(a)<=264600:raise ValueError("Bad clip length")
    if loop:
        # Keep the middle and blend the tail into the head. On wrap the
        # last blended sample meets the next unmodified source sample.
        k=min(22050,len(a)//4)
        overlap=array.array("h",(round(a[len(a)-k+i]*(1-i/(k-1))+a[i]*(i/(k-1))) for i in range(k)))
        a=a[k:-k]+overlap
    else:
        k=min(11025,len(a)//4)
        for i in range(k):
            a[i]=round(a[i]*min(1,i/(110 if thunder else 1102)))
            a[-1-i]=round(a[-1-i]*i/(k-1))
    peak=max(abs(v) for v in a)
    if not peak:raise ValueError("Silent source")
    # Leave consistent headroom without aggressive dynamic compression.
    gain=min(4,22000/peak)
    a=array.array("h",(round(v*gain) for v in a))
    if sys.byteorder!="little":a.byteswap()
    with wave.open(str(target),"wb") as f:
        f.setparams((1,2,22050,0,"NONE","not compressed"));f.writeframes(a.tobytes())

def main():
    dest=pathlib.Path(sys.argv[1]);dest.mkdir(parents=True,exist_ok=True)
    cache=ROOT/"build/nature-source";cache.mkdir(parents=True,exist_ok=True)
    for name,url,sha in SOURCES:
        source=cache/(("thunder-claps-v2" if name=="thunder" else name)+".ogg")
        if not source.exists():
            with tempfile.NamedTemporaryFile(dir=cache,delete=False) as f:
                tmp=pathlib.Path(f.name)
            try:
                subprocess.run(["curl","--fail","--location","--proto","=https","--proto-redir","=https","--retry","3","--max-time","120","--max-filesize","8388608","-A","Q2Ambient/1.0 (https://github.com/lampsonlnguyen/q2-ambient)","-o",str(tmp),url],check=True)
                if sha and hashlib.sha1(tmp.read_bytes()).hexdigest()!=sha:raise ValueError("Source digest mismatch")
                tmp.replace(source)
            finally:
                tmp.unlink(missing_ok=True)
        if sha and hashlib.sha1(source.read_bytes()).hexdigest()!=sha:raise ValueError("Cached source digest mismatch")
        # A 12 second mono clip, high-passed and normalized with headroom.
        target=dest/(name+".wav")
        subprocess.run(["ffmpeg","-nostdin","-v","error","-y","-i",str(source),*(["-ss","3.1"] if name=="thunder" else []),"-t","12","-ac","1","-ar","22050","-af","highpass=f=20,lowpass=f=6500" if name=="thunder" else "highpass=f=70","-c:a","pcm_s16le",str(target)],check=True)
        prepare_pcm(target,name in LOOPS,name=="thunder")
        with wave.open(str(target),"rb") as f:
            assert f.getnchannels()==1 and f.getsampwidth()==2 and f.getframerate()==22050
            assert 22050<=f.getnframes()<=264600
if __name__=="__main__":main()
