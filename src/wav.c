/* SPDX-License-Identifier: GPL-3.0-only */
#include "wav.h"
#include "groovebox.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#include <unistd.h>
static unsigned u16(const unsigned char *p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static uint32_t u32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put16(unsigned char *p,unsigned v){p[0]=v;p[1]=v>>8;}
static void put32(unsigned char *p,uint32_t v){for(int i=0;i<4;i++)p[i]=v>>(8*i);}
static int decode(const unsigned char *p,unsigned bits,int format){
 if(format==3){uint32_t u=u32(p);float x;memcpy(&x,&u,sizeof x);if(!isfinite(x))return 0;if(x>=1.f)return 32767;if(x<=-1.f)return -32768;return (int)(x*32768.f);}
 if(bits==8)return ((int)p[0]-128)*256;
 if(bits==16)return (int)(int16_t)u16(p);
 /* Keep the high sixteen signed bits, without signed left-shift overflow. */
 return (int)(int16_t)u16(p+bits/8-2);
}
static int read_frame(FILE *f,unsigned channels,unsigned bits,int format,short *out){
 unsigned char b[8];unsigned bytes=bits/8,n=channels*bytes;
 if(fread(b,1,n,f)!=n)return 0;
 int a=decode(b,bits,format);
 *out=(short)(channels==1?a:(a+decode(b+bytes,bits,format))/2);return 1;
}
unsigned wav_load_mono_rate(const char *path,short *dest,unsigned cap,unsigned output_rate){
 if(!path||!dest||!cap||output_rate<8000||output_rate>192000)return 0;
 FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned char b[16];unsigned channels=0,rate=0,bits=0,align=0;
 uint32_t remain=0,data_len=0;long data_pos=-1;int format=0,ok=0;
 if(fread(b,1,12,f)!=12||memcmp(b,"RIFF",4)||memcmp(b+8,"WAVE",4))goto done;
 remain=u32(b+4);if(remain<4)goto done;remain-=4;
 while(remain>=8){
  if(fread(b,1,8,f)!=8)goto done;
  remain-=8;uint32_t len=u32(b+4);
  if((uint64_t)len+(len&1u)>remain||len>INT_MAX)goto done;
  if(!memcmp(b,"fmt ",4)){
   if(len<16||fread(b,1,16,f)!=16)goto done;
   format=u16(b);channels=u16(b+2);rate=u32(b+4);align=u16(b+12);bits=u16(b+14);
   if(fseek(f,(long)(len-16+(len&1u)),SEEK_CUR))goto done;
  }else if(!memcmp(b,"data",4)){
   data_pos=ftell(f);data_len=len;
   if(fseek(f,(long)(len+(len&1u)),SEEK_CUR))goto done;
  }else if(fseek(f,(long)(len+(len&1u)),SEEK_CUR))goto done;
  remain-=len+(len&1u);
  if(data_pos>=0&&format)break;
 }
 if(data_pos<0||(channels!=1&&channels!=2)||
    !((format==1&&(bits==8||bits==16||bits==24||bits==32))||(format==3&&bits==32))||rate<8000||rate>192000||
    align!=channels*(bits/8)||!align)goto done;
 if(data_len%align||fseek(f,0,SEEK_END))goto done;
 long file_end=ftell(f);if(file_end<data_pos||(uint64_t)(file_end-data_pos)<data_len)goto done;
 uint64_t src_frames=data_len/align;
 if(!src_frames||fseek(f,data_pos,SEEK_SET))goto done;
 uint64_t out_frames=(src_frames*output_rate+rate-1u)/rate;
 if(out_frames>cap)out_frames=cap;
 short current=0,next=0;
 if(!read_frame(f,channels,bits,format,&current))goto done;
 if(src_frames>1){if(!read_frame(f,channels,bits,format,&next))goto done;}else next=current;
 uint64_t current_index=0;
 for(uint64_t j=0;j<out_frames;j++){
  uint64_t num=j*(uint64_t)rate,index=num/output_rate,rem=num%output_rate;
  if(index>=src_frames)break;
  while(current_index<index){
   current=next;current_index++;
   if(current_index+1<src_frames){if(!read_frame(f,channels,bits,format,&next))goto done;}
   else next=current;
  }
  float frac=(float)rem/(float)output_rate;
  dest[j]=(short)(current+(next-current)*frac);
  ok=(int)(j+1);
 }
 done:fclose(f);return (unsigned)ok;
}
unsigned wav_load_mono(const char *path,short *dest,unsigned cap){return wav_load_mono_rate(path,dest,cap,FS);}
int wav_save_stereo(const char *path,const short *data,unsigned frames){
 if(!data||!frames||frames>(UINT32_MAX-36u)/4u)return 0;
 unsigned char h[44]={0};memcpy(h,"RIFF",4);put32(h+4,36u+frames*4u);memcpy(h+8,"WAVEfmt ",8);
 put32(h+16,16);put16(h+20,1);put16(h+22,2);put32(h+24,FS);put32(h+28,FS*4);put16(h+32,4);put16(h+34,16);
 memcpy(h+36,"data",4);put32(h+40,frames*4);
 FILE *f=fopen(path,"wb");if(!f)return 0;
 int good=fwrite(h,1,sizeof h,f)==sizeof h;unsigned char b[4096];
 for(unsigned i=0;good&&i<frames;){
  unsigned n=frames-i;if(n>1024)n=1024;
  for(unsigned j=0;j<n*2;j++)put16(b+2*j,(unsigned short)data[i*2+j]);
  good=fwrite(b,4,n,f)==n;i+=n;
 }
 if(fflush(f)!=0)good=0;
 if(fclose(f)!=0)good=0;
 if(!good)unlink(path);
 return good;
}
