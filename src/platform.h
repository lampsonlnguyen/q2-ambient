/* Adapted for Q2 Ambient, 2026-11-30. */
/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Diamond Bond
 * What the device and the host window both provide. */
#ifndef PLATFORM_H
#define PLATFORM_H
#include <stddef.h>
#include "groovebox.h"
typedef struct {
    char kind, what; /* 'k' d|u, 'w', 't' d|m|u, or 0 for none; 'q' = quit asked (TERM) */
    int a, b;        /* key or wheel delta or x, y */
} event_t;
int plat_open(int argc, char **argv);       /* screen + input; 0 on failure */
int plat_wait(int ms, event_t *e);          /* next event, or 0 after ms */
void plat_show(const pix *canvas);          /* W x H to the screen */
int plat_screen_power(int on); /* framebuffer blank/unblank; 1 on success */
int plat_screen_dim(int on); /* firmware's lowest-lit-level fallback */
void plat_close(void);
int plat_wallpapers(void); /* run installed Wallpapers, relay input, wait for exit */
long long plat_ms(void);                    /* monotonic */
const char *plat_dir(void);                 /* the binary's folder, for kits and projects */
int wallpapers_program(char *out, size_t cap); /* main.c: Wallpapers' program, root or .q2/apps */
const char *plat_media(void);               /* the card's root: Load browses it, exports land in it */
int plat_audio_start(void (*render)(short *stereo, int frames)); /* argv-chosen output; 0 on failure */
void plat_audio_stop(void);
int plat_underruns(void);
int plat_audio_load(void); /* sampled DSP wall time as percent of period */
int plat_audio_peak(void); /* maximum measured render load */
int plat_audio_late(void); /* render callbacks exceeding their deadline */
int plat_wheel_pct(void);
void plat_wheel_click(void);
int plat_start_gain(void);                  /* unity, or hciplayer's curve for argv[2] on BT/USB */
#endif
