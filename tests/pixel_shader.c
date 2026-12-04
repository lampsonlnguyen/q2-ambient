/* SPDX-License-Identifier: GPL-3.0-only */
#include "pixel_shader.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static shader_work work;
static uint32_t a[375*320],b[375*320],source[375*320];
int main(void){
 for(int y=0;y<320;y++)for(int x=0;x<375;x++)source[y*375+x]=0xff000000u|((uint32_t)(x*255/374)<<16)|((uint32_t)(y*255/319)<<8)|(uint32_t)((x+y)%256);
 memcpy(a,source,sizeof a);assert(!shader_apply(a,375,320,SHADER_OFF,&work));assert(!memcmp(a,source,sizeof a));
 for(int mode=SHADER_SOFT;mode<SHADER_COUNT;mode++){
  memcpy(a,source,sizeof a);memcpy(b,source,sizeof b);
  assert(shader_apply(a,375,320,mode,&work));assert(shader_apply(b,375,320,mode,&work));assert(!memcmp(a,b,sizeof a));assert(memcmp(a,source,sizeof a));
  int size=mode==SHADER_RETRO?5:3,used=0;uint32_t colors[32];
  for(int y=0;y<320;y++)for(int x=0;x<375;x++){
   uint32_t p=a[y*375+x];assert((p>>24)==255);assert(p==a[(y/size*size)*375+x/size*size]);
   int i=0;while(i<used&&colors[i]!=p)i++;if(i==used){assert(used<(mode==SHADER_RETRO?24:32));colors[used++]=p;}
  }
  assert(used>8);
 }
 uint32_t tiny[]={0xff223344,0xff223344,0xff223344,0xff223344};
 assert(shader_apply(tiny,2,2,SHADER_SOFT,&work));for(int i=0;i<4;i++)assert(tiny[i]==0xff223344);
 assert(!shader_apply(tiny,376,2,SHADER_SOFT,&work));
 puts("Adaptive pixel shader: deterministic, palette bounded, block edges and off mode passed");
 return 0;
}
