# Q2 Ambient

An independent ambient instrument for the Shanling Q2 running [Q2 Pod](https://github.com/DiamondBond/q2-pod). Based on music engine from Groovebox. 

<!-- q2-readme-screenshots -->
## Screenshots

Actual 375 × 320 app UI captured from the host renderer replay (2026-12-11).

<p align="center">
  <img src="docs/screenshots/controls.png" width="240" alt="Instrument controls">
  <img src="docs/screenshots/ambient.png" width="240" alt="Ambient display">
  <img src="docs/screenshots/live-pad.png" width="240" alt="Live pads">
</p>

<!-- /q2-readme-screenshots -->

## Installation

Install Ambient through Q2 Pod's App Store when available, or extract the entire `ambient.zip` at the SD card root. Open Library → Apps → Ambient. Back up personal files before updating. Q2 Pod 1.9.6 or newer is the intended baseline. Releases are experimental until verified on physical hardware.

## Features and controls

- Nine banks of 36 sound controls, evolving harmony, granular synthesis, original instrument models, reverb, shimmer, analog tape effects, Auto DJ, live pads and retrospective recording.
- Scroll the clickwheel to navigate all knobs across banks. Press Centre to enter adjustment, scroll to change the value, and press Centre again to finish. Tap a knob to adjust it; double-tap to reset it. Menu → Lock Selected protects a parameter from automated changes.
- Short Return opens the menu from the main screen, backs out of menus or leaves adjustment; hold Return to save and exit. Centre still plays a chord note in Live Mode.
- Tap Menu in the upper-right corner to open the menu for quick controls, presets, samples, recording, sleep timer, quality, wallpapers and Quick Start.
- Brightness is in Advanced → Settings. Select it with the wheel, press Centre to edit, scroll to adjust, then press Centre or Return to leave adjustment. Touching the slider also sets its value. On the wallpaper the wheel sets Ambient's own volume, subject to the startup system gain. Brightness uses a writable Linux backlight sysfs device when available, with a 5% adjustment floor; unsupported devices report unavailable. The firmware may restore its own brightness setting on exit. Physical Q2 compatibility is not yet verified.
- Menus and messages follow Q2 Pod's theme, accent, Light Mode and card theme, in its fonts. Scenery, dials and wallpapers keep their own look.
- Tap artwork to hide controls; tap again to restore. Controls also hide after 20 seconds of listening.
- FREEZE holds progression, AUTO controls automatic scene changes, PLAY/PAUSE controls transport. Live Mode offers four note pads; Tape View displays twelve dials per category.
- Sleep timer: Off, 15, 30, 60 or 120 minutes; fades during the final minute, then pauses playback.
- Wheel sensitivity and click feedback follow Q2 Pod preferences, with conservative headphone-click handling.

Use low hardware volume initially. Menu quality selects Eco (22.05 kHz), Balanced (32 kHz) or High (44.1 kHz); restart to apply. All modes output 44.1 kHz. Battery savings and audio performance have not yet been measured on hardware.

## Sounds and sharing

Menu → Factory Sounds offers Zen Garden, Deep Space, Rainy Evening and Ocean Dreams. Factory sounds retain master volume and locked parameters, disable automatic changes, and leave personal preset files untouched.

Four personal preset slots remain available through Save Preset and Load Preset. The app saves current sound settings periodically and on normal exit.

For portable recipes:

1. Select Menu → Export Sound to create a numbered `SOUND001.txt` (or next unused number) in `.ambient/shared/`.
2. Share the file with another user.
3. To import, copy a recipe to `.ambient/shared/import.txt` and select Menu → Import Sound.

The versioned Q2AMBIENT1 format contains scene and sound parameters, not audio assets. Import validates the complete recipe before applying it, preserves master volume and locked parameters, and never overwrites personal preset slots. Local WAV sources are not carried across; import selects the live/built-in source and disables automatic evolution. Export uses unused filenames.

## Samples and instrument packs

The legacy sample browser supports up to eight WAV files in `.ambient/samples/`, with `.ambient/sample.wav` as a fallback. Use Source and Sample in the menu to select them.

For named instrument packs, create folders as follows:

```text
.ambient/
  instruments/
    Soft Piano/
      instrument.wav
    Tibetan Bowl/
      instrument.wav
    Warm Strings/
      instrument.wav
```

Restart Ambient and open Menu → Instrument Packs. Browse using the wheel or Previous/Next, select with Centre or touch, and cancel with Return. Up to 16 named folders are discovered at startup; names may contain letters, numbers, spaces, hyphens and underscores (maximum 31 characters). Use only recordings you own or are licensed to share; include a license and attribution alongside distributed packs.

Each pack contains one `instrument.wav`, at most 32 MiB. Supported WAV formats are mono/stereo PCM 8/16/24/32-bit or IEEE float 32-bit, 8–192 kHz. The loader resamples to 44.1 kHz and retains up to 20 seconds of mono audio. It stages the decoded sample in approximately 1.7 MiB of temporary RAM, validates it before stopping the audio stream, then replaces the active sample and restarts audio. Invalid files do not replace the active instrument. Single-note pitch detection is automatic but may be unreliable for complex sounds. Switching can briefly interrupt audio; packs are single-sample grain instruments, not multisampled keyboard instruments. Pack selection is session-local; the pack filename is not embedded in personal or shared recipes.

Menu → Save Last 20 Seconds exports recent stereo output to `.ambient/recordings/`. Recording I/O stays outside the audio callback.

## Simplified controls

The main menu has seven entries: Presets, Visualizer, Wallpapers, Sleep Timer, Advanced, Guide and Download More Wallpapers. Presets opens a graphical factory gallery and four personal slots, each with Load and Save; saving over a saved slot asks first. Advanced groups the original sound design, performance, recording and settings controls (including brightness); Return goes up one level, and from the main menu back to the screen it was opened on. Tap the left or right arrow on the main artwork or swipe horizontally to browse wallpapers directly. This selects Manual wallpaper mode. The fifth bottom dial controls animation on every normal sound page: tap it or navigate to it with the wheel, then turn the wheel to choose an effect. Centre exits edit mode. Tape View retains its original four-column layout. Snow, rain, petals and water have larger, brighter animated particles.

## Saved settings

Ambient remembers the last selected wallpaper by filename, animation, wallpaper rotation mode, sound parameters, volume, quality, selected control, sound page, personal preset slot, playback and freeze state, Auto and Auto DJ settings, Live/Tape view, locked controls, and selected sample/instrument by name. Settings are saved after changes settle, periodically, and on normal exit. Missing instruments fall back safely. Sleep timers, active notes, open menus and in-progress recordings are not resumed. Brightness remains controlled by the device's system backlight rather than overriding the current system setting on every launch.

## Wallpapers

Ambient discovers installed artwork automatically. There is no fixed list of included wallpapers. The picker displays the filename stem (without the extension). Menu → Wall opens a preview; scroll, press Centre to confirm, Return to cancel. Advanced → Wallpaper Mode offers Manual, Rotate, Random and Match Mood.

Advanced → Settings → Animation offers Off (default), Auto, Snow, Rain, Petals, Stars, Water and Day Night. Auto matches built-in scenery; Mist Forest uses rain, Sakura Japan petals, Vietnam Beach water, Cozy Snowy Cabin snow. Off saves redraw work. The picker displays unanimated artwork.

Legacy slots 0–5 and optional `wallpapers/custom.rgb565` use 320 × 375 little-endian RGB565. Other files and user pack slots use 375 × 320 RGB565. All files are 240,000 bytes. Only one image is loaded at a time. Only valid files actually present on the SD card are selectable; removed IDs do not appear unless their files are reinstalled. Preserve existing user files when updating.


### Drop-in wallpapers

Copy any PNG or landscape RGB565 file to `.ambient/wallpapers/` on the SD card. Ambient scans the folder at startup and whenever you open the wallpaper picker. PNGs are decoded locally and center-cropped to fit 375 × 320 with nearest-neighbor sampling; a matching `.rgb565` cache is written next to each PNG. The original PNG stays intact and existing RGB565 files are never overwritten. Delete an old RGB565 cache before replacing its PNG. Delete both files to remove an imported wallpaper. PNG limits: 8 MiB compressed, 2 million pixels, at most 4096 pixels per dimension. Invalid files are skipped. The legacy numeric filenames 0–6 and custom.rgb565 retain portrait orientation; use other names for new landscape artwork. Up to 128 valid wallpapers are listed, with packaged wallpapers first, then on-device additions, sorted by numeric ID and filename within each group; existing legacy wallpaper packs remain supported. Rotate/Random use all discovered wallpapers, and Match Mood selects its preferred legacy ID only if present. The selected filename persists across catalog changes. No firmware change or Python installation on the player is needed.

### Custom wallpaper packs

Install up to 16 additional landscape wallpapers using fixed numeric directories 100–115:

```text
.ambient/
  wallpaper-packs/
    100/
      wallpaper.rgb565
      name.txt
    101/
      wallpaper.rgb565
      name.txt
```

Each `wallpaper.rgb565` must be 375 × 320, row-major little-endian RGB565, exactly 240,000 bytes. Optional `name.txt` contains one name of up to 31 ASCII letters, digits, spaces, hyphens, underscores or ampersands. Missing/invalid names fall back to the slot number. Restart and browse in Menu → Wall. Slots persist by filename and stable ID; missing slots fall back to the first available wallpaper. Packs participate in Rotate/Random; manually choose an animation (Auto has no custom mapping). No built-in files are replaced. Share only appropriately licensed artwork.

For legacy custom artwork, use `python3 tools/wallpaper.py photo.png /path/to/sd/.ambient/wallpapers/custom.rgb565`. For landscape packs, use Pillow to resize/crop to 375 × 320 and encode little-endian RGB565 without transposing.

### Adding wallpaper artwork to releases

Place a PNG or RGB565 image anywhere under the repository's `assets/` tree (prefer `assets/world-wallpapers/` for new PNGs). Use a descriptive filename such as `Hoi An.png`. The build discovers files recursively and packages them in `.ambient/wallpapers/` and generates a matching RGB565 file for each PNG without a preconverted counterpart. The app creates missing RGB565 caches at launch and on opening the picker. Existing RGB565 files take precedence. Filenames must be unique across asset folders (case-insensitive); the build rejects duplicate filenames rather than silently overwriting artwork. Old numeric names remain valid and retain their legacy animation/rotation behavior. No source catalog, name manifest or build list needs updating.

## Build

Install clang, lld, zip, Python 3, Pillow and SDL2 development headers. Use a matching Q2 MIPS nan2008 sysroot from stock firmware or the repository's pinned sysroot script.

```sh
sh tools/sysroot.sh
make SYSROOT=/path/to/sysroot
make check
make host
python3 tests/wallpapers.py
```

The installation archive is `dist/ambient.zip`. Host keys: Enter, Backspace, Space, [ and ]; mouse and scroll wheel. Escape exits. CI runs portable checks, host simulation, MIPS cross-compilation and package verification.

## Remaining roadmap

Only unfinished work is listed below. Implemented features are described in the usage sections above; implementation is not equivalent to hardware validation.

| Milestone | Remaining work |
|---|---|

| V7 | Menu/control refinements, quick-control hardware validation, relaxation and playback improvements |

### Future milestones

- USB/Bluetooth MIDI and network MIDI (including RTP-MIDI) are deferred beyond V6. Investigate existing Linux interfaces and hardware support without firmware modifications before implementation. MIDI is not a V6 release requirement.

Outstanding validation and refinement:

- Verify shared sound import/export and instrument/wallpaper packs, malformed input rejection, upgrade compatibility and memory usage.
- Measure physical Q2 CPU, render deadlines, underruns, thermal behavior and battery life in each quality mode; optimize measured bottlenecks.
- Validate wired, Bluetooth and USB audio, launch/exit/resume, recording, touch, display, wheel, menu navigation and long listening sessions.
- Evaluate multisampled instruments, further headroom/limiting and pitch-shift/shimmer quality, musical phrases and chapter transitions; retain bounded memory and no real-time heap or filesystem I/O.
- Expand factory sounds as appropriate and refine them through listening tests.
- Native Quick Settings remains research-only: no firmware changes are permitted. The existing fullscreen gameview handoff supports Now Playing only after audio is relinquished, not native Quick Settings while Ambient retains audio. Preserve fullscreen rendering and playback; do not claim compatibility unless an existing supported API is found.
- Verify all automated gates before publishing a prerelease. A stable release additionally requires physical-device validation.

## Credits and license

Q2 platform, SDL host adapter, ALSA backend and startup adapted from DiamondBond/q2-groovebox; original notices retained. See CREDITS.md and LICENSE. Original DSP and artwork are independently implemented; no proprietary Startide material is included.

### System language
Ambient reads the active shared `/mnt/data/q2-lang-<code>.tsv` language pack from q2-langs. Missing labels and unsupported glyphs fall back to English. No app-local translation tables are shipped.

### Shared wallpaper packs

Install the standalone [Q2 Wallpapers](https://github.com/lampsonlnguyen/q2-wallpapers) card app to download collections. Ambient discovers completed packs under `/mnt/mmc/lockscreenimage/packs/` on launch and when the wallpaper picker opens. Native lock-screen images at the root of `lockscreenimage` are ignored. Shared packs remain on the card when either app is updated; Ambient never writes into them. Existing bundled and private wallpapers continue to work. Up to 512 wallpapers are selectable.

### Wallpaper collections and favorites

In the wallpaper picker, press Play/Pause or tap the filter line to cycle All, Favourites, Downloaded, Built-in and installed collections. Centre confirms the selected image and filter; Return cancels both. Manual browsing and Rotate/Random modes use the selected filter. Match Mood remains independent. Favorites are read from the shared `.favorites.tsv` file created by Q2 Wallpapers. Empty filters do not rotate; select All or a nonempty collection to resume. The filter is saved across launches.

### Shared RGBA8888 wallpapers

Ambient accepts store-managed `.rgba8888` files (375 × 320, 480,000 bytes, row-major RGBA, opaque alpha) alongside legacy `.rgb565` packs. Full 8-bit RGB is retained in the existing 32-bit render buffer. No extra full-frame buffer is allocated. Favorites and collection filters work across formats. Firmware custom lock-screen PNG/JPEG remains decoded through the image loader.

### Download more wallpapers

The Ambient menu includes **Download More Wallpapers**. Firmware with the `wallpaperjump` capability starts Wallpapers if installed, or opens the native App Store if not. Ambient saves state, stops audio, restores the display and exits before the firmware starts the destination. Older firmware instead displays the appropriate Library navigation hint. Direct execution is intentionally avoided because Q2 Pod owns card-game input and audio routing. Firmware support is proposed on the `wallpaper-handoff` branch of lampsonlnguyen/q2-pod.

### Animation controls

The Animation page has Type, Density, Speed and Interval knobs, plus two switches: Auto Wall enables timed wallpaper rotation; Random selects random rather than sequential rotation. Both support touch or clickwheel selection and Centre. Old pixel-art settings are ignored and original artwork is displayed.

To close Ambient, choose **Exit** at the bottom of the main menu. Hold Return remains an alternative. Both save the current session and wallpaper settings before returning to Q2 Pod.

### Water wave area

On the Animation page, select Water (or Auto when it resolves to Water). Select Type and hold Centre, or tap the hint above the knobs, to open Wave Area. Drag any of the four numbered corner handles freely in two dimensions. Previous/Next selects a vertex, Play/Pause switches between X and Y, and the wheel fine-tunes the selected axis. Centre or Save commits the polygon; Return or Cancel discards edits. Self-intersecting or collapsed shapes are rejected. Concave polygons are supported. Each wallpaper remembers its own four vertices; existing rectangular settings are migrated automatically when saved. New wallpapers default to the bottom third across the entire width. Rotation pauses while the editor is open.

### Nature Sounds

Menu → Advanced → Sound Design → Nature Sounds provides eight independent 0–100 volume controls. Zero disables an effect. Rainfall, Flowing Creek, Waterfall and Wind are continuous; Mild Thunder, Birdsong, Wind Chimes and Bells occur occasionally with randomized gaps. Mix multiple effects with the existing music. The procedural layer needs no downloaded audio, respects master volume, pause and sleep fade, and saves its settings separately from musical presets in the session. Existing sessions start with all nature sounds off.

The sound, animation and tape screens share an iPod-inspired rounded Menu button with theme-aware light/dark shading and native-font centered lettering. Its touch target and Return shortcut are unchanged.

### Pixel Shader

Menu → Advanced → Settings → Pixel Shader cycles Off, Soft Pixel, Retro Pixel and Night Pixel. Selecting a style returns to the artwork. The shader uses edge-aware block sampling and an image-derived palette (24–32 colors), with restrained ordered dithering in Retro and subtle silhouette contrast. It runs on wallpaper decode, not each render frame; the cached frame is reused by animations. Off restores the original source without changing files. The setting persists globally; old PIXELART settings remain ignored. This is a procedural raster effect, not AI-generated pixel art.

### Screen Off

Double-press Centre within 500 ms on the artwork or ordinary controls, or choose Screen Off in the main menu. Audio continues. Ambient clears the display and requests FBIOBLANK power-down, matching stock's framebuffer operation. If unavailable, it tries a writable backlight brightness (restored on wake), then firmware dim (when supported) plus a black frame as a fallback, not guaranteed physical power-down. A new key press, wheel movement or touch wakes without invoking its normal action. No root permission is requested. Normal exit restores the display. Hardware validation is required.

### Opening Wallpapers from Ambient

Download More Wallpapers hosts the installed `.wallpapers/q2-wallpapers` directly, using the Emu Hub input-relay model. Ambient saves preferences and stops ALSA, waits for the child while forwarding raw firmware input, then rescans artwork and resumes its audio and UI. No firmware patch is required for an installed Wallpapers app. A missing app still requires the native App Store; firmware advertising `wallpaperjump` opens it automatically, otherwise Ambient displays the manual navigation hint. Hold Return to close an unresponsive hosted app; firmware termination of Ambient also ends its child. Physical device validation is required.

### Recorded nature ambience

All eight nature effects support local 22.05 kHz mono PCM recordings. Rain, creek, waterfall and wind use crossfaded loops; thunder, birds, chimes and bells play with independent randomized gaps. Missing recordings fall back to the original procedural effects. No downloads or file reads in the audio callback. Sample storage is bounded to about 4.04 MiB for eight 12-second clips, plus existing engine buffers. See CREDITS.md for source licenses.

### Runtime optimization

Nature audio is skipped at block level when all effects are disabled and their fades have settled. With recorded clips, procedural noise/filter generation is skipped unless an active effect actually needs it. Each clip is decoded directly to 22.05 kHz and allocated at its actual length, rather than reserving eight maximum-length buffers. Artwork rows use bulk copies when no transition is active, inactive animations skip their draw pass, and the input loop wakes at pending Centre/Return deadlines. These changes preserve quality settings and do not alter recording format or existing controls. Device CPU and battery measurements are pending.

### Sampled instrument bank (TinySoundFont)

Ambient can load optional host-rendered General MIDI SoundFont patches from `.ambient/instruments/builtin/`. The existing granular synthesis, automatic composition, tuning and effects are unchanged; each optional patch replaces its existing two-second mono C4 buffer. No full SoundFont or synth library is loaded on the Q2. Missing patches retain their original procedural sounds. Rain and Ocean remain procedural instrument textures; separate Nature Sounds have their own recordings.

On a desktop with curl and a C compiler, obtain a GM `.sf2` and its license, then run `make instrument-bank SF2=/path/bank.sf2 SF2_LICENSE=/path/license.txt`. Copy `dist/.ambient/instruments/builtin/` to the installed `.ambient/instruments/` directory, or run `make` to include it in a locally built package. Only redistribute samples if their source license permits it. The pinned MIT TinySoundFont renderer is used at preparation time, not playback time. GM patches approximate the existing instrument names; e.g. acoustic grand is not necessarily felt piano.

Official packages now build the sampled bank automatically from Ubuntu 24.04's FluidR3 GM (`fluid-soundfont-gm` 3.1-5.3). Install that package on the build host (or supply `SF2` and `SF2_LICENSE`), then run `make`. The ten patches total 1,764,000 PCM bytes before ZIP compression and reuse existing instrument memory. General MIDI approximations are not dedicated felt-piano, bowl or chime recordings. Rain and Ocean keep their procedural timbres.
