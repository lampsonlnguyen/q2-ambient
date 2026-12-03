/* SPDX-License-Identifier: GPL-3.0-only */
#include "wall_png.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_SIMD
#define STBI_NO_THREAD_LOCALS
#define STBI_MAX_DIMENSIONS 4096
#define STB_IMAGE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#include "vendor/stb_image.h"
#pragma GCC diagnostic pop
int wall_png_convert(const char *source,const char *target,int portrait){
 struct stat st;
 if(lstat(source,&st)||!S_ISREG(st.st_mode)||st.st_size<8||st.st_size>8*1024*1024)return 0;
 /* Never overwrite existing artwork, including malformed files. */
 if(!lstat(target,&st))return 0;
 int w,h,n;
 if(!stbi_info(source,&w,&h,&n)||w<=0||h<=0||(uint64_t)w*h>2000000)return 0;
 unsigned char *im=stbi_load(source,&w,&h,&n,4);
 if(!im)return 0;
 int dw=portrait?320:375,dh=portrait?375:320;
 int cw=w,ch=h;
 if((int64_t)w*dh>(int64_t)h*dw)cw=h*dw/dh;
 else ch=w*dh/dw;
 if(cw<1)cw=1;
 if(ch<1)ch=1;
 int ox=(w-cw)/2,oy=(h-ch)/2;
 char tmp[600];int len=snprintf(tmp,sizeof tmp,"%s.tmp.XXXXXX",target);
 if(len<0||(size_t)len>=sizeof tmp){stbi_image_free(im);return 0;}
 int fd=mkstemp(tmp);
 if(fd<0){stbi_image_free(im);return 0;}
 FILE *f=fdopen(fd,"wb");
 if(!f){close(fd);unlink(tmp);stbi_image_free(im);return 0;}
 int ok=1;
 for(int y=0;y<dh&&ok;y++){
  unsigned char row[750];
  for(int x=0;x<dw;x++){
   const unsigned char *p=im+4*((oy+y*ch/dh)*w+ox+x*cw/dw);
   unsigned a=p[3],r=p[0]*a/255,g=p[1]*a/255,b=p[2]*a/255;
   unsigned v=((r>>3)<<11)|((g>>2)<<5)|(b>>3);
   row[2*x]=(unsigned char)v;row[2*x+1]=(unsigned char)(v>>8);
  }
  ok=fwrite(row,1,(size_t)dw*2,f)==(size_t)dw*2;
 }
 if(fclose(f))ok=0;
 stbi_image_free(im);
 if(ok&&lstat(target,&st)!=0&&rename(tmp,target)==0)return 1;
 unlink(tmp);return 0;
}

/* Decode once into the opaque ARGB canvas layout, retaining all RGB bits. */
int wall_image_read(const char *source,uint32_t *out,int portrait){
 struct stat st;
 if(lstat(source,&st)||!S_ISREG(st.st_mode)||st.st_size<8||st.st_size>8*1024*1024)return 0;
 int w,h,n;
 if(!stbi_info(source,&w,&h,&n)||w<=0||h<=0||(uint64_t)w*h>2000000)return 0;
 unsigned char *im=stbi_load(source,&w,&h,&n,4);
 if(!im)return 0;
 int dw=portrait?320:375,dh=portrait?375:320,cw=w,ch=h;
 if((int64_t)w*dh>(int64_t)h*dw)cw=h*dw/dh;
 else ch=w*dh/dw;
 if(cw<1)cw=1;
 if(ch<1)ch=1;
 int ox=(w-cw)/2,oy=(h-ch)/2;
 for(int y=0;y<dh;y++)for(int x=0;x<dw;x++){
  const unsigned char *p=im+4*((oy+y*ch/dh)*w+ox+x*cw/dw);
  unsigned a=p[3];
  out[y*dw+x]=0xff000000u|((uint32_t)(p[0]*a/255)<<16)|((uint32_t)(p[1]*a/255)<<8)|(p[2]*a/255);
 }
 stbi_image_free(im);return 1;
}
int wall_image_probe(const char *source){
 struct stat st;int w,h,n;
 return !lstat(source,&st)&&S_ISREG(st.st_mode)&&st.st_size>=8&&st.st_size<=8*1024*1024&&
  stbi_info(source,&w,&h,&n)&&w>0&&h>0&&(uint64_t)w*h<=2000000;
}
