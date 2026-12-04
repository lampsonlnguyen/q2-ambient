#!/usr/bin/env python3
"""Render a user-supplied, appropriately licensed GM SF2 into Ambient patches."""
import argparse, os, pathlib, subprocess, tempfile, wave
ROOT=pathlib.Path(__file__).resolve().parents[1]
REV="a3621a19c6504885cd9583e6e26c35bc954fc8ec"
URL=f"https://raw.githubusercontent.com/schellingb/TinySoundFont/{REV}/tsf.h"
# GM program approximations, not claims of instrument-specific sample origin.
PATCHES={"felt-piano":0,"singing-bowl":112,"glass-bell":14,"choir":52,"strings":48,"soft-organ":19,"mallet":11,"harp":46,"warm-drone":89,"wind-chime":98}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("sf2",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
    p.add_argument("--license",type=pathlib.Path,required=True,help="SoundFont license and attribution file")
    a=p.parse_args()
    if not a.sf2.is_file() or a.sf2.stat().st_size>256*1024*1024:raise ValueError("Missing or oversized SoundFont")
    if not a.license.is_file():raise ValueError("Supply the SoundFont license")
    a.output.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        d=pathlib.Path(tmp)
        subprocess.run(["curl","--fail","--proto","=https","--max-time","60","--max-filesize","500000","-o",str(d/"tsf.h"),URL],check=True)
        subprocess.run([os.environ.get("HOST_CC","cc"),"-std=c99","-O2","-I"+str(d),str(ROOT/"tools/render_soundfont.c"),"-lm","-o",str(d/"render")],check=True)
        for name,program in PATCHES.items():
            target=d/(name+".wav")
            subprocess.run([str(d/"render"),str(a.sf2),str(program),str(target)],check=True)
            with wave.open(str(target),"rb") as f:
                assert (f.getnchannels(),f.getsampwidth(),f.getframerate(),f.getnframes())==(1,2,44100,88200)
        for name in PATCHES:
            target=a.output/(name+".wav")
            staging=target.with_suffix(".tmp");staging.write_bytes((d/(name+".wav")).read_bytes());staging.replace(target)
        (a.output/"SOUNDFONT-LICENSE.txt").write_bytes(a.license.read_bytes())
        (a.output/"TSF-LICENSE.txt").write_text((d/"tsf.h").read_text().split("#ifndef TSF_INCLUDE_TSF_INL")[0])
if __name__=="__main__":main()
