/* SPDX-License-Identifier: GPL-3.0-only
 * Ambient's own pages as Q2 Pod draws its lists: the title bar, rows, a message and a pop-up, in the
 * theme's colours (look.h), sizes and fonts. Everything draws on a W x H canvas. */
#ifndef AMBIENT_PAGE_H
#define AMBIENT_PAGE_H
#include "groovebox.h"
#include "look.h"
enum { PAGE_LEFT, PAGE_CENTER, PAGE_RIGHT };
#define PAGE_MESSAGE 138
typedef struct {
 const char *label,*value; /* value: beside the label, or on a tall row the line under it */
 int opens;                /* a chevron: the row opens a page */
 int x;                    /* where the text starts; 0: the theme's place */
 int meter;                /* a slider: 1 + its 0 to 100 */
 int editing;              /* the slider's knob is shown */
} page_row_t;
void page_fonts(void);                     /* the Q2's fonts, once */
int page_top(const look_t *l);             /* the title bar's height */
int page_step(const look_t *l,int tall);   /* a row's height: one line, or two */
int page_fits(const look_t *l,int tall);   /* the rows a page holds clear of the glass */
int page_first(const look_t *l,int tall,int row); /* the first row shown with row chosen */
int page_hit(const look_t *l,int tall,int row,int count,int y); /* the row at y, or -1 */
int page_meter_value(int x);               /* what a touch at x on a slider sets; -1: not on it */
void page_bar(pix *c,const look_t *l,const char *title);
/* A list; chosen -1: none is, only text to read. */
void page_list(pix *c,const look_t *l,const char *title,int tall,const page_row_t *rows,int count,int chosen);
void page_note(pix *c,const look_t *l,const char *s); /* what an empty page says */
void page_message(pix *c,const look_t *l,int y,const char *s); /* the firmware's toast; it has it at PAGE_MESSAGE */
void page_volume(pix *c,const look_t *l,int percent);
void page_popup(pix *c,const look_t *l,const char *title,const char *const *items,int n,int chosen);
int page_popup_hit(const look_t *l,int n,int x,int y); /* the choice there, or -1 */
/* s in the box from x to x+w, around y's line px high, shortened to fit. */
void page_text(pix *c,const look_t *l,int x,int y,int w,const char *s,int px,int bold,int align,unsigned rgb);
void page_chevron(pix *c,const look_t *l,int x,int y,int right,unsigned rgb);
#endif
