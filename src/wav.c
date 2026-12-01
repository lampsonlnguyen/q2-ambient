/* SPDX-License-Identifier: GPL-3.0-only */
#include "wav.h"
#include "groovebox.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
static unsigned u16(const unsigned char *p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static uint32_t u32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int sample(const unsigned char *p){unsigned n=u16(p);return n>=32768u?(int)n-65536:(int)n;}
static void put16(unsigned char *p,unsigned v){p[0]=v;p[1]=v>>8;}
static void put32(unsigned char *p,uint32_t v){for(int i=0;i<4;i++)p[i]=v>>(8*i);}
unsigned wav_load_mono(const char *path,short *dest,unsigned cap){
 FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned char b[16];unsigned channels=0,frames=0;int fmt=0;
 if(fread(b,1,12,f)!=12||memcmp(b,"RIFF",4)||memcmp(b+8,"WAVE",4))goto done;
 uint32_t remain=u32(b+4);if(remain<4)goto done;remain-=4;
 while(remain>=8&&fread(b,1,8,f)==8){
  uint32_t len=u32(b+4);remain-=8;
  if(len>remain||((len&1u)&&len==remain)||len>INT_MAX)break;
  if(!memcmp(b,"fmt ",4)){
   if(len<16||fread(b,1,16,f)!=16)break;
   channels=u16(b+2);
   fmt=u16(b)==1&&(channels==1||channels==2)&&u32(b+4)==FS&&u16(b+14)==16&&u16(b+12)==channels*2;
   if(fseek(f,(long)(len-16+(len&1u)),SEEK_CUR))break;
  }else if(!memcmp(b,"data",4)&&fmt){
   unsigned n=len/(channels*2);if(n>cap)n=cap;
   for(unsigned i=0;i<n;i++){
    if(fread(b,1,channels*2,f)!=channels*2){frames=0;goto done;}
    int v=sample(b);if(channels==2)v=(v+sample(b+2))/2;dest[frames++]=(short)v;
   }
   break;
  }else if(fseek(f,(long)(len+(len&1u)),SEEK_CUR))break;
  remain-=len+(len&1u);
 }
 done:fclose(f);return frames;
}
int wav_save_stereo(const char *path,const short *data,unsigned frames){
 if(!data||!frames||frames>(UINT32_MAX-36u)/4u)return 0;
 unsigned char h[44]={0};memcpy(h,"RIFF",4);put32(h+4,36u+frames*4u);memcpy(h+8,"WAVEfmt ",8);
 put32(h+16,16);put16(h+20,1);put16(h+22,2);put32(h+24,FS);put32(h+28,FS*4);put16(h+32,4);put16(h+34,16);
 memcpy(h+36,"data",4);put32(h+40,frames*4);
 FILE *f=fopen(path,"wb");if(!f)return 0;
 int ok=fwrite(h,1,sizeof h,f)==sizeof h;unsigned char b[4096];
 for(unsigned i=0;ok&&i<frames;){
  unsigned n=frames-i;if(n>1024)n=1024;
  for(unsigned j=0;j<n*2;j++)put16(b+2*j,(unsigned short)data[i*2+j]);
  ok=fwrite(b,4,n,f)==n;i+=n;
 }
 if(fflush(f)!=0)ok=0;
 if(fclose(f)!=0)ok=0;
 if(!ok)unlink(path);
 return ok;
}
