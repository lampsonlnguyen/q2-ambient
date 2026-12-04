/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_KNOB_H
#define AMBIENT_KNOB_H
#include <math.h>
#include <stdint.h>

/* Small antialiased procedural control. Coverage maps are built once;
 * a frame blends only a 49x49 footprint, with no heap or image assets.
 * Pointer and arc geometry are quantized to the 101 control values. */
#define KNOB_R 24
#define KNOB_D (2*KNOB_R+1)
typedef struct { unsigned char rim,face,dot; } knob_mask_t;
static knob_mask_t knob_mask[KNOB_D*KNOB_D];
static unsigned char knob_arc[KNOB_D*KNOB_D];
static unsigned char knob_angle[KNOB_D*KNOB_D];
static int knob_ready;
static inline unsigned knob_blend(unsigned a,unsigned b,unsigned n){
 unsigned r=(((a>>16)&255)*(16-n)+((b>>16)&255)*n+8)>>4;
 unsigned g=(((a>>8)&255)*(16-n)+((b>>8)&255)*n+8)>>4;
 unsigned v=((a&255)*(16-n)+(b&255)*n+8)>>4;
 return 0xff000000u|(r<<16)|(g<<8)|v;
}
static inline void knob_prepare(void){
 if(knob_ready)return;
 float dx[11],dy[11];
 for(int i=0;i<=10;i++){float a=2.35619449f+i*.4712389f;dx[i]=cosf(a)*22;dy[i]=sinf(a)*22;}
 for(int y=-KNOB_R;y<=KNOB_R;y++)for(int x=-KNOB_R;x<=KNOB_R;x++){
  int at=(y+KNOB_R)*KNOB_D+x+KNOB_R;
  for(int sy=0;sy<4;sy++)for(int sx=0;sx<4;sx++){
   float px=x+(sx-1.5f)*.25f,py=y+(sy-1.5f)*.25f,d=px*px+py*py;
   knob_mask[at].rim+=d<=18.0f*18.0f;
   knob_mask[at].face+=d<=15.2f*15.2f;
   knob_arc[at]+=d>=10.2f*10.2f&&d<=12.5f*12.5f;
   for(int k=0;k<=10;k++){float u=px-dx[k],v=py-dy[k];if(u*u+v*v<=1.8f*1.8f){knob_mask[at].dot++;break;}}
  }
  float a=atan2f((float)y,(float)x)-2.35619449f;
  if(a<0)a+=6.28318531f;
  int v=(int)(a*100/4.71238898f+.5f);
  knob_angle[at]=(unsigned char)(v>100?255:v);
 }
 knob_ready=1;
}
static inline void knob_draw(unsigned *dst,int w,int h,int cx,int cy,int value,int active,int editing){
 (void)editing;
 if(value<0)value=0;
 if(value>100)value=100;
 knob_prepare();
 const unsigned rim=active?0xff91d9d9u:0xff858b90u;
 const unsigned face=0xff34454eu,teal=active?0xff58c9d1u:0xff327f8du;
 float a=2.35619449f+value*.0471238898f,ux=cosf(a),uy=sinf(a);
 for(int y=-KNOB_R;y<=KNOB_R;y++)for(int x=-KNOB_R;x<=KNOB_R;x++){
  if(cx+x<0||cx+x>=w||cy+y<0||cy+y>=h)continue;
  int at=(y+KNOB_R)*KNOB_D+x+KNOB_R;
  knob_mask_t m=knob_mask[at];
  if(!m.rim&&!m.dot)continue;
  unsigned *p=dst+(cy+y)*w+cx+x;
  if(m.dot)*p=knob_blend(*p,knob_angle[at]<=value?teal:0xff858b90u,m.dot);
  if(m.rim)*p=knob_blend(*p,rim,m.rim);
  if(m.face)*p=knob_blend(*p,face,m.face);
  if(value>0&&knob_angle[at]<=value&&knob_arc[at])*p=knob_blend(*p,teal,knob_arc[at]);
  /* Rounded white pointer, analytic distance to a line segment.
   * Supersample only the small bounding neighborhood of that segment. */
  float along=x*ux+y*uy,side=x*uy-y*ux;
  if(along>=-3&&along<=15&&fabsf(side)<=3){
   unsigned n=0;
   for(int sy=0;sy<4;sy++)for(int sx=0;sx<4;sx++){
    float px=x+(sx-1.5f)*.25f,py=y+(sy-1.5f)*.25f;
    float t=px*ux+py*uy;
    if(t<1)t=1;
    if(t>12)t=12;
    float dx=px-t*ux,dy=py-t*uy;
    n+=dx*dx+dy*dy<=2.1f*2.1f;
   }
   if(n)*p=knob_blend(*p,0xfffafbfbu,n);
  }
 }

}
static inline void knob_focus(unsigned *dst,int w,int h,int cx,int cy){
 /* Brighten the inner rim, not a square outline. A second teal ring
  * distinguishes editing without covering dots or nearby text. */
 for(int y=-19;y<=19;y++)for(int x=-19;x<=19;x++){
  if(cx+x<0||cx+x>=w||cy+y<0||cy+y>=h)continue;
  unsigned n=0;
  for(int sy=0;sy<4;sy++)for(int sx=0;sx<4;sx++){
   float px=x+(sx-1.5f)*.25f,py=y+(sy-1.5f)*.25f,d=px*px+py*py;
   n+=d>=16.1f*16.1f&&d<=18.1f*18.1f;
  }
  if(n){unsigned *p=dst+(cy+y)*w+cx+x;*p=knob_blend(*p,0xffe0ffffu,n);}
 }
}
#endif
