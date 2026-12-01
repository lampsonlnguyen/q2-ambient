# Q2 Ambient v0.2.0-alpha

## Included

- Six parameter banks: Granular, Cathedral, Generative, Analog Tape, Mixer and Music.
- Granular sample position, spray, size and density controls.
- Diffusion network and shimmer send, reverb decay and tone controls.
- Sine, triangle, saw and pulse wavetables.
- Root key, seven scale choices and chord progression tempo.
- Auto DJ with bounded parameter random walks and a user-facing toggle.
- Four touch performance pads: root, third, fifth and seventh.
- Up to eight selectable WAV files in `.ambient/samples/`.
- PCM WAV import for mono/stereo, 8/16-bit and 8–192 kHz with conversion to the engine sample rate.
- Pixel-art wallpaper selection and custom wallpaper support.
- Backward-compatible settings/preset loading, including V2 extension handling.

## Automated validation

The release workflow requires:

1. Sanitizer-enabled DSP tests.
2. WAV save/load and resampling tests.
3. Framebuffer transform tests.
4. SDL host build and portrait interaction replay.
5. Pinned Q2 sysroot generation.
6. MIPS cross-compilation.
7. ZIP, executable, architecture, loader and card-package verification.

## Known limitations

- This is an experimental alpha, not a device-certified release.
- Physical Q2 testing is still required for orientation, touch/wheel behavior, audio quality, CPU load, underruns, thermal behavior and long-session stability.
- Shimmer is a lightweight modulated-delay approximation, not a high-quality phase-vocoder pitch shifter.
- Tape character is modeled with modulated delay, noise and saturation, not a physical tape simulation.
- WAV sample switching briefly stops and restarts the audio stream.
- The Q2's final audio quality and headroom have not yet been measured on hardware.
