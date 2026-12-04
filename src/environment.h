/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_ENVIRONMENT_H
#define AMBIENT_ENVIRONMENT_H
#include "groovebox.h"
#include <stdint.h>
#include "wave_polygon.h"
enum { ENV_OFF, ENV_AUTO, ENV_SNOW, ENV_RAIN, ENV_PETALS, ENV_STARS, ENV_WATER, ENV_DAY_NIGHT, ENV_COUNT };
static const char *const env_names[]={"Off","Auto","Snow","Rain","Petals","Stars","Water","Day Night"};
static inline int env_effect(int mode,int id){
 if(mode!=ENV_AUTO)return mode;
 switch(id){
 case 39:case 2:return ENV_SNOW;
 case 4:return ENV_RAIN;
 case 3:case 37:case 42:return ENV_PETALS;
 case 1:case 41:return ENV_WATER;
 case 38:case 0:return ENV_STARS;
 case 5:case 40:return ENV_DAY_NIGHT;
 default:return ENV_OFF;
 }
}
static inline uint32_t env_hash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
static inline pix env_mix(pix a,pix b,unsigned alpha){
 unsigned inv=256-alpha;
 return 0xff000000u|((((a>>16&255)*inv+(b>>16&255)*alpha)>>8)<<16)|((((a>>8&255)*inv+(b>>8&255)*alpha)>>8)<<8)|(((a&255)*inv+(b&255)*alpha)>>8);
}
static inline void env_dot(pix *c,int x,int y,int top,int h,pix color,unsigned alpha){
 if(x>=0&&x<W&&y>=top&&y<top+h)c[y*W+x]=env_mix(c[y*W+x],color,alpha);
}
/* No random-state mutation, heap allocation, I/O or floating point. A full
 * scene effect is bounded to 72 small sprites (except slow color tint). */
static inline void env_draw_mask(pix *c,int mode,int id,uint32_t ms,int top,int h,int meter,int density,const wave_mask *mask){
 if(density<=0)return;
 if(density>100)density=100;
 if(top<0||h<16||top>=H||h>H-top)return;
 mode=env_effect(mode,id);
 if(mode<=ENV_AUTO||mode>=ENV_COUNT)return;
 int wx=0,ww=W;
 if(mode==ENV_WATER){
  if(!mask||!mask->valid)return;
  wx=mask->xmin;ww=mask->xmax-wx;top=mask->ymin;h=mask->ymax-top;
  if(h<1||ww<1)return;
 }
 uint32_t t=ms/60u;
 if(mode==ENV_DAY_NIGHT){
  unsigned cycle=(ms%1200000u)/4688u;
  unsigned a=cycle<128?cycle:256-cycle;
  a=a*(unsigned)density/150u;
  for(int y=top;y<top+h;y++)for(int x=0;x<W;x++)c[y*W+x]=env_mix(c[y*W+x],0xff182442u,a);
  return;
 }
 int count=mode==ENV_SNOW?64:mode==ENV_RAIN?72:mode==ENV_PETALS?44:mode==ENV_WATER?32:24;
 count=(count*density+49)/50;if(count>72)count=72;
 for(int i=0;i<count;i++){
  uint32_t u=env_hash((uint32_t)(i+1)*0x9e3779b9u+(uint32_t)id);
  int x=(int)(u%W),y=(int)((u>>12)%(unsigned)h);
  if(mode==ENV_SNOW||mode==ENV_RAIN||mode==ENV_PETALS){
   unsigned speed=mode==ENV_RAIN?12u+(u&7u):mode==ENV_SNOW?1u+(u&1u):2u;
   y=(int)(((unsigned)y+t*speed)%(unsigned)h);
   unsigned drift=(t+(u>>20))%48u;
   x=(x+(int)(drift<24?drift:48-drift))%W;
   if(mode==ENV_RAIN){int len=10+(int)(u&7u);for(int k=0;k<len;k++){unsigned a=105u+(unsigned)k*7u;env_dot(c,x-k/4,top+y+k,top,h,0xffc3e5ffu,a);if((u&3u)==0)env_dot(c,x-k/4+1,top+y+k,top,h,0xffa6c8e9u,a/2);}}
   else if(mode==ENV_SNOW){int r=1+(int)(u%3u);for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++)if(dx*dx+dy*dy<=r*r)env_dot(c,x+dx,top+y+dy,top,h,0xfff5f8ffu,dx==0&&dy==0?245u:180u);}
   else {int tilt=(int)((t+u)%5u)-2;for(int dy=-2;dy<=2;dy++)for(int dx=-3;dx<=3;dx++)if(dx*dx+2*dy*dy<=10)env_dot(c,x+dx+tilt*dy/2,top+y+dy,top,h,dy<0?0xffffd3dfu:0xffed89b1u,dy==0?230u:185u);}
  }else if(mode==ENV_STARS){
   /* Stable positions, independently phased brightness and gentle glints.
    * A bright core plus soft axial rays reads clearly on the Q2 panel. */
   y=top+y/3;
   unsigned period=18u+((u>>5)&15u);
   unsigned phase=(ms/60u+(u>>18))%period;
   unsigned rise=phase<period-phase?phase:period-phase;
   unsigned pulse=rise*256u/(period/2u);
   unsigned glow=pulse*pulse/256u;
   unsigned react=(unsigned)(meter>0?meter:0)/512u;if(react>32)react=32;
   unsigned a=45u+glow*178u/256u+react;
   pix ink=(u&4u)?0xffffedc9u:0xffe6efffu;
   env_dot(c,x,y,top,h,ink,a);
   for(int k=-1;k<=1;k+=2){
    env_dot(c,x+k,y,top,h,ink,a/2u);
    env_dot(c,x,y+k,top,h,ink,a/2u);
    if(glow>125u&&(u&3u)==0){
     env_dot(c,x+2*k,y,top,h,ink,a/5u);
     env_dot(c,x,y+2*k,top,h,ink,a/5u);
    }
   }
  }else{
   y=top+y;x=(int)(u%(unsigned)ww);
   unsigned a=(t+(u>>17))%48u;a=a<24?a:48-a;
   x=(x+(int)(t%(unsigned)ww))%ww;
   int length=16+(int)(u%25u);
   for(int k=0;k<length;k++){
    int wave=(k+(int)(t%24u))%24;wave=wave<12?wave:24-wave;
    int yy=y+wave/3;unsigned opacity=(65u+a*6u)*(unsigned)(length-k)/(unsigned)length;
    int px=wx+(x+k)%ww;
    if(wave_mask_has(mask,px,yy))env_dot(c,px,yy,top,h,0xffd5f5f7u,opacity);
    if(wave_mask_has(mask,px,yy+1))env_dot(c,px,yy+1,top,h,0xff73c8d4u,opacity/2);
   }
  }
 }
}
static inline void env_draw_area(pix *c,int mode,int id,uint32_t ms,int top,int h,int meter,int density,int left,int right,int start,int end){
 if(env_effect(mode,id)!=ENV_WATER){env_draw_mask(c,mode,id,ms,top,h,meter,density,0);return;}
 if(left<0||right>100||left>right-5||start<0||end>100||start>end-5){left=0;right=100;start=67;end=100;}
 int p[8];wave_rectangle(p,left,right,start,end);wave_mask mask={0};
 wave_mask_build(&mask,p,top,h);env_draw_mask(c,mode,id,ms,top,h,meter,density,&mask);
}
static inline void env_draw_density(pix *c,int mode,int id,uint32_t ms,int top,int h,int meter,int density){env_draw_area(c,mode,id,ms,top,h,meter,density,0,100,67,100);}
static inline void env_draw(pix *c,int mode,int id,uint32_t ms,int top,int h,int meter){env_draw_density(c,mode,id,ms,top,h,meter,50);}
#endif
