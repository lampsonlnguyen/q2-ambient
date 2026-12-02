/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_UI_LANGUAGE_H
#define AMBIENT_UI_LANGUAGE_H
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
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
/* Bounded, startup-only translation cache. Local app strings take precedence. */
#define UI_MAX_ROWS 768
#define UI_TEXT_MAX 256
typedef struct {char en[UI_TEXT_MAX],tr[UI_TEXT_MAX];} ui_row;
typedef struct {unsigned count;ui_row rows[UI_MAX_ROWS];} ui_catalog;
static inline const char *ui_lookup(const ui_catalog *cat,const char *en){
 for(unsigned i=0;i<cat->count;i++)if(!strcasecmp(cat->rows[i].en,en))return cat->rows[i].tr;
 return en;
}
static inline int ui_field(char *out,const char *in){
 size_t n=0;while(*in){unsigned char ch=(unsigned char)*in++;
 if(ch=='\\'&&*in){ch=(unsigned char)*in++;if(ch=='n'||ch=='t')return 0;}
 if(ch<32||ch==127||n>=UI_TEXT_MAX-1)return 0;
 out[n++]=(char)ch;}out[n]=0;return n>0;
}
static inline void ui_load(ui_catalog *cat,const char *path,int shared){
 struct stat st;if(stat(path,&st)||!S_ISREG(st.st_mode)||st.st_size>2*1024*1024)return;
 FILE *f=fopen(path,"r");if(!f)return;char line[2048];
 while(cat->count<UI_MAX_ROWS&&fgets(line,sizeof line,f)){
  if(!strchr(line,'\n')&&!feof(f)){int ch;while((ch=fgetc(f))!=EOF&&ch!='\n'){}continue;}
  line[strcspn(line,"\r\n")]=0;if(!*line||*line=='#')continue;
  char *en=strchr(line,'\t');if(!en)continue;*en++=0;
  char *tr=strchr(en,'\t');if(!tr)continue;*tr++=0;
  char key[UI_TEXT_MAX],english[UI_TEXT_MAX],translated[UI_TEXT_MAX];
  if(!ui_field(key,line)||!ui_field(english,en)||!ui_field(translated,tr))continue;
  if(strcmp(key,english))continue;
  /* These are display labels, never printf formats. Reject format-bearing rows. */
  if(strchr(english,'%')||strchr(translated,'%'))continue;
  if(shared&&ui_lookup(cat,english)!=english)continue;
  if(ui_lookup(cat,english)!=english)continue;
  strcpy(cat->rows[cat->count].en,english);strcpy(cat->rows[cat->count++].tr,translated);
 }fclose(f);
}
#endif
