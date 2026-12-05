# Credits

Q2 Ambient: original DSP, UI and procedural landscapes.

Adapted 2026-11-30 from [DiamondBond/q2-groovebox](https://github.com/DiamondBond/q2-groovebox), GPL-3.0-only, Copyright (C) 2026 Diamond Bond. Platform adapter follows q2-fidget (Buddy), MIT, also Diamond Bond. ALSA backend follows Q2 Pod q2video, including the Bluetooth gain curve. 

Letters are drawn with stb_truetype 1.28 and PNG and JPEG pictures read with stb_image, by Sean Barrett and others: public domain or MIT, as each file in src/vendor says.

## Nature recordings (CC0)
- Birds chirping in a garden — Akum20, https://commons.wikimedia.org/wiki/File:Birds_chirping_in_a_garden.ogg
- Windglockenspiel.Koshi — Membeth, https://commons.wikimedia.org/wiki/File:Windglockenspiel.Koshi.ogg
Both CC0 1.0. Converted to short mono PCM clips, filtered, normalized and faded for Ambient. https://creativecommons.org/publicdomain/zero/1.0/

## Additional nature recordings
- Rain.ogg — ジダネ, public domain, https://commons.wikimedia.org/wiki/File:Rain.ogg
- Hemlock stream — Dirtslayer, public domain, https://commons.wikimedia.org/wiki/File:Hemlock_stream.ogg
- Water fall — Benzband, CC BY-SA 3.0, https://commons.wikimedia.org/wiki/File:Water_fall.ogg ; adapted waterfall.wav is distributed under https://creativecommons.org/licenses/by-sa/3.0/ .
- Howling wind — Tvabutzku1234, CC0 1.0, https://commons.wikimedia.org/wiki/File:Howling_wind.ogg
- Thunder Claps — Jonathan Hunt (Interactii), CC BY-SA 4.0, https://commons.wikimedia.org/wiki/File:Thunder_Claps.ogg ; adapted thunder.wav (excerpt, filtering, mono conversion, fades and gain) distributed under https://creativecommons.org/licenses/by-sa/4.0/ .
- St. Paul’s bell-ringing practice — Tom Ackroyd, CC0 1.0, https://commons.wikimedia.org/wiki/File:St._Paul%E2%80%99s_bell-ringing_practice.oga
All converted to short mono PCM, high-pass filtered, level adjusted and crossfaded or faded. The audio assets keep their respective licenses, separate from the program's GPL.

Optional offline instrument renderer: TinySoundFont by Bernhard Schelling, based on SFZero by Steve Folta, MIT license, pinned upstream revision a3621a19c6504885cd9583e6e26c35bc954fc8ec. https://github.com/schellingb/TinySoundFont . SoundFont sample licenses are separate and must accompany rendered packs.

Bundled instrument bank: FluidR3 GM by Frank Wen (2000–2002), MIT license, Ubuntu `fluid-soundfont-gm` 3.1-5.3. Rendered C4 notes are modified audio assets; full package copyright is included as `instruments/builtin/SOUNDFONT-LICENSE.txt`.
