/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_KEYTONE_H
#define AMBIENT_KEYTONE_H
#include <stdio.h>
#include <string.h>
/* Audio card apps own a playback route. Conservatively require the explicit
 * Click With Headphones opt-in for every route, including an unknown route.
 * Missing/malformed preferences never enable the physical buzzer. */
static inline int keytone_allowed(FILE *f){
 char line[512];int section=0,tone=0,headphones=0;
 if(!f)return 0;
 while(fgets(line,sizeof line,f)){
  char *p=line;while(*p==' '||*p=='\t')p++;
  char *end=p+strlen(p);while(end>p&&strchr(" \t\r\n",end[-1]))*--end=0;
  if(*p=='['){section=!strcmp(p,"[SYSSET]")?1:!strcmp(p,"[IPOD]")?2:0;continue;}
  char *eq=strchr(p,'=');if(!eq)continue;*eq=0;
  end=eq;while(end>p&&(end[-1]==' '||end[-1]=='\t'))*--end=0;
  char *v=eq+1;while(*v==' '||*v=='\t')v++;
  if(section==1&&!strcmp(p,"KEYTONE"))tone=!strcmp(v,"1");
  if(section==2&&!strcmp(p,"KEYTONEHP"))headphones=!strcmp(v,"1");
 }
 return !ferror(f)&&tone&&headphones;
}
#endif
