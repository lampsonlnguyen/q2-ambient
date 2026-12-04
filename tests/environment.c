/* SPDX-License-Identifier: GPL-3.0-only */
#include "environment.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static pix a[W*H],b[W*H];
int main(void){
 assert(env_effect(ENV_AUTO,39)==ENV_SNOW);
 assert(env_effect(ENV_AUTO,41)==ENV_WATER);
 assert(env_effect(ENV_AUTO,42)==ENV_PETALS);
 assert(env_effect(ENV_AUTO,6)==ENV_OFF);
 for(int i=0;i<W*H;i++)a[i]=b[i]=0xff334455u;
 env_draw(a,ENV_OFF,41,123456u,0,H,3000);assert(!memcmp(a,b,sizeof a));
 env_draw_density(a,ENV_SNOW,41,123456u,0,H,3000,0);assert(!memcmp(a,b,sizeof a));
 for(int mode=ENV_SNOW;mode<ENV_COUNT;mode++){
  memcpy(a,b,sizeof a);env_draw(a,mode,41,123456u,20,H-40,3000);
  assert(memcmp(a,b,sizeof a));
  if(mode==ENV_SNOW||mode==ENV_RAIN||mode==ENV_PETALS||mode==ENV_WATER){int changed=0;for(int i=0;i<W*H;i++)changed+=a[i]!=b[i];assert(changed>250); }assert(!memcmp(a,b,20*W*sizeof(pix)));assert(!memcmp(a+(H-20)*W,b+(H-20)*W,20*W*sizeof(pix)));
  for(int i=0;i<W*H;i++)assert((a[i]>>24)==255);
 }
 /* Stars should cover multiple pixels per sprite, twinkle over time,
  * and remain within the sky and clipped viewport. */
 memcpy(a,b,sizeof a);env_draw(a,ENV_STARS,41,600u,20,H-40,0);
 int changed=0;for(int i=0;i<W*H;i++)changed+=a[i]!=b[i];
 assert(changed>72);
 static pix later[W*H];memcpy(later,b,sizeof later);
 env_draw(later,ENV_STARS,41,1200u,20,H-40,0);
 assert(memcmp(a,later,sizeof a));
 for(int y=20+(H-40)/3+2;y<H;y++)assert(!memcmp(a+y*W,b+y*W,W*sizeof(pix)));
 memcpy(later,b,sizeof later);env_draw(later,ENV_STARS,41,600u,20,H-40,0);
 assert(!memcmp(a,later,sizeof a));
 /* A rectangular wave mask must clip both axes, even at minimum size. */
 memcpy(a,b,sizeof a);env_draw_area(a,ENV_WATER,41,600u,0,H,0,50,20,70,25,55);
 assert(memcmp(a,b,sizeof a));
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(y<H*25/100||y>=H*55/100||x<W*20/100||x>=W*70/100)assert(a[y*W+x]==b[y*W+x]);
 memcpy(a,b,sizeof a);env_draw_area(a,ENV_AUTO,41,600u,0,H,0,50,95,100,0,5);
 assert(memcmp(a,b,sizeof a));
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(y>=H*5/100||x<W*95/100)assert(a[y*W+x]==b[y*W+x]);
 /* Angled and concave polygons clip both highlights and their shadows. */
 const int polys[][8]={{10,30,85,15,95,85,5,90},{10,10,90,10,40,45,10,90}};
 wave_mask mask={0};
 for(unsigned k=0;k<sizeof polys/sizeof *polys;k++){
  assert(wave_polygon_valid(polys[k]));
  wave_mask_build(&mask,polys[k],0,H);
  memcpy(a,b,sizeof a);env_draw_mask(a,ENV_WATER,41,600u,0,H,0,100,&mask);
  assert(memcmp(a,b,sizeof a));
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(!wave_mask_has(&mask,x,y))assert(a[y*W+x]==b[y*W+x]);
 }
 const int crossed[]={0,0,100,100,100,0,0,100};
 const int flat[]={0,0,50,0,100,0,0,100};
 assert(!wave_polygon_valid(crossed));assert(!wave_polygon_valid(flat));
 wave_mask_build(&mask,crossed,0,H);assert(!mask.valid);
 /* Independent expected boundaries for a trapezoid. */
 const int trapezoid[]={25,25,75,25,100,75,0,75};
 wave_mask_build(&mask,trapezoid,0,H);
 assert(!wave_mask_has(&mask,W/2,H/4-1));assert(wave_mask_has(&mask,W/2,H/4));
 assert(!wave_mask_has(&mask,0,H/4));assert(wave_mask_has(&mask,10,H*3/4-1));
 assert(!wave_mask_has(&mask,W/2,H*3/4));
 puts("Environment: off is unchanged, effects bounded to the viewport; stars twinkle deterministically");return 0;
}
