/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_PIXEL_SHADER_H
#define AMBIENT_PIXEL_SHADER_H
#include <stdint.h>
/* Offline-style raster shader: fixed, bounded working grid, histogram-derived
 * palette, edge-aware sampling, restrained dithering. No audio-thread work. */
enum { SHADER_OFF, SHADER_SOFT, SHADER_RETRO, SHADER_NIGHT, SHADER_COUNT };
static const char *const shader_names[]={"Off","Soft Pixel","Retro Pixel","Night Pixel"};
#define SHADER_MAX_W 375
#define SHADER_MAX_H 375
#define SHADER_GRID 128
typedef struct {uint8_t r,g,b;} shader_rgb;
typedef struct {unsigned count,r,g,b;} shader_bin;
typedef struct {
 shader_rgb grid[SHADER_GRID*SHADER_GRID];
 shader_bin hist[4096];
 shader_rgb palette[32];
} shader_work;
static inline unsigned shader_luma(shader_rgb c){return (77u*c.r+150u*c.g+29u*c.b)>>8;}
static inline int shader_clamp(int x){return x<0?0:x>255?255:x;}
static inline unsigned shader_distance(shader_rgb a,shader_rgb b){
 int r=(int)a.r-b.r,g=(int)a.g-b.g,z=(int)a.b-b.b;
 return (unsigned)(2*r*r+4*g*g+3*z*z);
}
static inline shader_rgb shader_read(uint32_t p){return (shader_rgb){(uint8_t)(p>>16),(uint8_t)(p>>8),(uint8_t)p};}
static inline shader_rgb shader_grade(shader_rgb c,int mode){
 if(mode==SHADER_SOFT)return c;
 int l=(int)shader_luma(c),r=c.r,g=c.g,b=c.b;
 if(mode==SHADER_RETRO){
  r=l+(r-l)*5/4;g=l+(g-l)*5/4;b=l+(b-l)*5/4;
  r=(r-128)*9/8+132;g=(g-128)*9/8+128;b=(b-128)*9/8+124;
 }else{
  r=r*7/8;g=g*15/16;b=b*15/16+9;
 }
 return (shader_rgb){shader_clamp(r),shader_clamp(g),shader_clamp(b)};
}
static inline int shader_apply(uint32_t *pixels,int w,int h,int mode,shader_work *s){
 if(!pixels||!s||w<1||h<1||w>SHADER_MAX_W||h>SHADER_MAX_H||mode<=SHADER_OFF||mode>=SHADER_COUNT)return 0;
 int block=mode==SHADER_RETRO?5:3,gw=(w+block-1)/block,gh=(h+block-1)/block;
 if(gw>SHADER_GRID||gh>SHADER_GRID)return 0;
 for(int i=0;i<4096;i++)s->hist[i]=(shader_bin){0,0,0,0};
 /* A block uses its center as an anchor. Average nearby colors, but avoid
  * merging strongly dissimilar foreground/background at silhouette edges. */
 for(int y=0;y<gh;y++)for(int x=0;x<gw;x++){
  int x0=x*block,y0=y*block,bw=w-x0<block?w-x0:block,bh=h-y0<block?h-y0:block;
  shader_rgb anchor=shader_read(pixels[(y0+bh/2)*w+x0+bw/2]);
  unsigned r=0,g=0,b=0,n=0;
  for(int j=0;j<bh;j++)for(int i=0;i<bw;i++){
   shader_rgb p=shader_read(pixels[(y0+j)*w+x0+i]);
   unsigned weight=shader_distance(anchor,p)<12000u?3u:1u;
   r+=p.r*weight;g+=p.g*weight;b+=p.b*weight;n+=weight;
  }
  shader_rgb c=shader_grade((shader_rgb){r/n,g/n,b/n},mode);
  s->grid[y*gw+x]=c;
  unsigned bin=((unsigned)(c.r>>4)<<8)|((unsigned)(c.g>>4)<<4)|(c.b>>4);
  shader_bin *v=&s->hist[bin];v->count++;v->r+=c.r;v->g+=c.g;v->b+=c.b;
 }
 /* Weighted farthest-point palette: the first entry is the dominant
  * color; subsequent entries balance population and distance. This avoids
  * the unnatural RGB cube palette of the removed basic filter. */
 unsigned chosen=0,used=0,limit=mode==SHADER_RETRO?24u:32u;
 for(unsigned k=0;k<limit;k++){
  uint64_t best=0;unsigned idx=0;
  for(unsigned i=0;i<4096;i++){
   shader_bin v=s->hist[i];if(!v.count)continue;
   shader_rgb c={v.r/v.count,v.g/v.count,v.b/v.count};
   unsigned dist=1;
   if(used){dist=UINT32_MAX;for(unsigned j=0;j<used;j++){unsigned z=shader_distance(c,s->palette[j]);if(z<dist)dist=z;}}
   uint64_t score=(uint64_t)v.count*dist;
   if(score>best){best=score;idx=i;}
  }
  if(!best)break;
  shader_bin v=s->hist[idx];s->palette[used++]=(shader_rgb){v.r/v.count,v.g/v.count,v.b/v.count};s->hist[idx].count=0;chosen=idx;
 }
 (void)chosen;
 if(!used)return 0;
 static const int8_t bayer[4][4]={{-8,0,-6,2},{4,-4,6,-2},{-5,3,-7,1},{7,-1,5,-3}};
 for(int y=0;y<gh;y++)for(int x=0;x<gw;x++){
  shader_rgb c=s->grid[y*gw+x];unsigned nearest=0,second=0,da=UINT32_MAX,db=UINT32_MAX;
  for(unsigned k=0;k<used;k++){unsigned z=shader_distance(c,s->palette[k]);if(z<da){db=da;second=nearest;da=z;nearest=k;}else if(z<db){db=z;second=k;}}
  /* Dither only between close candidates, never across strong edges. */
  if(mode==SHADER_RETRO&&used>1&&da>100u&&db<da+1800u&&bayer[y&3][x&3]>4)nearest=second;
  shader_rgb p=s->palette[nearest];
  /* Darken subtle interior edge pixels rather than creating a thick black
   * outline. Keep colors in the learned palette. */
  if(mode!=SHADER_SOFT&&x>0&&y>0){
   unsigned l=shader_luma(c),a=shader_luma(s->grid[y*gw+x-1]),b=shader_luma(s->grid[(y-1)*gw+x]);
   if(a>l+45u||b>l+45u){
    shader_rgb shade={(uint8_t)(p.r*7/8),(uint8_t)(p.g*7/8),(uint8_t)(p.b*7/8)};
    unsigned best=UINT32_MAX;
    for(unsigned k=0;k<used;k++){unsigned z=shader_distance(shade,s->palette[k]);if(z<best){best=z;nearest=k;}}
    p=s->palette[nearest];
   }
  }
  uint32_t out=0xff000000u|((uint32_t)p.r<<16)|((uint32_t)p.g<<8)|p.b;
  for(int j=y*block;j<h&&j<(y+1)*block;j++)for(int i=x*block;i<w&&i<(x+1)*block;i++)pixels[j*w+i]=out;
 }
 return 1;
}
#endif
