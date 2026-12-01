/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_ENVIRONMENT_H
#define AMBIENT_ENVIRONMENT_H
#include "groovebox.h"
#include <stdint.h>
enum { ENV_OFF, ENV_AUTO, ENV_SNOW, ENV_RAIN, ENV_PETALS, ENV_STARS, ENV_WATER, ENV_DAY_NIGHT, ENV_COUNT };
static const char *const env_names[]={"OFF","AUTO","SNOW","RAIN","PETALS","STARS","WATER","DAY NIGHT"};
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
 * scene effect is bounded to 48 tiny sprites (except slow color tint). */
static inline void env_draw(pix *c,int mode,int id,uint32_t ms,int top,int h,int meter){
 if(top<0||h<16||top>=H||h>H-top)return;
 mode=env_effect(mode,id);
 if(mode<=ENV_AUTO||mode>=ENV_COUNT)return;
 uint32_t t=ms/100u;
 if(mode==ENV_DAY_NIGHT){
  unsigned cycle=(ms%1200000u)/4688u;
  unsigned a=cycle<128?cycle:256-cycle;
  a/=3;
  for(int y=top;y<top+h;y++)for(int x=0;x<W;x++)c[y*W+x]=env_mix(c[y*W+x],0xff182442u,a);
  return;
 }
 int count=mode==ENV_SNOW?40:mode==ENV_RAIN?48:mode==ENV_PETALS?24:mode==ENV_WATER?18:24;
 for(int i=0;i<count;i++){
  uint32_t u=env_hash((uint32_t)(i+1)*0x9e3779b9u+(uint32_t)id);
  int x=(int)(u%W),y=(int)((u>>12)%(unsigned)h);
  if(mode==ENV_SNOW||mode==ENV_RAIN||mode==ENV_PETALS){
   unsigned speed=mode==ENV_RAIN?9u:mode==ENV_SNOW?1u+(u&1u):1u;
   y=(int)(((unsigned)y+t*speed)%(unsigned)h);
   unsigned drift=(t+(u>>20))%48u;
   x=(x+(int)(drift<24?drift:48-drift))%W;
   if(mode==ENV_RAIN){for(int k=0;k<5;k++)env_dot(c,x-k/2,top+y+k,top,h,0xffb9d6eeu,48u+(unsigned)k*6u);}
   else if(mode==ENV_SNOW){env_dot(c,x,top+y,top,h,0xfff2f6ffu,112u);if((u&3u)==0)env_dot(c,x+1,top+y,top,h,0xffe4efffu,72u);}
   else {env_dot(c,x,top+y,top,h,0xfff5b3b9u,132u);env_dot(c,x+1,top+y+1,top,h,0xffed9aaeu,92u);}
  }else if(mode==ENV_STARS){
   y=top+y/3;unsigned a=(t+(u>>18))%24u;a=a<12?a:24-a;
   unsigned react=(unsigned)(meter>0?meter:0)/512u;if(react>48)react=48;
   env_dot(c,x,y,top,h,0xffffedc9u,20u+a*9u+react);
   if((u&15u)==0&&a>7)env_dot(c,x+1,y,top,h,0xffffedc9u,60u);
  }else{
   y=top+h*2/3+y/3;
   unsigned a=(t+(u>>17))%32u;a=a<16?a:32-a;
   x=(x+(int)(t%W))%W;
   for(int k=0;k<3+(int)(u&7u);k++)env_dot(c,x+k,y,top,h,0xffc9e5e9u,a*4u);
  }
 }
}
#endif
