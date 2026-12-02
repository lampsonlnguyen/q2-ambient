/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_UI_LANGUAGE_H
#define AMBIENT_UI_LANGUAGE_H
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static inline char *ui_trim(char *s){while(*s==' '||*s=='\t')s++;size_t n=strlen(s);while(n&&strchr(" \t\r\n",s[n-1]))s[--n]=0;return s;}
static inline int ui_code_valid(const char *s){size_t n=strlen(s);if(n<2||n>11)return 0;for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||*s=='_'))return 0;return 1;}
static inline int ui_system_language(const char *config,char code[12]){
 code[0]=0;FILE *f=fopen(config,"r");if(!f)return 0;
 char line[512];int section=0;while(fgets(line,sizeof line,f)){char *p=ui_trim(line);if(*p=='['){section=!strcmp(p,"[Q2POD]");continue;}char *eq=strchr(p,'=');if(!section||!eq)continue;*eq=0;if(strcmp(ui_trim(p),"LANG"))continue;p=ui_trim(eq+1);if(ui_code_valid(p))strcpy(code,p);break;}fclose(f);
 if(!code[0])return 0;
 char path[512];const char *slash=strrchr(config,'/');int n=slash?snprintf(path,sizeof path,"%.*s/q2-lang-%s.tsv",(int)(slash-config),config,code):snprintf(path,sizeof path,"q2-lang-%s.tsv",code);
 if(n<0||(size_t)n>=sizeof path||access(path,R_OK)){code[0]=0;return 0;}return 1;
}
#endif
