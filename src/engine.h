/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef ENGINE_H
#define ENGINE_H
#include "groovebox.h"
enum { VOLUME, DENSITY, SPACE, WARMTH, POSITION, SPRAY, SIZE, DECAY, SHIMMER, TONE, RATE, SPREAD, LAYERS, DRIFT, WOW, FLUTTER, HISS, DRIVE, PAD_GAIN, GRAIN_GAIN, BELL_GAIN, KEY, SCALE, WAVEFORM, TEMPO, PITCH, REVERSE, ROAM, WINDOW, WIND, ENSEMBLE, LOWCUT, DIFFUSE, TIMBRE, OCTAVE, STYLE, DJ_DEPTH, COMPOSITION, PARAMS };
#define AMBIENT_DEFAULTS {28,45,65,60,35,45,60,75,25,45,45,50,50,30,30,15,0,25,60,45,30,0,0,0,50,50,0,20,50,15,15,0,55,0,50,0,50,0}
enum { NATURE_THUNDER,NATURE_RAIN,NATURE_CREEK,NATURE_WATERFALL,NATURE_BIRDS,NATURE_WIND,NATURE_CHIMES,NATURE_BELLS,NATURE_COUNT };
void ambient_nature(int effect,int volume);
int ambient_nature_load(int effect,const char *path); /* before audio starts */
int ambient_instrument_load(int index,const char *path); /* before audio starts */
unsigned ambient_instrument_recorded(void);
void ambient_init(unsigned seed);
void ambient_init_quality(unsigned seed,int quality);
unsigned ambient_quality_rate(int mode);
void ambient_param(int p, int value);
void ambient_scene(int scene);
void ambient_play(int on);
void ambient_freeze(int on);
void ambient_sleep_gain(int permille);
int ambient_meter(void);
#define AMBIENT_SAMPLE_MAX (FS*20u)
short *ambient_sample_buffer(void);
void ambient_sample_loaded(unsigned frames);
void ambient_source(int enabled);
int ambient_record_start(void);
int ambient_record_status(void);
const short *ambient_record_data(void);
void ambient_record_done(void);
enum { NOTE_ONE_SHOT, NOTE_SUSTAIN, NOTE_LOOP, NOTE_MODE_COUNT };
void ambient_note_mode(int mode,int crossfade_ms);
void ambient_note(int note);
void ambient_note_on(int note);
void ambient_note_off(int note);
void ambient_notes_off(void);
unsigned ambient_record_frames(void);
int ambient_recycle_recording(void);
void ambient_recycle_enable(int enabled);
int ambient_sample_root(void);
const char *ambient_timbre_name(int value);
void ambient_render(short *out, int frames);
int bt_gain(int v);
#endif
