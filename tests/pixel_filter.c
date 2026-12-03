#include "pixel_filter.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint32_t source[375*320],frame[375*320];
int main(void){
 for(int y=0;y<320;y++)for(int x=0;x<375;x++)source[y*375+x]=0xff000000u|((unsigned)(x*255/374)<<16)|((unsigned)(y*255/319)<<8)|(unsigned)((x+y)%256);
 const int sizes[]={2,3,4,6,8};
 for(int c=16;c<=128;c*=2)for(unsigned k=0;k<sizeof sizes/sizeof *sizes;k++)for(int d=0;d<=1;d++){
  int s=sizes[k];memcpy(frame,source,sizeof frame);pixel_filter(frame,375,320,s,c,d);
  uint32_t palette[128];int used=0;
  for(int y=0;y<320;y++)for(int x=0;x<375;x++){
   uint32_t p=frame[y*375+x];assert(p==frame[(y/s*s)*375+x/s*s]);assert((p>>24)==255);
   int i=0;while(i<used&&palette[i]!=p)i++;if(i==used){assert(used<c);palette[used++]=p;}
  }
  assert(used>1);assert(memcmp(frame,source,sizeof frame));
 }
 uint32_t edge[]={0xff123456,0xffabcdef,0xff123456,0xffabcdef,0xff123456,0xffabcdef};
 uint32_t original[6];memcpy(original,edge,sizeof edge);pixel_filter(edge,3,2,0,32,1);assert(!memcmp(edge,original,sizeof edge));
 pixel_filter(edge,3,2,8,32,1);for(int i=1;i<6;i++)assert(edge[i]==edge[0]);
 uint32_t full[]={0xff123456,0xff345678,0xff56789a,0xff789abc};
 pixel_filter(full,2,2,2,0,1);
 for(int i=0;i<4;i++)assert(full[i]==0xff456789);
 assert(pixel_quant(119,2,-1)==0);assert(pixel_quant(127,2,-1)==0);assert(pixel_quant(128,2,-1)==255);
 puts("Pixel filter full-color averaging, palette bounds, block edges, invalid settings passed");return 0;
}
