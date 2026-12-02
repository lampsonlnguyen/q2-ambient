/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_PNG_H
#define AMBIENT_PNG_H
/* Create a new RGB565 cache without modifying the original PNG. */
int wall_png_convert(const char *source,const char *target,int portrait);
#endif
