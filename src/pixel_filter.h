/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_PIXEL_FILTER_H
#define AMBIENT_PIXEL_FILTER_H
#include <stdint.h>

/* Full color (0), or fixed-size RGB palettes with 16, 32, 64 or 128 possible
 * colors. Work in place: average each nonoverlapping block before writing
 * it, then quantize once per block. Dither is anchored to block coordinates,
 * never to time. No extra image buffer or per-frame processing. */
static inline int pixel_filter_valid(int size,int colors){
 return (size==2||size==3||size==4||size==6||size==8)&&
        (colors==0||colors==16||colors==32||colors==64||colors==128);
}
static inline unsigned pixel_quant(unsigned value,unsigned levels,int threshold){
 /* Nearest palette entry without dither; with dither, use a centered
  * Bayer threshold in the interval between adjacent palette levels. */
 unsigned scaled=value*(levels-1);
 unsigned base=scaled/255,rem=scaled%255;
 if(base+1<levels&&(threshold<0?rem*2u>=255u:rem*16u>(unsigned)threshold*255u+127u))base++;
 return (base*255+(levels-1)/2)/(levels-1);
}
static inline void pixel_filter(uint32_t *pixels,int w,int h,int size,int colors,int dither){
 if(!pixels||w<=0||h<=0||!pixel_filter_valid(size,colors))return;
 static const unsigned char bayer[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
 unsigned rl=colors>=32?4:2,gl=colors>=128?8:4,bl=colors>=64?4:2; /* green-weighted palette */
 for(int y=0;y<h;y+=size)for(int x=0;x<w;x+=size){
  int bw=w-x<size?w-x:size,bh=h-y<size?h-y:size;
  unsigned r=0,g=0,b=0,n=(unsigned)(bw*bh);
  for(int yy=0;yy<bh;yy++)for(int xx=0;xx<bw;xx++){
   uint32_t p=pixels[(y+yy)*w+x+xx];r+=(p>>16)&255;g+=(p>>8)&255;b+=p&255;
  }
  int t=dither?bayer[(y/size)&3][(x/size)&3]:-1;
  unsigned qr=(r+n/2)/n,qg=(g+n/2)/n,qb=(b+n/2)/n;
  if(colors){qr=pixel_quant(qr,rl,t);qg=pixel_quant(qg,gl,t);qb=pixel_quant(qb,bl,t);}
  uint32_t out=0xff000000u|(qr<<16)|(qg<<8)|qb;
  for(int yy=0;yy<bh;yy++)for(int xx=0;xx<bw;xx++)pixels[(y+yy)*w+x+xx]=out;
 }
}
#endif
