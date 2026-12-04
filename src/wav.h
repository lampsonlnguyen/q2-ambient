/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_WAV_H
#define AMBIENT_WAV_H
unsigned wav_load_mono(const char *path, short *dest, unsigned cap);
unsigned wav_load_mono_rate(const char *path, short *dest, unsigned cap, unsigned output_rate);
int wav_save_stereo(const char *path, const short *data, unsigned frames);
#endif
