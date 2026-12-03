/* SPDX-License-Identifier: GPL-3.0-only */
#include "look.h"
#include <assert.h>
#include <unistd.h>
static char config[]="/tmp/ambient-look-XXXXXX",card[]="/tmp/ambient-card-XXXXXX";
static void put(const char *path,const char *text,size_t n){FILE *f=fopen(path,"wb");assert(f&&fwrite(text,1,n,f)==n&&!fclose(f));}
static look_t at(int hour,const char *text){put(config,text,strlen(text));return look_read(config,card,NULL,hour);}
static look_t look(const char *text){return at(12,text);}
static look_t themed(const char *text,size_t n){put(card,text,n);return look("[IPOD]\nTHEME=2\n");}
/* a theme's every colour, as the firmware works them out */
static void colours(const char *text,unsigned *want){
 look_t l=look(text);
 unsigned got[]={l.page,l.ink,l.dim,l.bar,l.bar_line,l.pick,l.pick_top,l.pick_ink,l.pick_dim,l.rest,l.on,l.toast,l.pop_box,l.pop_frame,l.pop_title,l.pop_text,l.pop_pick};
 for(size_t i=0;i<sizeof got/sizeof *got;i++)if(got[i]!=want[i]){printf("%s%zu: %06x, not %06x\n",text,i,got[i],want[i]);assert(0);}
}
#define COLOURS(text,...) colours("[IPOD]\n" text,(unsigned[17]){__VA_ARGS__})
static int plain(look_t l){return l.page==0&&l.pick==0x424242;}
int main(void){
 look_t l=look_read("/nonexistent","/nonexistent",NULL,12);
 assert(l.theme==LOOK_MINIMAL&&l.accent==0&&!l.light&&l.round&&l.page==0&&l.ink==0xffffff&&l.pick==0x424242&&l.pick_ink==0xffffff);
 close(mkstemp(config));close(mkstemp(card));
 /* the four themes and their own accents */
 l=look("[IPOD]\nTHEME=0\nMINIMAL_ACCENT=4\nACCENT=1\nCLASSIC_LIGHT_ACCENT=2\n");assert(l.theme==0&&l.pick==0x2a6ad8&&l.round);
 l=look("[IPOD]\nTHEME=1\nMINIMAL_ACCENT=4\nACCENT=1\nCLASSIC_LIGHT_ACCENT=2\n");assert(look_classic(&l)&&l.pick==0x13838d&&!l.round);
 l=look("[IPOD]\nTHEME=2\nMINIMAL_ACCENT=4\nACCENT=1\nCLASSIC_LIGHT_ACCENT=2\n");assert(l.theme==2&&l.pick==0xe8123f&&l.pick_top==0xeb2f56&&!l.round);
 l=look("[IPOD]\nTHEME=3\nMINIMAL_ACCENT=4\nACCENT=1\nCLASSIC_LIGHT_ACCENT=2\n");assert(look_classic(&l)&&l.pick==0x13838d);
 l=look("[IPOD]\nTHEME=1\n");assert(l.pick==0x007dde&&l.pick_ink==0xffffff&&l.bar==0x1c1c1c);
 /* what each theme offers: Ivory is Minimal's, Classic Blue Classic's, Pink everyone's */
 assert(look("[IPOD]\nMINIMAL_ACCENT=7\n").accent==7&&look("[IPOD]\nMINIMAL_ACCENT=9\n").accent==0);
 assert(look("[IPOD]\nTHEME=2\nACCENT=7\n").accent==0&&look("[IPOD]\nTHEME=2\nACCENT=9\n").accent==0);
 assert(look("[IPOD]\nTHEME=1\nCLASSIC_LIGHT_ACCENT=7\n").accent==9&&look("[IPOD]\nTHEME=3\nCLASSIC_LIGHT_ACCENT=9\n").accent==9);
 for(int theme=0;theme<4;theme++)for(int accent=0;accent<11;accent++){
  char text[160];snprintf(text,sizeof text,"[IPOD]\nTHEME=%d\nMINIMAL_ACCENT=%d\nACCENT=%d\nCLASSIC_LIGHT_ACCENT=%d\n",theme,accent,accent,accent);
  l=look(text);int blue=accent==9&&!(theme&1),ivory=accent==7&&theme;
  assert(l.accent==(blue||ivory?theme&1?9:0:accent));
  if(accent==10)assert(l.pick==0xffbbdd&&l.pick_ink==0x171717);
 }
 l=look("[IPOD]\nMINIMAL_ACCENT=7\n");assert(l.pick==0xeeeeec&&l.pick_ink==0x171717);
 COLOURS("THEME=0\n",0,0xffffff,0x8c8c8c,0,0,0x424242,0x424242,0xffffff,0xaaaaaa,0x2c2c2e,0xd8d8d8,0x2b2b2b,0,0x4a4a4a,0xffffff,0x8c8c8c,0xffffff);
 COLOURS("THEME=0\nLIGHT=1\n",0xf4f4f4,0x161616,0x7b7b7b,0xf4f4f4,0xf4f4f4,0xbbbbbb,0xbbbbbb,0x161616,0x606060,0xe9e9ec,0x383838,0xcfcfcf,0xf4f4f4,0xb4b4b4,0x161616,0x7b7b7b,0x161616);
 COLOURS("THEME=2\nACCENT=4\n",0,0xffffff,0xaaaaaa,0,0,0x2a6ad8,0x447cdd,0xffffff,0xaaaaaa,0x2c2c2e,0x2a6ad8,0x2b2b2b,0x1c1c1c,0x3a3a3a,0xffffff,0xaaaaaa,0x2a6ad8);
 COLOURS("THEME=2\nACCENT=4\nLIGHT=1\n",0xf4f4f4,0x161616,0x606060,0xdedede,0xdedede,0x2a6ad8,0x447cdd,0xffffff,0xaaaaaa,0xe9e9ec,0x2a6ad8,0xcfcfcf,0xdcdcdc,0xc2c2c2,0x161616,0x606060,0x2a6ad8);
 COLOURS("THEME=1\n",0,0xffffff,0x949294,0x1c1c1c,0x333333,0x007dde,0x007dde,0xffffff,0xffffff,0x2c2c2e,0x207cde,0x2b2b2b,0,0x333333,0xffffff,0xffffff,0x007dde);
 COLOURS("THEME=3\nLIGHT=1\n",0xffffff,0,0x6b6d6b,0xcecbce,0x5a595a,0x007dde,0x007dde,0xffffff,0xffffff,0xe9e9ec,0x207cde,0xd4d4d4,0xffffff,0x5a595a,0,0,0x007dde);
 l=look("[IPOD]\nMINIMAL_ACCENT=1\n");assert(l.pick_top==l.pick); /* the lighter first line is Modern's */
 assert(look_neutral(0x102020)&&!look_neutral(0x102021));
 /* Light Mode: off, on and Auto's hours; a grey card turns with the page */
 l=look("[IPOD]\nLIGHT=1\n");assert(l.light&&l.page==0xf4f4f4&&l.ink==0x161616&&l.pick==0xbbbbbb&&l.pick_ink==0x161616);
 l=look("[IPOD]\nLIGHT=1\nMINIMAL_ACCENT=4\n");assert(l.pick==0x2a6ad8&&l.pick_ink==0xffffff);
 l=look("[IPOD]\nLIGHT=1\nTHEME=2\n");assert(l.bar==0xdedede&&l.page==0xf4f4f4);
 l=look("[IPOD]\nLIGHT=1\nTHEME=3\n");assert(l.page==0xffffff&&l.ink==0&&l.pick_ink==0xffffff);
 assert(!at(6,"[IPOD]\nLIGHT=2\n").light&&at(7,"[IPOD]\nLIGHT=2\n").light&&at(18,"[IPOD]\nLIGHT=2\n").light&&!at(19,"[IPOD]\nLIGHT=2\n").light);
 /* Rounded Corners: Minimal has it on, Modern off, Classic none */
 assert(!look("[IPOD]\nROUNDED=0\n").round&&look("[IPOD]\nTHEME=2\nROUNDED=1\n").round&&!look("[IPOD]\nTHEME=1\nROUNDED=1\n").round);
 /* malformed values are the defaults; another section's are not read */
 assert(look("[IPOD]\nTHEME=4\n").theme==0&&look("[IPOD]\nTHEME=1x\n").theme==0&&look("[IPOD]\nTHEME=-1\n").theme==0&&look("[IPOD]\nTHEME=0001\n").theme==0&&look("[IPOD]\nTHEME=\n").theme==0);
 assert(look("[SYSSET]\nTHEME=2\n[OTHER]\nTHEME=3\n").theme==0&&look("THEME=2\n").theme==0);
 assert(look("[SYSSET]\nTHEME=2\n\n [IPOD] \r\n THEME = 1 \r\n").theme==1);
 assert(!look("[IPOD]\nLIGHT=3\n").light&&look("[IPOD]\nMINIMAL_ACCENT=11\n").accent==0);
 assert(look("\0\xff[[[=").theme==0);
 /* the card theme: Minimal and Modern, whole or not at all */
#define THEMED(text) themed(text,sizeof text-1)
 l=THEMED("q2theme 1\nname Aubergine\naccent #C04A8A\ncolor bg #1e1226\nend\n");
 assert(l.page==0x1e1226&&l.bar==0x1e1226&&l.ink==0xffffff&&l.pick==0xc04a8a&&l.pick_top==0xc75f98&&l.pick_ink==0xffffff);
 assert(look("[IPOD]\nLIGHT=1\n").page==0x1e1226&&!look("[IPOD]\nLIGHT=1\n").light);
 assert(look("[IPOD]\nTHEME=1\n").page==0&&look("[IPOD]\nTHEME=3\n").pick==0x007dde);
 l=THEMED("\xef\xbb\xbfq2theme 1\r\naccent #112233\r\naccent #c04a8a\r\nend\r\n\r\n");assert(l.page==0&&l.pick==0xc04a8a);
 l=THEMED("q2theme 1\ncolor bg #ffeecc\nend\n");assert(l.light&&l.page==0xffeecc&&l.ink==0x161616&&l.bar==0xffeecc&&l.pick==look_flip(&l,0x424242));
 l=THEMED("q2theme 1\naccent #ffcc00\ncolor bg #808080\nend\n");assert(l.light&&l.pick==0xab8800&&l.pick_top==0xb5961e&&l.page==0xc9c9c9);
 l=THEMED("q2theme 1\naccent #505050\ncolor bg #7c7c7c\nend\n");assert(!l.light&&l.page==0x474747&&l.on==look_flip(&l,0xd8d8d8)&&l.rest==look_flip(&l,0x2c2c2c));
 l=THEMED("q2theme 1\ncolor bg #1e1226\nend\n");assert(l.dim==0xb4b0b6&&l.bar==0x1e1226);
 assert(plain(THEMED("q2theme 1\naccent #c04a8a\nend\n\0more"))&&plain(THEMED("q2theme 1\naccent #c04a8a\nEnd\n")));
 assert(plain(THEMED("q2theme 2\naccent #c04a8a\nend\n")));
 assert(plain(THEMED("q2theme 1\naccent #c04a8a\n")));
 assert(plain(THEMED("q2theme 1\naccent #c04a8a\nend\nmore\n")));
 assert(plain(THEMED("q2theme 1\naccent #c04a8a\n\0\nend\n")));
 assert(plain(THEMED("q2theme 1\naccent #c04a8\naccent #c04a8ag\ncolor bg #1e122\nend\n")));
 static char big[16385];memset(big,'\n',sizeof big);memcpy(big,"q2theme 1\naccent #c04a8a",24);memcpy(big+16381,"end",3);
 assert(themed(big,16384).pick==0xc04a8a&&plain(themed(big,16385)));
 unlink(card);
 /* the pop-up it is handed, else the theme's own */
 l=look_read(config,card,"modern 010203 0a0b0c 112233 445566 778899 aabbcc",12);
 assert(l.pop==LOOK_MODERN&&l.pop_box==0x010203&&l.pop_frame==0x0a0b0c&&l.pop_title==0x112233&&l.pop_text==0x445566&&l.pop_pick==0x778899&&l.pop_pick_text==0xaabbcc);
 l=look_read(config,card,"classic 010203 0a0b0c 112233 445566 778899 aabbcc 111111 222222",12);assert(l.pop==LOOK_CLASSIC&&l.pop_pick_text==0xaabbcc&&l.pop_pick!=0x778899);
 l=look("[IPOD]\nTHEME=2\n");look_t k=l;
 look_popup(&l,"modern 010203 0a0b0c");assert(!memcmp(&l,&k,sizeof l));
 look_popup(&l,"glass 010203 0a0b0c 112233 445566 778899 aabbcc");assert(!memcmp(&l,&k,sizeof l));
 look_popup(&l,"modern eeeeee 0a0b0c 112233 445566 778899 aabbcc");assert(!memcmp(&l,&k,sizeof l)); /* the light half's */
 assert(look("[IPOD]\nTHEME=3\n").pop==LOOK_CLASSIC&&look("[IPOD]\nTHEME=0\n").pop==LOOK_MINIMAL);
 /* what is on: the theme's, or the red tone under Classic */
 assert(look("[IPOD]\nTHEME=1\n").on==0x207cde&&look("[IPOD]\nTHEME=1\nCLASSIC_LIGHT_ACCENT=1\n").on==0xff1448&&look("[IPOD]\nTHEME=1\nCLASSIC_LIGHT_ACCENT=0\nLIGHT=1\n").on==0x272727);
 assert(look("[IPOD]\nTHEME=2\nACCENT=1\n").on==0xe8123f&&look("").on==0xd8d8d8);
 unlink(config);puts("Look checks passed");return 0;
}
