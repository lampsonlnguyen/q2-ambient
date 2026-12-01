/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_WHEEL_H
#define AMBIENT_WHEEL_H
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* Q2 Pod playback.c: 200 raw units per turn, 28 per tick at 50%.
 * Firmware forwards raw travel to card apps, not sensitivity-scaled ticks.
 * No acceleration for short lists (navigation.c SHORT_LIST_MAX=16). */
typedef struct {int carry,units;long long last;} wheel_t;
static inline int wheel_valid_pct(int pct){return pct>=10&&pct<=200&&pct%10==0?pct:50;}
static inline int wheel_read_pct(FILE *fp){
 char line[512];int section=0,pct=50;
 if(!fp)return pct;
 while(fgets(line,sizeof line,fp)){
  char *p=line;while(*p==' '||*p=='\t')p++;
  char *end=p+strlen(p);while(end>p&&(end[-1]=='\n'||end[-1]=='\r'||end[-1]==' '||end[-1]=='\t'))*--end=0;
  if(*p=='['){section=!strcmp(p,"[Q2POD]");continue;}
  if(!section)continue;
  char *eq=strchr(p,'=');if(!eq)continue;*eq=0;
  end=eq;while(end>p&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
  if(strcmp(p,"WHEELSENSITIVITY"))continue;
  p=eq+1;while(*p==' '||*p=='\t')p++;
  char *tail;long n=strtol(p,&tail,10);
  pct=(*p&&!*tail&&n>=10&&n<=200)?wheel_valid_pct((int)n):50;
 }
 return pct;
}
static inline void wheel_reset(wheel_t *w){w->carry=0;w->last=-1;}
static inline void wheel_init(wheel_t *w,int pct){pct=wheel_valid_pct(pct);w->units=(28*16*50+pct/2)/pct;wheel_reset(w);}
static inline int wheel_steps(wheel_t *w,int raw,long long now){
 if(!raw)return 0;
 if(w->last<0||now-w->last>140)w->carry=0;
 w->last=now;
 if(raw>200)raw=200;
 if(raw< -200)raw=-200;
 int d=-raw*16; /* clockwise advances */
 if((d<0&&w->carry>0)||(d>0&&w->carry<0))w->carry=0;
 w->carry+=d;int n=w->carry/w->units;w->carry%=w->units;
 return n;
}
static inline int wheel_clamp(int value,int delta,int max){value+=delta;return value<0?0:value>max?max:value;}
#endif
