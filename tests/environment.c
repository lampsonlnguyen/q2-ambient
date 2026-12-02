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
 puts("Environment: off is unchanged, effects bounded to the viewport");return 0;
}
