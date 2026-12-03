/* SPDX-License-Identifier: GPL-3.0-only
 * Q2 Pod's look, for the pages Ambient paints itself: the theme, its accent, Light Mode and the card
 * theme, read and turned into colours as the firmware does it (q2-pod's patch/theme_engine.c,
 * patch/card_theme.c and patch/offsets.inc ACCENTS). Scenery and dials keep their own colours. */
#ifndef AMBIENT_LOOK_H
#define AMBIENT_LOOK_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
enum { LOOK_MINIMAL, LOOK_CLASSIC, LOOK_MODERN, LOOK_CLASSIC_MODERN, LOOK_THEMES };
typedef struct {
 int theme, accent, light, round;
 unsigned page, ink, dim;                     /* the paper, a row's text, its second line */
 unsigned bar, bar_line;                      /* the title bar and its last row */
 unsigned pick, pick_top, pick_ink, pick_dim; /* the chosen row: its fill, first line and text */
 unsigned rest, on;                           /* a slider's track and what is filled */
 unsigned toast;                              /* a message's box; its text is ink */
 int pop;                                     /* a pop-up's shape: LOOK_MINIMAL, LOOK_MODERN or LOOK_CLASSIC */
 unsigned pop_box, pop_frame, pop_title, pop_text, pop_pick, pop_pick_text;
} look_t;
static inline int look_classic(const look_t *l){return l->theme&1;}

/* [IPOD] key: a whole number below n in at most three digits, else def. */
static inline int look_value(FILE *f,const char *key,int n,int def){
 char line[512];int section=0;
 if(!f)return def;
 rewind(f);
 while(fgets(line,sizeof line,f)){
  char *p=line+strspn(line," \t"),*end=p+strlen(p);
  while(end>p&&strchr(" \t\r\n",end[-1]))*--end=0;
  if(*p=='['){section=!strcasecmp(p,"[IPOD]");continue;}
  char *eq=strchr(p,'=');if(!section||!eq)continue;
  char *v=eq+1+strspn(eq+1," \t");
  do *eq=0;while(eq>p&&(*--eq==' '||*eq=='\t'));
  if(strcasecmp(p,key))continue;
  size_t digits=strspn(v,"0123456789");
  return digits&&digits<4&&!v[digits]&&atoi(v)<n?atoi(v):def;
 }
 return def;
}
/* Light Mode: 1 on, 2 Auto, light from 7:00 to 18:59. */
static inline int look_light(int mode,int hour){return mode==1||(mode==2&&hour>=7&&hour<19);}

static inline unsigned look_mix(unsigned a,unsigned b,int j,int n){
 unsigned c=0;
 for(int s=0;s<24;s+=8)c|=(unsigned)(((int)(a>>s&255)*(n-j)+(int)(b>>s&255)*j)/n)<<s;
 return c;
}
static inline int look_luma(unsigned c){return (int)(((c>>16)*299+(c>>8&255)*587+(c&255)*114)/1000);}
static inline int look_neutral(unsigned c){
 int hi=0,lo=255;
 for(int s=0;s<24;s+=8){int v=(int)(c>>s&255);if(v>hi)hi=v;if(v<lo)lo=v;}
 return hi-lo<=16;
}
/* A grey as the page shows it: black is the paper, white the ink. A hue stays. */
static inline unsigned look_flip(const look_t *l,unsigned c){
 unsigned out=0;
 if(!look_neutral(c))return c;
 for(int s=0;s<24;s+=8){int p=(int)(l->page>>s&255);out|=(unsigned)(p+(int)(c>>s&255)*((int)(l->ink&255)-p)/255)<<s;}
 return out;
}
/* c a sixteenth at a time toward black or white, until its luminance is past limit, in 1/10000. */
static inline unsigned look_readable(unsigned c,unsigned to,unsigned limit){
 static const unsigned weight[3]={2126,7152,722};
 for(;;){
  unsigned lum=0;
  for(int k=0;k<3;k++){unsigned v=c>>(16-8*k)&255;lum+=weight[k]*(v*v*(1020+v)/1275);}
  if(to?lum>=limit*255*255:lum<=limit*255*255)return c;
  c=look_mix(c,to,1,16);
 }
}
static inline int look_hex(const char *s,unsigned *rgb){
 unsigned v=0;
 for(int i=0;i<6;i++){
  int c=s[i],d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
  if(d<0)return 0;
  v=v<<4|(unsigned)d;
 }
 *rgb=v;return 1;
}
/* The card theme's accent and page colour, each kept when it sets one: the last "accent #rrggbb" and
 * "color bg #rrggbb". Refused whole unless it runs from its first line to its "end". */
static inline void look_card(const char *path,unsigned *accent,int *has_accent,unsigned *page,int *has_page){
 static char text[16385];
 FILE *f=fopen(path,"rb");if(!f)return;
 size_t n=fread(text,1,sizeof text,f);int ok=!ferror(f)&&n<sizeof text;fclose(f);
 if(!ok)return;
 text[n]=0;
 char *p=strncmp(text,"\xef\xbb\xbf",3)?text:text+3;
 if(strlen(text)!=n||strncmp(p,"q2theme 1",9))return;
 p+=9;p+=*p=='\r';if(*p!='\n')return;
 unsigned a=0,b=0;int has_a=0,has_b=0,ended=0;
 for(char *next;*++p;p=next){
  size_t len=strcspn(p,"\n");next=p+len;
  if(len&&p[len-1]=='\r')len--;
  if(len)ended=len==3&&!strncmp(p,"end",3);
  if(len==14&&!strncmp(p,"accent #",8)&&look_hex(p+8,&a))has_a=1;
  if(len==16&&!strncmp(p,"color bg #",10)&&look_hex(p+10,&b))has_b=1;
  if(!*next)break;
 }
 if(!ended)return;
 if(has_a){*accent=a;*has_accent=1;}
 if(has_b){*page=b;*has_page=1;}
}
/* Q2_POPUP: "<style> <box> <frame> <title> <text> <pick> <pick_text>", as Q2 Pod hands it to a run.
 * Classic's gradients after it aren't read, as Ambient's pop-up is flat. Colours of the other half
 * aren't taken: Auto has turned the pages since. */
static inline void look_popup(look_t *l,const char *s){
 static const char *const styles[]={"minimal ","modern ","classic "};
 static const int shapes[]={LOOK_MINIMAL,LOOK_MODERN,LOOK_CLASSIC};
 unsigned c[6];
 for(int k=0;s&&k<3;k++){
  size_t n=strlen(styles[k]);if(strncmp(s,styles[k],n))continue;
  for(int i=0;i<6;i++){
   const char *at=s+n+7*i;
   if(strnlen(at,7)<6||!look_hex(at,&c[i])||(at[6]!=' '&&(at[6]||i<5)))return;
  }
  if((look_luma(c[2])<look_luma(c[0]))!=l->light)return;
  l->pop=shapes[k];l->pop_box=c[0];l->pop_frame=c[1];l->pop_title=c[2];l->pop_text=c[3];l->pop_pick_text=c[5];
  if(k<2)l->pop_pick=c[4]; /* Classic's is the middle of a band: here the rows' one colour */
  return;
 }
}
/* config: config.ini; card: the card theme's copy; popup: $Q2_POPUP, or NULL. What is missing or
 * malformed is the firmware's default. */
static inline look_t look_read(const char *config,const char *card,const char *popup,int hour){
 /* ACCENTS by stored value: the chosen row, its first line (the light tone), and what is on (the red
  * tone) where the row's colour isn't it. Ivory is Minimal's card; Classic Blue a stop of its band. */
 static const unsigned accents[11][3]={{0x424242,0x555555,0xd8d8d8},{0xe8123f,0xeb2f56,0xff1448},{0x13838d,0x30929b,0x30929b},
  {0x8c732c,0x9a8446,0x9a8446},{0x2a6ad8,0x447cdd,0x447cdd},{0xc45400,0xcb681e,0xcb681e},{0x903868,0x9d4f7a,0x9d4f7a},
  {0xeeeeec,0xeeeeec,0xd8d8d8},{0x647f34,0x778e4c,0x778e4c},{0x007dde,0x007dde,0x207cde},{0xffbbdd,0xffbbdd,0xffb6de}};
 static const char *const keys[LOOK_THEMES]={"MINIMAL_ACCENT","CLASSIC_LIGHT_ACCENT","ACCENT","CLASSIC_LIGHT_ACCENT"};
 static const int preset[LOOK_THEMES]={0,9,0,9};
 static const unsigned offered[LOOK_THEMES]={0x5ff,0x77f,0x57f,0x77f}; /* bit v: accent v is in the theme's list */
 look_t l={0};
 FILE *f=fopen(config,"r");
 l.theme=look_value(f,"THEME",LOOK_THEMES,LOOK_MINIMAL);
 l.accent=look_value(f,keys[l.theme],11,preset[l.theme]);
 if(!(offered[l.theme]>>l.accent&1))l.accent=preset[l.theme];
 l.light=look_light(look_value(f,"LIGHT",3,0),hour);
 int classic=look_classic(&l),modern=l.theme==LOOK_MODERN;
 l.round=!classic&&look_value(f,"ROUNDED",2,!modern);
 if(f)fclose(f);

 unsigned top=accents[l.accent][0],high=accents[l.accent][1],red=accents[l.accent][2],page=0;int own=0,paper=0;
 if(!classic)look_card(card,&top,&own,&page,&paper);
 if(own){top=look_readable(top,0,2900);high=look_mix(top,0xffffff,12,100);red=0xd8d8d8;}
 if(paper){l.light=look_luma(page)>=125;page=look_readable(page,l.light?0xffffff:0,l.light?5830:700);}
 l.page=paper?page:!l.light?0:classic?0xffffff:0xf4f4f4;
 l.ink=!l.light?0xffffff:classic?0:0x161616;
 l.dim=look_flip(&l,classic?0x949294:modern?0xaaaaaa:0x8c8c8c);
 l.rest=paper?look_flip(&l,0x2c2c2c):l.light?0xe9e9ec:0x2c2c2e;
 l.toast=look_flip(&l,0x2b2b2b);
 /* Classic's bar is flat here: the middle of the light half's gloss. */
 l.bar=classic?l.light?0xcecbce:0x1c1c1c:modern&&l.light&&!paper?0xdedede:l.page;
 l.bar_line=!classic?l.bar:l.light?0x5a595a:0x333333;

 /* A grey card turns with the page; on a pale one (Ivory, Pink) the text is dark. */
 int grey=!classic&&look_neutral(top),pale=look_luma(top)>160;
 l.pick=grey?look_flip(&l,top):top;
 l.pick_top=!modern?l.pick:grey?look_flip(&l,high):high;
 l.pick_ink=pale?grey?look_flip(&l,0x171717):0x171717:grey?l.ink:0xffffff;
 l.pick_dim=pale?grey?look_flip(&l,0x484848):0x171717:classic?0xffffff:grey?look_flip(&l,0xaaaaaa):0xaaaaaa;
 l.on=classic||look_neutral(top)?look_flip(&l,red):top;

 l.pop=classic?LOOK_CLASSIC:l.theme;
 l.pop_box=modern?look_flip(&l,0x1c1c1c):l.page;
 l.pop_frame=classic?l.bar_line:look_flip(&l,modern?0x3a3a3a:0x4a4a4a);
 l.pop_title=l.ink;l.pop_text=classic?l.ink:l.dim;
 l.pop_pick=l.pop?l.pick:l.ink;l.pop_pick_text=l.pop?l.pick_ink:l.ink;
 look_popup(&l,popup);
 return l;
}
#endif
