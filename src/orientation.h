/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_ORIENTATION_H
#define AMBIENT_ORIENTATION_H
#include "groovebox.h"
/* Same clockwise framebuffer mapping as q2-groovebox.
 * Logical (x,y) becomes physical (H-1-y,x). */
static inline void ambient_blit(pix *dst, unsigned stride, const pix *src) {
    for (unsigned x=0;x<W;++x)
        for (unsigned y=0;y<H;++y)
            dst[x*stride+H-1-y]=src[y*W+x];
}
#endif
