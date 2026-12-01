/* SPDX-License-Identifier: GPL-3.0-only */
#include "orientation.h"
#include <assert.h>
#include <stdio.h>
static pix src[W*H], dst[W*(H+7)];
int main(void){
 for(unsigned y=0;y<H;y++)for(unsigned x=0;x<W;x++)src[y*W+x]=1+y*W+x;
 for(unsigned i=0;i<W*(H+7);i++)dst[i]=0xdeadbeef;
 ambient_blit(dst,H+7,src);
 assert(dst[H-1]==src[0]);
 assert(dst[(W-1)*(H+7)+H-1]==src[W-1]);
 assert(dst[0]==src[(H-1)*W]);
 assert(dst[(W-1)*(H+7)]==src[W*H-1]);
 for(unsigned x=0;x<W;x++){
  for(unsigned y=0;y<H;y++)assert(dst[x*(H+7)+H-1-y]==src[y*W+x]);
  for(unsigned p=H;p<H+7;p++)assert(dst[x*(H+7)+p]==0xdeadbeef);
 }
 puts("Q2 upright framebuffer mapping passed");
 return 0;
}
