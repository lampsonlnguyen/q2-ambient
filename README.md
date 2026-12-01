# Q2 Ambient

An independent, GPL-3.0-only ambient instrument for Shanling Q2 / Q2 Pod, inspired by the concept of autonomous ambient handheld instruments. No Startide source, binaries or assets are used.

## Prototype features

Four-voice evolving harmony with three-second chord crossfades, randomly spaced chord changes (10–24 seconds), independent bell voices, subtle pitch drift and evolving timbre, randomized windowed grains from a rolling dry-audio buffer or synthesized oscillators, stereo cross-feedback delay, warmth filter, three procedural landscape scenes, freeze of automatic progression, four chord-note pads, pause/resume and saved settings. A native upright 375 x 320 UI (320 x 375 framebuffer) runs at 10 FPS with controls and 5 FPS in fullscreen. Controls hide after 20 seconds of listening; tap the scene to hide them immediately. Auto mode changes scenes every three minutes. The DSP includes a four-line long-delay damped feedback reverb and gentle saturation with modulated stereo delay (wow and flutter). The audio callback uses bounded static buffers and atomic parameter exchange.

## Controls

- Tap a parameter and turn the wheel to adjust it.
- Press Centre to trigger the selected chord note. The main view keeps four rotary controls and contextual descriptions instead of a separate note-pad row.
- Previous / Next: change control page; automatic harmony continues independently. The menu's LIVE MODE entry switches the controls to four touch performance pads (Root, Third, Fifth, Seventh); wheel selection and Centre also trigger the selected pad.
- Play/Pause: fade generation in or out.
- Tap the landscape: enter fullscreen; tap again to restore controls.
- FREEZE toggles automatic progression; AUTO toggles automatic scene changes; PAUSE/PLAY controls transport.
- Select SLEEP in MENU to cycle Off, 15, 30, 60 and 120 minutes. The last minute fades gradually, then playback pauses; the app does not shut the device down.
- Return: select next parameter; hold Return: save and quit.

Volume starts conservatively and is capped by the firmware-supplied soft gain on Bluetooth/USB. Use low hardware volume initially.

## Samples, presets and recordings

Tap MENU in the upper-right status strip. Place up to eight PCM WAV files in `.ambient/samples/` on the SD card. The menu's SAMPLE NEXT entry cycles through them; SOURCE WAV enables the selected file for grains and SOURCE LIVE uses the live rolling buffer. For backward compatibility, `.ambient/sample.wav` is loaded when the samples folder is empty. The importer supports mono/stereo, 8/16-bit PCM at 8–192 kHz and resamples to the engine rate. Sample switching stops and restarts the audio stream before replacing the shared buffer. Four preset slots store scene, all V2 knobs, control page and source choice. RECORD 20 SEC captures the next 20 seconds of rendered stereo output (including current app gain), then writes a numbered WAV to .ambient/recordings/. Incomplete recordings are discarded on exit. No recording I/O occurs on the audio callback.

## Build

Use the Q2 sysroot from Rockbox's tools/shanlingq2/mksysroot.sh (stock firmware), matching the Groovebox MIPS nan2008 toolchain. Install clang, lld, zip, Python 3 and Pillow. The CI build uses tools/sysroot.sh, adapted from q2-flappybird, with pinned Q2 Pod 1.9.5 runtime libraries and verified Debian headers.

    sh tools/sysroot.sh  # optional if you already have a Q2 sysroot
    make SYSROOT=/path/to/sysroot
    make check
    make host

Unzip dist/ambient.zip at the SD root. The intended location is Library / Apps. Use Q2 Pod 1.9.6 or newer for initial testing. Host simulator requires SDL2 development headers. Host keys: Enter, Backspace, Space, [ and ]; mouse and scroll wheel. Escape exits.

## Status

V2 source implementation with automated host and MIPS packaging checks; device build and firmware routing still require physical validation. Release binaries are published by the alpha workflow after validation. The socket and landscape input mapping match current Q2 Pod patch/addon.c documentation; physical testing remains required. DSP tests and host builds run on GitHub Actions. The rolling buffer uses about 1 MiB, captures dry synthesized audio only, and is not persisted. The modulated delay and diffuse reverb are not yet tuned or measured on hardware. Remaining V2 validation: profile CPU and audio underruns on the physical Q2, tune effects by listening, verify screen orientation/touch mapping, test long sessions and publish a device-tested release. Automated MIPS packaging and prerelease workflow are configured, including all three Q2 Pod icons. The device uses Groovebox's clockwise framebuffer mapping and unmodified 375 x 320 input coordinates. On-device verification of this orientation fix is still required.

## Credits

Q2 platform, SDL host adapter, ALSA backend and Rockbox startup adapted from DiamondBond/q2-groovebox; original notices retained. See CREDITS.md and LICENSE.

## V2 alpha release

`v0.2.0-alpha` packages the six control banks, music key/scale/waveform page, Auto DJ, live performance pads, selectable WAV samples with resampling, wallpaper selection and the updated DSP. Host tests, SDL simulator build, MIPS cross-compilation and package verification pass in GitHub Actions. This is an experimental prerelease: physical Q2 audio quality, CPU headroom, underruns, display orientation and controls still require device testing.

## Wallpaper customization

The upright UI overlays live rotary knobs on separate artwork. Tap MENU in the upper-right status strip and select WALL to browse the current collection; MODE cycles manual, rotate, random and match mood. Automatic wallpaper rotation runs every three minutes and does not change the audio. Wallpaper selection is saved in wallpaper.txt. The custom slot is not included in automatic rotation.

Wallpapers are 320 x 375 little-endian RGB565 (240,000 bytes each). Put them in .ambient/wallpapers/ on the SD card. Built-in slots 0 through 5 correspond to Dusk Lake, Moon Cove, Aurora Ice, Sunlit Meadow, Mist Forest, Desert Dawn. Replace any numbered file, or add custom.rgb565 for the custom slot. Convert a PNG or JPEG on your computer using Python and Pillow:

    python3 tools/wallpaper.py photo.png /path/to/sd/.ambient/wallpapers/custom.rgb565

Select CUSTOM in the menu. Restart the app or reselect the slot after replacing a file. Missing or malformed artwork falls back to the procedural landscape. Only one wallpaper is loaded at a time. Build packaging includes numbered RGB565 files when present under assets/wallpapers/. The six built-in landscape assets are included in the repository and automatically packaged into the Q2 installation ZIP. Keep user artwork backed up before updating the application.

Existing 320 x 375 RGB565 wallpapers remain supported and are center-cropped to the upright view without stretching. No wallpaper conversion or replacement is required for the orientation update.

## Instrument layout

The instrument view uses original pixel-art wallpapers with a translucent bottom strip, four rotary controls, live values and a description of the selected control. It is inspired by the compact Startide screen composition, but uses Ambient's own DSP and original artwork. The framebuffer orientation and wallpaper format are unchanged. Tap a dial, use the wheel to adjust it, or use Centre to play its corresponding note. Sleep, recording and presets remain in MENU.

## V2 sound controls

Six four-knob pages: Granular (position, spray, size, density), Cathedral (decay, mix, shimmer, tone), Generative (rate, spread, layers, drift), Analog Tape (wow, flutter, hiss, drive), Mixer (pad, grains, bells, volume), Music (key, scale, waveform, tempo). Previous/Next or tapping the page title switches banks without interrupting audio. Old settings remain readable; V2 appends an extension. Original C algorithms inspired by the publicly documented Mutable Instruments Clouds diffusion topology and GrainMM parameter organization; no external code copied. Shimmer is feed-forward rather than recursive. Device performance and listening tests remain required.

### Auto DJ and sample import

Auto DJ is enabled by default and can be toggled in the menu. Live performance mode provides four touch pads for scale-quantized chord tones. While playing and not frozen, it makes small random-walk changes to granular position/spray/density, reverb decay/shimmer, generative rate/spread/drift and tape modulation every 25–45 seconds. It does not alter the selected key, scale or waveform. Changes are visible on the knobs and are saved on exit. The sample importer accepts PCM WAV, mono or stereo, 8-bit or 16-bit, 8–192 kHz, and resamples to the engine's native sample rate. Put the source file at `.ambient/sample.wav`; import is performed at launch, not in the real-time audio callback.

### Performance and limitations

Wavetable shapes are built once at startup. The audio callback uses table lookup and crossfades between four shapes; no heap allocations or file operations occur in the callback. The 4-line reverb, diffusion, delay and granular buffers are statically allocated. A physical Q2 CPU/load, long-duration audio and listening test is still required before calling the V2 engine release-ready. The shimmer stage is a lightweight modulated delay approximation, not a phase-vocoder pitch shifter. The tape stage uses modulated delay, noise and bounded saturation, not a physical tape model.

### V2 implementation scope

V2 adds a sixth Music page (12 roots, seven scales, four generated wavetables and chord progression speed), Auto DJ random-walk evolution, a four-pad Live Mode, up to eight selectable WAV samples, and import resampling. The audio path remains statically allocated; sample changes explicitly stop the audio stream before reloading the shared sample buffer. These features are software-implemented but require physical Q2 listening, CPU and underrun testing before a stable V2 release.

## V3 development: grain and reverb labs

Eight banks, 32 controls. Grain Lab adds bipolar octave pitch, reverse probability, slow position roaming and envelope shape. Reverb Lab adds modulated delay wind, short stereo ensemble chorus, high-pass reverb send and adjustable allpass diffusion. Grain overlap normalization limits excessive summing. Reloading a sample invalidates existing external grains. Previous/Next and page-title touch now cycle all eight banks. V2/V3 preset extensions remain readable. These are independently implemented effects, not Startide algorithms or assets. The existing Q2 audio output and framebuffer mappings are unchanged.

## V3 alpha additions

Nine four-knob banks (36 controls). Performance bank selects one of twelve original synthesized grain sources, octave, six live note behaviors and DJ evolution depth. In Live Mode, Previous/Next switches styles; touch and Centre support press/release. Auto DJ follows six chapter targets and moves controls gradually. WAV imports receive a confidence-gated single-note pitch estimate, then sampled grains are transposed toward chord tones. Complex or unpitched sounds may not tune correctly. SAVE LAST 20 SEC snapshots the rolling output (or the available portion if shorter). Audio capture freezes while the main thread orders and saves the snapshot. TAPE VIEW displays twelve dials per group, with touch selection and wheel editing; Previous/Next changes groups. The Q2 Tape View footer shows sampled DSP load and ALSA underruns. Existing V2 presets migrate; state is saved every 15 seconds. Cathedral decay targets 1.5–60 seconds, not a measured RT60 guarantee. The output remains 44.1 kHz; no selectable internal DSP rate or RTP-MIDI is implemented. Physical Q2 performance, input, sound quality and orientation remain to be tested.

Optional DJ RECYCLE (off by default) keeps up to eight seconds of recent output in RAM at chapter changes and occasionally uses it for new grains when the live source is selected. Two bounded immutable slots are exchanged at audio-block boundaries, without stopping ALSA, writing files or overwriting personal samples. Manual SAVE LAST 20 SEC still exports a WAV. Recycled material is not persisted on exit. The UI records this option in the V6 state extension.

### V3 release checklist

- [x] 36 controls, original synthesized sources, diatonic harmony and grain pitch estimation.
- [x] Six live styles, DJ chapters, optional recycled audio and retrospective recording.
- [x] Tape overview, reactive artwork and device audio-budget / underrun display.
- [x] Backward-compatible preset migration and periodic state save.
- [ ] Physical Q2 CPU/thermal/battery profiling, listening and input/display validation.
- [ ] Selectable internal DSP sample rate (deferred until measured device profiling).
- [ ] Optional network MIDI (future work).

This is a free independent alpha release, not a claim of sound-for-sound parity with Startide. The source and original assets are GPL-licensed as documented in this repository; upstream notices remain intact.

### Clickwheel sensitivity

Ambient reads `[Q2POD] WHEELSENSITIVITY` from `/mnt/data/config.ini` at launch (10–200%, default 50%). The firmware sends raw wheel travel; Ambient uses the same fixed-point conversion as Q2 Pod, 28 raw units per tick at 50%. Each accepted tick changes a knob by one percentage point or moves one row/pad; short menus stop at their ends. Carry resets on direction reversal, a 140 ms idle gap, page/control changes and wake. Raw card-app input does not expose the wheel lift event, so the idle gap approximates a new gesture. Desktop simulation uses the default sensitivity.

### World wallpaper collection

10 built-in wallpapers (six classics and four detailed landscapes), and one optional custom slot. Open Menu → Wall to browse a full-screen preview using the clickwheel or Previous/Next, Centre to confirm, Return to cancel. Rotate and Random include all built-ins; Match Mood keeps the original three mood wallpapers. New world images are landscape 375×320 RGB565; legacy and custom art remain 320×375. All files occupy 240,000 bytes, and only one is loaded into RAM at a time. `python3 tools/world_wallpapers.py /tmp/wallpapers /tmp/previews` generates originals and a contact sheet. Illustrations are stylized, not geographic reconstructions.


## Development roadmap (V4–V6)

Ambient is a free, independent GPL-3.0-only community project. The next releases prioritize sound quality, native Q2 usability and reliable performance over increasing the number of controls. Every listed feature is retained as a development goal; priorities indicate implementation order, not removal from scope. Hardware-dependent features require feasibility checks. The milestones below are planned work, not release promises. A checked item indicates implementation, not necessarily physical-device validation.

### Current baseline — V3

- [x] Nine sound banks / 36 controls, twelve synthesized sources and six live performance styles.
- [x] Chapter-based Auto DJ, retrospective recording and optional sample recycling.
- [x] Tape View, DSP load and underrun diagnostics.
- [x] Native Q2 wheel sensitivity setting and single-point knob adjustments.
- [x] 10 built-in wallpapers, custom artwork and full-screen wallpaper picker.
- [ ] Validate the latest build, display orientation, touch and wheel behavior on physical Q2 hardware.

### V4 — Navigation, sound quality and battery efficiency

The next three milestones are the agreed implementation priorities, in order. All other previously planned features remain in the roadmap. Collect profiling baselines throughout development; use hardware measurements to guide optimization rather than assuming battery savings.

| Milestone | Feature | Priority |
|---|---|---|
| V4.1 | Native navigation, meaningful units, Auto DJ locks and randomization | Immediate |
| V4.2 | Realistic instrument synthesis, reverb and shimmer | High |
| V4.3 | DSP profiling, optimization and selectable audio quality | High |
| V4.4 | Intelligent musical composition | High |
| V4.5 | Expanded audio sample formats | Medium |
| V4.6 | Hardware stability and battery validation | Critical |

**V4.1 — Navigation and controls**
- [x] Respect Q2 Pod's clickwheel sound setting (conservative headphone opt-in; device validation pending).
- [x] Organize the nine banks into three main categories (Sound, Effects and Performance) while retaining access to every parameter.
- [x] Display meaningful parameter units (milliseconds, seconds, semitones, decibels or named choices) instead of percentages where appropriate.
- [x] Double-tap a knob to restore its default; keep native wheel sensitivity and fine adjustment behavior.
- [x] Lock individual knobs from Auto DJ evolution; persist locks with settings/presets.
- [x] Add a bounded randomize sound option and a New Piece action for generating a fresh musical experience.
- [x] Preserve master volume and safe parameter limits when randomizing.

**V4.2 — Instrument and effects quality**
- [x] Karplus–Strong / physical modeling for plucked strings and richer string textures, including detuned oscillators.
- [x] FM synthesis for felt piano, bells and metallic sounds (including modal synthesis); formant filtering for choir.
- [ ] Evaluate multisampled instruments and improved anti-aliased oscillator tables.
- [ ] Independent attack/release envelopes and improved headroom, saturation and limiting.
- [ ] Evaluate an eight-line modulated reverb, higher-quality pitch shifting and feedback shimmer and smoother stereo diffusion within the Q2 CPU budget.
- [ ] Use original implementations or license-compatible DSP references (DaisySP, Mutable Instruments Rings/Clouds), preserving required notices.

**V4.3 — Battery optimization and audio quality**
- [x] Eco (22.05 kHz), Balanced (32 kHz) and High Quality (44.1 kHz) internal DSP modes.
- [x] Maintain 44.1 kHz hardware output through appropriate resampling; scale delay lengths, envelopes and recording timing correctly.
- [ ] Measure audio quality and battery savings before choosing a default; avoid introducing clicks or underruns when switching.
- [ ] Establish CPU, peak callback time, underrun, memory and startup baselines on Q2.
- [ ] Profile granular processing, oscillators, modulation, reverb and resampling; optimize the measured bottlenecks.
- [ ] Preserve bounded buffers, lock-free parameter exchange and no filesystem I/O or heap allocation in the real-time audio path.

| Quality mode | Internal DSP rate | Hardware output |
|---|---:|---:|
| Eco | 22.05 kHz | 44.1 kHz |
| Balanced | 32 kHz | 44.1 kHz |
| High Quality | 44.1 kHz | 44.1 kHz |

**V4.4 — Musical intelligence**
- [x] Recurring melodic motifs with controlled variations, smoother chord voice leading and inversions.
- [ ] Musical phrases, arpeggios, coherent harmonic progression and an evolving emotional arc.
- [ ] Improve chapter-based Auto DJ transitions while retaining user-selected musical settings.

**V4.5 — Sample import**
- [x] Extend WAV support beyond current 8/16-bit PCM where practical (evaluate 24-bit, 32-bit PCM and float).
- [ ] Validate malformed inputs, resampling, pitch detection and memory limits; retain existing WAV compatibility.

**V4.6 — Hardware validation**
- [ ] Test sustained playback, audio underruns, battery life, thermal behavior and CPU headroom for each quality mode.
- [ ] Verify wired, Bluetooth and USB audio paths where supported; test launch, exit, resume and recording.
- [ ] Confirm display orientation, touch mapping and wheel sensitivity on physical hardware.
- [x] Require passing host tests, MIPS cross-compilation and installation package checks before release.

### V5 — Presets, animated environments and usability

| Milestone | Feature | Priority |
|---|---|---|
| V5.1 | Factory sound presets | High |
| V5.2 | Animated wallpapers and world collection expansion | Medium |
| V5.3 | Onboarding and usability validation | High |

**V5.1 — Factory presets**
- [x] Zen Garden: soft bells and gentle reverb.
- [x] Deep Space: long drones and shimmer.
- [x] Rainy Evening: felt piano and analog tape.
- [x] Ocean Dreams: slow granular textures.
- [ ] Expand the factory collection, match presets with suitable wallpapers, and retain personal preset slots.

**V5.2 — Animated environments**
- [x] Add optional falling petals, snow, rain, twinkling stars and moving water.
- [x] Add gradual day-to-night scenery transitions and output-level-reactive stars.
- [x] Extend the original destination-inspired wallpaper collection and retain the existing custom slot.
- [ ] Allow animation to be disabled; measure rendering cost and preserve the existing framebuffer orientation.

**V5.3 — Usability**
- [x] Optional in-app Quick Start guide explaining controls and factory presets.
- [ ] Test menu navigation, knob reset, preset selection, wallpaper browsing and accessibility on the Q2.
- [ ] Validate backwards-compatible settings and firmware-compatible application updates.

### V6 — Community sharing and external control

**V6 native Quick Settings compatibility (required)**

Mixtape uses the firmware-rendered card-app UI; Ambient uses `game=1`, `audio=1` and a directly mapped framebuffer. In Q2 Pod's `patch/navigation.c`, `ringnav_input` calls `addon_game_input` before stock touch dispatch, and `ringnav_wm_paint` skips firmware painting while `addon_game_front()` is true. Consequently, an Ambient-only swipe handler cannot open the native panel on the current firmware. The existing `gameview=1` / `.view` handoff in `patch/addon.c` supports Now Playing, not Quick Settings, and refuses the request while the game owns audio. Do not enable it as a workaround or release ALSA merely to show settings.

Proposed coordinated firmware/app change: add an opt-in fullscreen Quick Settings capability and a negotiated screen/input handoff. Firmware claims a top-edge downward gesture in logical 375x320 coordinates before forwarding it to the app, cancels any pending app touch, asks the app to stop framebuffer writes, and waits for acknowledgement before allowing its native panel to paint. Audio ownership remains with Ambient. On dismissal, firmware returns display and input ownership; Ambient repaints its complete canvas and resets transient touch/wheel state. Include timeout, process-exit cleanup, and old-firmware fallback. Do not assume brightness, volume or Bluetooth route changes are equivalent: validate route changes separately and negotiate output changes safely where supported. Native menu/card screens should retain their existing behavior.

Acceptance: open from control and wallpaper views; no accidental knob/menu activation; dismiss without exiting or losing the session; no framebuffer contention or audio dropout for brightness-only changes; verify native lock, Wi-Fi, volume and Bluetooth behavior, including route changes, on hardware. The protocol is a proposal, not an implemented firmware API. No firmware or Ambient runtime change is claimed yet.


| Milestone | Feature | Priority |
|---|---|---|
| V6.1 | Shareable sound presets | High |
| V6.2 | Importable instrument packs | Medium |
| V6.3 | Custom wallpaper packs | Medium |
| V6.4 | External USB/Bluetooth MIDI | Planned, hardware-dependent |
| V6.5 | Network MIDI | Planned, feasibility-dependent |
| V6.6 | Community release and compatibility | High |

- [ ] Define versioned, validated preset import/export with backward compatibility and no silent overwrites.
- [ ] Define instrument pack and wallpaper pack formats with clear licensing, size limits and safe import validation.
- [ ] Investigate firmware and driver support for USB/Bluetooth MIDI before implementation; external devices are not assumed to work on Q2.
- [ ] Evaluate optional network MIDI (including RTP-MIDI), disabled by default, with clear connection controls.
- [ ] Document community contribution, packaging, firmware compatibility and upgrade procedures.
- [ ] Repeat hardware stability, battery, audio quality and regression checks for the community release.

### Release policy

Keep development in small testable milestones. All releases must pass portable regression tests, host simulation, MIPS build and package verification. A stable designation additionally requires physical Q2 validation. Features that exceed the device's CPU, RAM or battery budget should be optional, optimized or deferred rather than compromising playback.

### Wallpaper installation and validation

Extract the entire `ambient.zip` at the SD root, merging `.ambient/` and its `wallpapers/` directory (back up personal files first). Copying only the executable does not install the artwork. The ten built-in files use stable IDs 0–5 and 37–40; optional custom artwork uses ID 6. Removed IDs are not browsable, even if stale files remain on the SD card. A saved removed ID falls back to Dusk Lake. The picker reports missing or malformed files and refuses to select them. `make host && python3 tests/wallpapers.py` verifies all ten through the actual picker; `make` verifies the installation ZIP.

### V4 sound engine progress

The original generated instrument library now uses phase modulation for piano and glass bells, modal partials for bowls, resonant formant filters for choir, detuned vibrato-rich strings, and a Karplus–Strong harp model. The shimmer path has a bounded damped feedback return; overlap normalization uses a precomputed table. These are first-pass sound designs, not acoustic emulation guarantees. WAV import accepts PCM 8/16/24/32-bit and IEEE 32-bit float mono/stereo, rejects truncated data and handles nonfinite float samples safely. All sources still run at 44.1 kHz pending the independent sample-rate milestone. The wallpaper package and picker checks remain mandatory.

### V4 selectable DSP quality

Menu quality selects Eco (22,050 Hz), Balanced (32,000 Hz), or High (44,100 Hz). Restart Ambient to apply the persisted setting; High remains the default. Hardware output, imported sample buffers and retrospective WAV recording remain 44.1 kHz. Internal oscillator increments, envelopes, timing, grain source rates and delay taps scale with DSP rate. Lower modes use streaming linear interpolation with persistent endpoints and rational phase. This is an initial implementation; anti-alias quality, battery savings, audio continuity and CPU load require measurement on hardware. The wallpaper checks remain release gates.

### V4 musical and reverb refinement

Automatic bell phrases now reuse four eight-note motifs, with occasional motif changes. Chords advance through the scene progression in sequence, and pad voices choose nearby octave inversions for smoother transitions. The reverb uses an eight-line modulated Householder feedback network in Balanced/High and four lines in Eco, with per-line decay coefficients and stereo sign distribution. Strum timing follows the internal DSP rate. Listening tests and measured RT60, CPU and battery benchmarks remain required. Wallpaper checks remain mandatory.

### Detailed world wallpaper artwork

The wallpaper builder converts the four retained original PNGs in `assets/world-wallpapers/` without resizing or procedural fallback. See `assets/wallpapers/README.md` for details.

### Current wallpaper collection

10 built-in wallpapers (six classics and four detailed original landscapes), plus optional custom artwork. IDs 37–40 are Sigiriya Sri Lanka, New York USA, Cozy Snowy Cabin, and Huangshan China. Lower-quality IDs 7–36 have been removed from source, runtime assets and the selectable catalog until suitable replacements are available. Retained artwork IDs and framebuffer orientation are unchanged.

### V4 oscillator and control refinement

Five band-limited wavetable tiers limit high oscillator harmonics according to phase increment; linear table interpolation reduces stepping. Explicit harmonics above Nyquist are suppressed. Live held notes now use independent attack and release coefficients. Tape View displays parameter units and lock indicators, with density, rate, modulation and drive labels derived from the actual DSP mappings. These changes are original implementations; physical listening and CPU validation remain outstanding. All ten retained wallpapers remain mandatory.

### Native wheel feedback

Raw wheel changes that actually move a menu, wallpaper or knob request a native MCU buzzer click on a bounded background worker. Ambient reads `[SYSSET] KEYTONE` and `[IPOD] KEYTONEHP` from `/mnt/data/config.ini`. Since Ambient owns an audio route and does not have a reliable stock jack-status API, it conservatively requires both preferences to be enabled, even with no headphones attached. Missing preferences or unavailable MCU hardware remain silent. Physical button events do not generate extra clicks. This intentionally avoids external shell commands and blocking the audio/UI threads. Device verification remains required.

### V0.4.0 release candidate

The retained collection contains ten built-in wallpapers and optional custom artwork. Tape View reports sampled average DSP load, maximum render load, deadline overruns and ALSA recovery events. These measure render wall time relative to the nominal 256-frame period at 44.1 kHz; they do not establish CPU utilization or battery consumption. Chord voicing reserves space for ascending upper voices. The release is a prerelease gated on automated build and package checks. Multisampled instrument packs, further DSP tuning, measured battery/thermal/CPU baselines, and hardware listening and route testing remain open; no physical-device validation is claimed. High quality remains the default pending measurements.

### V5.1 — Factory sounds

Open Menu → Factory Sounds. Scroll with the wheel or Previous/Next, press Centre to apply, or Return to cancel. Zen Garden pairs soft bells with Sigiriya; Deep Space uses Aurora Ice; Rainy Evening pairs felt piano and warm tape with Cozy Snowy Cabin; Ocean Dreams uses Moon Cove. Selecting a sound loads a deterministic baseline while retaining master volume and locked knobs, turns off Auto DJ/automatic scene and wallpaper changes, and uses the built-in instrument instead of a user WAV. It does not overwrite any of the four personal preset slots. These are initial sound recipes awaiting physical listening refinement. The ten retained wallpaper assets are unchanged.

### V5 Vietnam Beach

The eleventh built-in wallpaper is Vietnam Beach (stable ID 41), paired with Ocean Dreams. The source PNG lives in `assets/world-wallpapers/41.png`; the normal build generates the 240,000-byte landscape RGB565 file automatically. The other ten built-ins and optional custom slot remain unchanged.

### V5.2 — Animated environments

Menu → Animate cycles Off (default), Auto, Snow, Rain, Petals, Stars, Water and Day Night. Auto selects a matching lightweight effect for the retained artwork; Vietnam Beach uses water, Cozy Snowy Cabin uses snow. Effects are drawn only in the visual layer, without modifying PNG/RGB565 assets or the audio engine. The picker always shows the unanimated image. Animation mode is saved in the backward-compatible wallpaper state file. Off reduces full-screen redraw frequency to 2 Hz. Stars react subtly to output level; Day Night applies a gradual twenty-minute color cycle. The water effect is a stylized moving highlight overlay, not a geometric simulation. Rendering cost and battery savings require physical measurements. The eleven built-in wallpapers remain unchanged.

### V5 Sakura Japan

Sakura Japan is the twelfth built-in wallpaper (stable ID 42). Its original landscape PNG is converted to RGB565 during the normal build. Auto animation maps it to falling petals, and Zen Garden selects the new artwork. The previous eleven wallpaper IDs are unchanged. Animation remains opt-in via Menu → Animate → Auto.

### V0.5.0 release candidate

V5 includes four factory sounds, twelve built-in wallpapers (IDs 0–5 and 37–42), optional custom artwork, six optional animation effects, and Menu → Quick Start, a four-page guide that does not interrupt startup. Rain remains mapped to Mist Forest; Sakura Japan uses petals and Vietnam Beach uses water. The automated release workflow requires host checks, MIPS cross-compilation and package verification. Physical Q2 navigation, audio, battery, thermal and upgrade validation remain outstanding. The release is a prerelease.
