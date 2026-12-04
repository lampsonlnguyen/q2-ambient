#!/usr/bin/env python3
"""Fetch openly licensed original recordings and prepare bounded PCM clips."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile
import wave

ROOT=pathlib.Path(__file__).resolve().parents[1]
SOURCES=(
    ("birds","https://upload.wikimedia.org/wikipedia/commons/2/2f/Birds_chirping_in_a_garden.ogg","53e7cac9a45f2d680f5ead2e4a42892c21a69ac0"),
    ("chimes","https://upload.wikimedia.org/wikipedia/commons/a/a6/Windglockenspiel.Koshi.ogg",None),
)
def main():
    dest=pathlib.Path(sys.argv[1]);dest.mkdir(parents=True,exist_ok=True)
    cache=ROOT/"build/nature-source";cache.mkdir(parents=True,exist_ok=True)
    for name,url,sha in SOURCES:
        source=cache/(name+".ogg")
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
        subprocess.run(["ffmpeg","-nostdin","-v","error","-y","-i",str(source),"-t","12","-ac","1","-ar","22050","-af","highpass=f=150,dynaudnorm=f=250:g=9:p=0.75,afade=t=in:d=0.05,afade=t=out:st=11.5:d=0.5","-c:a","pcm_s16le",str(target)],check=True)
        with wave.open(str(target),"rb") as f:
            assert f.getnchannels()==1 and f.getsampwidth()==2 and f.getframerate()==22050
            assert 22050<=f.getnframes()<=264600
if __name__=="__main__":main()
