/* SPDX-License-Identifier: GPL-3.0-only
 * A touch takes what is drawn under it, in every theme, and no text or number leaves the canvas. */
#include "page.h"
#include <assert.h>
static pix c[W*H];
static look_t look(int theme,int light,int round){
 look_t l=look_read("/nonexistent","/nonexistent",NULL,12);
 l.theme=theme;l.light=light;l.round=round;l.pop=theme&1?LOOK_CLASSIC:theme;
 l.page=0x101010;l.ink=0xffffff;l.pick=l.pick_top=0x123456;l.pop_pick=0x654321;l.pop_text=0x00ff00;return l;
}
static unsigned at(int x,int y){return c[y*W+x]&0xffffff;}
/* the first and last column of the green words in the rows from y, or 0 for none */
static int ink(int y,int h,int *from,int *to){
 *from=W;*to=-1;
 for(int j=y;j<y+h;j++)for(int x=0;x<W;x++)if((at(x,j)&0xff)<60&&(at(x,j)>>16)<60&&(at(x,j)>>8&255)>110){if(x<*from)*from=x;if(x>*to)*to=x;}
 return *to>=0;
}
int main(void){
 static const char *const bad[]={"","\xff\xfe","\xe2\x82","\xf0\x9f\x98\x80","a\xc3","\xed\xa0\x80","\xf8\x88\x80\x80\x80"};
 char longest[400];memset(longest,'W',sizeof longest-1);longest[sizeof longest-1]=0;
 const char *two[]={"Cancel","Replace"};
 page_fonts();
 for(unsigned cp=0x4e00;cp<0x5100;cp++){ /* more letters than are kept */
  char one[]={(char)(0xe0|cp>>12),(char)(0x80|(cp>>6&63)),(char)(0x80|(cp&63)),0};look_t l=look(0,0,0);
  page_text(c,&l,0,0,W,one,20,0,PAGE_LEFT,0xffffff);
 }
 for(int theme=0;theme<LOOK_THEMES;theme++)for(int round=0;round<2;round++){
  look_t l=look(theme,0,round);
  int classic=theme&1,first=classic?144:143; /* the firmware's sizes */
  assert(page_top(&l)==(classic?26:30)&&page_step(&l,0)==(classic?32:48)&&page_step(&l,1)==(classic?52:64));
  assert(page_fits(&l,0)==(classic?8:6)&&page_fits(&l,1)==(classic?5:4));
  assert(page_popup_hit(&l,2,187,first-1)==-1&&page_popup_hit(&l,2,187,first)==0&&page_popup_hit(&l,2,187,first+32)==1&&page_popup_hit(&l,2,187,first+63)==1&&page_popup_hit(&l,2,187,first+64)==-1);
  for(int tall=0;tall<2;tall++){
   page_row_t rows[16]={0};for(int i=0;i<16;i++)rows[i].label="";
   for(int count=1;count<=16;count++)for(int row=0;row<count;row++){
    page_list(c,&l,"",tall,rows,count,row);
    assert(page_hit(&l,tall,row,count,page_top(&l)-1)==-1&&page_hit(&l,tall,row,count,0)==-1);
    int seen=0,mid=page_top(&l)+page_step(&l,tall)/2;
    for(int y=mid;y<H;y+=page_step(&l,tall)){
     int hit=page_hit(&l,tall,row,count,y);
     assert(hit<count&&(hit==row)==(at(12,y)==0x123456));seen+=hit==row;
    }
    assert(seen==1&&page_hit(&l,tall,row,count,H-1)<count);
    assert(mid+page_step(&l,tall)*(row-page_first(&l,tall,row))+page_step(&l,tall)/2<=H);
   }
  }
  /* the pop-up: its chosen row under the touch, Modern's words centred, the others' at the left */
  for(int n=0;n<2;n++){
   static const int mark[]={79,4,14,4};int x=(W-281)/2+mark[theme],got=0,from,to;
   memset(c,0,sizeof c);page_popup(c,&l,"Replace?",two,2,n);
   for(int y=0;y<H;y++){
    int hit=page_popup_hit(&l,2,x,y);
    assert((at(x,y)!=0x654321||hit==n)&&page_popup_hit(&l,2,46,y)==-1&&page_popup_hit(&l,2,328,y)==-1);
    if(hit==n&&at(x,y)==0x654321)got++;
   }
   assert(got>=(theme?28:4)&&got<=32);
   for(int y=0;y<H;y++)if(page_popup_hit(&l,2,x,y)==1-n){
    if(ink(y,32,&from,&to)){
     if(theme==LOOK_MODERN)assert(abs(from+to-374)<=6);
     else assert(abs(from-(W-281)/2-(theme?16:92))<=4);
    }
    break;
   }
  }
  for(size_t i=0;i<=sizeof bad/sizeof *bad;i++){ /* under the sanitizers */
   const char *s=i<sizeof bad/sizeof *bad?bad[i]:longest;const char *all[]={s,s};
   page_row_t rows[2]={{.label=s,.value=s,.opens=1},{.label=s,.meter=101,.editing=1}};
   page_list(c,&l,s,0,rows,2,1);page_list(c,&l,s,1,rows,2,0);page_note(c,&l,s);page_message(c,&l,PAGE_MESSAGE,s);page_message(c,&l,24,s);
   page_popup(c,&l,s,all,2,0);page_text(c,&l,-40,-9,W+80,s,27,1,PAGE_RIGHT,0xffffff);page_text(c,&l,W-9,H-9,3,s,20,0,PAGE_LEFT,0xffffff);
  }
  for(int v=0;v<=100;v++)page_volume(c,&l,v);
  memset(c,0,sizeof c);page_volume(c,&l,1);assert(!at(27,280)==(theme!=LOOK_MINIMAL)&&(theme==LOOK_MINIMAL||at(70,279)==0xffffff));
  page_volume(c,&l,0);assert(at(70,280)!=0xffffff);page_volume(c,&l,100);assert(at(270,280)==0xffffff);
 }
 assert(page_meter_value(0)==-1&&page_meter_value(179)==-1&&page_meter_value(180)==0&&page_meter_value(190)==0&&page_meter_value(263)==50&&page_meter_value(336)==100&&page_meter_value(W-1)==100);
 puts("Page checks passed");return 0;
}
