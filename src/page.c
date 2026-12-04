/* SPDX-License-Identifier: GPL-3.0-only */
#include "page.h"
#include "ui_glyphs.h"
#include <fcntl.h>
#include <math.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#include "vendor/stb_truetype.h"
#pragma GCC diagnostic pop

/* ---- Shapes ---- */
static void dot(pix *c,int x,int y,unsigned rgb,int a){
 if(x<0||x>=W||y<0||y>=H||a<=0)return;
 pix *d=c+y*W+x;
 unsigned t=(unsigned)(a>255?255:a);t+=t>>7;
 unsigned rb=*d&0xff00ff,g=*d&0xff00;
 rb=(rb+(((rgb&0xff00ff)-rb)*t>>8))&0xff00ff;
 g=(g+(((rgb&0xff00)-g)*t>>8))&0xff00;
 *d=0xff000000u|rb|g;
}
static void fill(pix *c,int x,int y,int w,int h,unsigned rgb){
 for(int j=y<0?0:y;j<y+h&&j<H;j++)for(int i=x<0?0:x;i<x+w&&i<W;i++)c[j*W+i]=0xff000000u|rgb;
}
static float sat(float v){return v<0?0:v>1?1:v;}
/* A box with round corners, their edges smoothed. */
static void box(pix *c,int x,int y,int w,int h,float r,unsigned rgb,int alpha){
 if(r>w/2.f)r=w/2.f;
 if(r>h/2.f)r=h/2.f;
 int n=(int)ceilf(r); /* a corner's columns: the rest needs no arithmetic a pixel */
 for(int j=0;j<h;j++){
  float py=j+.5f,dy=py<r?r-py:py-(h-r);
  for(int i=0;i<w;i++){
   int a=alpha;
   if(dy>0&&(i<n||i>=w-n)){
    float px=i+.5f,dx=px<r?r-px:px-(w-r);
    if(dx>0)a=(int)(alpha*sat(.5f+r-sqrtf(dx*dx+dy*dy))+.5f);
   }
   dot(c,x+i,y+j,rgb,a);
  }
 }
}
static void stroke(pix *c,float x0,float y0,float x1,float y1,float thick,unsigned rgb){
 float vx=x1-x0,vy=y1-y0,n=vx*vx+vy*vy;
 for(int y=(int)(fminf(y0,y1)-thick);y<=(int)(fmaxf(y0,y1)+thick);y++)for(int x=(int)(fminf(x0,x1)-thick);x<=(int)(fmaxf(x0,x1)+thick);x++){
  float px=x+.5f-x0,py=y+.5f-y0,t=sat((px*vx+py*vy)/n);
  dot(c,x,y,rgb,(int)(255*sat(.5f+thick/2-sqrtf((px-t*vx)*(px-t*vx)+(py-t*vy)*(py-t*vy)))+.5f));
 }
}
/* The firmware's list chevron: its point at x, around row y. Classic's is short and heavy. */
void page_chevron(pix *c,const look_t *l,int x,int y,int right,unsigned rgb){
 float w=look_classic(l)?5.7f:9,h=look_classic(l)?5.8f:8.5f,thick=look_classic(l)?3.6f:2,tip=x+.5f,tail=right?tip-w:tip+w;
 stroke(c,tail,y-h,tip,y,thick,rgb);stroke(c,tail,y+h,tip,y,thick,rgb);
}

/* ---- Text, as the firmware sets it ---- */
enum { REGULAR, BOLD, CLASSIC, FACES };
static stbtt_fontinfo faces[FACES];
static int have[FACES];
static int open_face(int k,const char *path){
 struct stat st;int fd=open(path,O_RDONLY|O_CLOEXEC);
 if(fd<0)return 0;
 /* Mapped, not read: 10 MB, of which a few letters are touched. */
 void *data=fstat(fd,&st)||!st.st_size?MAP_FAILED:mmap(0,(size_t)st.st_size,PROT_READ,MAP_PRIVATE,fd,0);
 close(fd);
 if(data==MAP_FAILED)return 0;
 return have[k]=stbtt_InitFont(&faces[k],data,stbtt_GetFontOffsetForIndex(data,0));
}
void page_fonts(void){
 static const char *const names[FACES]={"default","bold","classic-light"};
 const char *dir=getenv("AMBIENT_FONTS");if(!dir||!*dir)dir="/release/assets/default/raw/fonts";
 for(int k=0;k<FACES;k++){char path[512];int n=snprintf(path,sizeof path,"%s/%s.ttf",dir,names[k]);if(n>0&&(size_t)n<sizeof path)open_face(k,path);}
#ifdef HOST
 if(!have[REGULAR])open_face(REGULAR,"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
#endif
}
static unsigned next(const char **s){
 const unsigned char *p=(const unsigned char *)*s;unsigned c=*p++;
 int more=c>=0xf0&&c<0xf8?3:c>=0xe0&&c<0xf0?2:c>=0xc2&&c<0xe0?1:0;
 if(more){
  unsigned v=c&(0x3fu>>more);int k=0;
  while(k<more&&(p[k]&0xc0)==0x80)v=v<<6|(p[k++]&63);
  if(k==more){c=v;p+=k;}
 }
 *s=(const char *)p;return c;
}
static int draws(int face,const char *s){
 if(!have[face])return 0;
 while(*s)if(!stbtt_FindGlyphIndex(&faces[face],(int)next(&s)))return 0;
 return 1;
}
/* The face that has all of s: the theme's own where asked, then bold, then the stock face. In
 * Classic's place the other two are smaller, as the firmware takes them (FACE_FALLBACK_PCT). */
static int face_for(const look_t *l,const char *s,int bold,int *px){
 if(!bold)return REGULAR;
 if(look_classic(l)){
  if(draws(CLASSIC,s))return CLASSIC;
  *px=(*px*83+50)/100;
 }
 return draws(BOLD,s)?BOLD:REGULAR;
}
typedef struct { unsigned key;short w,h,x,y;float advance;unsigned char *bits; } glyph_t;
#define GLYPHS 512
static const glyph_t *glyph(int face,unsigned cp,int px){
 static glyph_t cache[GLYPHS];static int used;
 unsigned key=cp|(unsigned)px<<21|(unsigned)face<<28|1u<<31,at=key*2654435761u%GLYPHS;
 while(cache[at].key&&cache[at].key!=key)at=(at+1)%GLYPHS;
 if(cache[at].key)return &cache[at];
 /* ponytail: emptied whole when full; the menus' letters take about a third of it. */
 if(used>=GLYPHS*3/4){for(int i=0;i<GLYPHS;i++)free(cache[i].bits);memset(cache,0,sizeof cache);used=0;at=key*2654435761u%GLYPHS;}
 glyph_t *g=&cache[at];const stbtt_fontinfo *f=&faces[face];
 float scale=stbtt_ScaleForPixelHeight(f,(float)px);
 int index=stbtt_FindGlyphIndex(f,(int)cp),adv,lsb,x0,y0,x1,y1;
 stbtt_GetGlyphHMetrics(f,index,&adv,&lsb);
 stbtt_GetGlyphBitmapBox(f,index,scale,scale,&x0,&y0,&x1,&y1);
 *g=(glyph_t){key,(short)(x1-x0),(short)(y1-y0),(short)x0,(short)y0,adv*scale,0};used++;
 if(g->w>0&&g->h>0&&(g->bits=malloc((size_t)g->w*(size_t)g->h)))stbtt_MakeGlyphBitmap(f,g->bits,g->w,g->h,g->w,scale,scale,index);
 return g;
}
static int page_bitmap(unsigned cp){
 int lo=0,hi=(int)(sizeof ui_glyphs/sizeof ui_glyphs[0]);
 while(lo<hi){int mid=(lo+hi)/2;if(ui_glyphs[mid].cp<cp)lo=mid+1;else hi=mid;}
 return lo<(int)(sizeof ui_glyphs/sizeof ui_glyphs[0])&&ui_glyphs[lo].cp==cp?lo:-1;
}
static float page_advance(int face,unsigned cp,int px){
 if(!stbtt_FindGlyphIndex(&faces[face],(int)cp)){
  int i=page_bitmap(cp);if(i>=0)return (float)ui_glyphs[i].width*px/12.f;
 }
 return glyph(face,cp,px)->advance;
}
static float measure(int face,const char *s,int px,int track){
 float w=0;
 if(!have[face])return 0; /* no font to read: the page without its words */
 while(*s)w+=page_advance(face,next(&s),px)+(float)track;
 return w>0?w-(float)track:0;
}
static void set_text(pix *c,const look_t *l,int x,int y,int w,const char *s,int px,int bold,int align,unsigned rgb,int track){
 if(!have[REGULAR]||!*s)return;
 char cut[256];int box=px,face=face_for(l,s,bold,&px);
 float width=measure(face,s,px,track);
 if(width>(float)w){ /* a letter off the end at a time, for the ellipsis */
  size_t n=strlen(s);if(n>sizeof cut-4)n=sizeof cut-4;
  memcpy(cut,s,n);
  do{
   while(n&&((unsigned char)cut[--n]&0xc0)==0x80);
   memcpy(cut+n,"\xe2\x80\xa6",4);
  }while(n&&(width=measure(face,cut,px,track))>(float)w);
  s=cut;
 }
 int up,down,gap;stbtt_GetFontVMetrics(&faces[face],&up,&down,&gap);
 int base=y+(box-px)/2+(int)((float)up*stbtt_ScaleForPixelHeight(&faces[face],(float)px)+.5f);
 float pen=(float)x+(align==PAGE_CENTER?((float)w-width)/2:align==PAGE_RIGHT?(float)w-width:0);
 while(*s){
  unsigned cp=next(&s);
  if(!stbtt_FindGlyphIndex(&faces[face],(int)cp)){
   int i=page_bitmap(cp);
   if(i>=0){
    int width=(ui_glyphs[i].width*px+11)/12;
    for(int yy=0;yy<px;yy++)for(int xx=0;xx<width;xx++){
     int sx=xx*12/px,sy=yy*12/px;
     if(sx<ui_glyphs[i].width&&(ui_glyphs[i].bits[sy]&(1u<<sx)))dot(c,(int)floorf(pen+.5f)+xx,y+yy,rgb,255);
    }
    pen+=page_advance(face,cp,px)+(float)track;continue;
   }
  }
  const glyph_t *g=glyph(face,cp,px);
  if(g->bits)for(int j=0;j<g->h;j++)for(int i=0;i<g->w;i++)dot(c,(int)floorf(pen+.5f)+g->x+i,base+g->y+j,rgb,g->bits[j*g->w+i]);
  pen+=g->advance+(float)track;
 }
}
void page_text(pix *c,const look_t *l,int x,int y,int w,const char *s,int px,int bold,int align,unsigned rgb){set_text(c,l,x,y,w,s,px,bold,align,rgb,0);}

/* ---- The page: the firmware's sizes (theme.xml: bar, pitch, page rows) ---- */
int page_top(const look_t *l){return look_classic(l)?26:30;}
int page_step(const look_t *l,int tall){return look_classic(l)?tall?52:32:tall?64:48;}
/* Classic's ninth row shows, its text under the glass: it is not chosen there. */
int page_fits(const look_t *l,int tall){int n=(H-page_top(l))/page_step(l,tall);return look_classic(l)&&!tall?n-1:n;}
int page_first(const look_t *l,int tall,int row){int n=page_fits(l,tall);return row>=n?row-n+1:0;}
int page_hit(const look_t *l,int tall,int row,int count,int y){
 int i=y<page_top(l)?-1:page_first(l,tall,row)+(y-page_top(l))/page_step(l,tall);
 return i<count?i:-1;
}
static int text_x(const look_t *l){return look_classic(l)?22:38;}
void page_bar(pix *c,const look_t *l,const char *title){
 int top=page_top(l),px=look_classic(l)?21:20;
 fill(c,0,0,W,top,l->bar);fill(c,0,top-1,W,1,l->bar_line);
 set_text(c,l,90,(top-px)/2,W-180,title,px,l->theme!=LOOK_MINIMAL,PAGE_CENTER,l->ink,0);
}
#define METER_X 190
#define METER_W 146
int page_meter_value(int x){int v=(x-METER_X)*100/METER_W;return x<METER_X-10?-1:v<0?0:v>100?100:v;}
static void meter(pix *c,const look_t *l,int y,int chosen,int value,int editing){
 int x=METER_X+METER_W*value/100;
 unsigned track=chosen?look_mix(l->pick,l->pick_ink,1,3):l->rest,on=chosen?l->pick_ink:l->on;
 box(c,METER_X,y-4,METER_W,8,4,track,255);
 box(c,METER_X,y-4,x-METER_X<8?8:x-METER_X,8,4,on,255);
 if(editing)box(c,x-9,y-9,18,18,9,on,255);
}
static void row(pix *c,const look_t *l,int tall,int at,int chosen,const page_row_t *r){
 int classic=look_classic(l),h=page_step(l,tall),y=page_top(l)+at*h,x=r->x?r->x:text_x(l);
 int end=classic?353:r->opens?314:337;
 unsigned ink=chosen?l->pick_ink:l->ink,dim=chosen?l->pick_dim:l->dim;
 if(chosen){
  if(l->round)box(c,6,y,W-12,h,h/2.f,l->pick,255);
  else{fill(c,0,y,W,h,l->pick);fill(c,0,y,W,1,l->pick_top);}
 }
 if(r->opens&&(chosen||!classic))page_chevron(c,l,classic?325:331,y+h/2,1,ink);
 if(r->opens&&classic)end=312;
 if(tall){
  if(classic&&!chosen)fill(c,0,y+h-2,W,1,l->light?0xe2e3e2:0x2c2c2c);
  set_text(c,l,x,y+(classic?-1:10),end-x,r->label,classic?28:20,classic,PAGE_LEFT,ink,0);
  set_text(c,l,x,y+(classic?28:40),end-x,r->value?r->value:"",classic?17:16,0,PAGE_LEFT,dim,0);
  return;
 }
 int px=classic?27:20,line=y+(h-px)/2;
 if(r->meter){meter(c,l,y+h/2,chosen,r->meter-1,r->editing);end=METER_X-12;}
 if(classic&&r->value){ /* the value at the right, its label up to it */
  int px2=px,w=(int)measure(face_for(l,r->value,1,&px2),r->value,px2,0)+1;
  if(w>200)w=200;
  set_text(c,l,end-w,line,w,r->value,px,1,PAGE_RIGHT,ink,0);
  set_text(c,l,x,line,end-w-10-x,r->label,px,1,PAGE_LEFT,ink,0);
 }else{
  char both[192];
  if(r->value)snprintf(both,sizeof both,"%s: %s",r->label,r->value);
  set_text(c,l,x,line,end-x,r->value?both:r->label,px,classic,PAGE_LEFT,ink,0);
 }
}
void page_list(pix *c,const look_t *l,const char *title,int tall,const page_row_t *rows,int count,int chosen){
 int first=page_first(l,tall,chosen),fits=page_fits(l,tall);
 fill(c,0,0,W,H,l->page);page_bar(c,l,title);
 for(int i=first;i<count&&page_top(l)+(i-first)*page_step(l,tall)<H;i++)row(c,l,tall,i-first,i==chosen,&rows[i]);
 if(look_classic(l)&&count>fits){ /* Classic's scroll thumb, in its 203 rows */
  int size=203*fits/count,at=59+(203-size)*first/(count-fits);
  box(c,W-6,at,4,size,2,l->light?0x8f98a8:0x6e7380,255);
 }
}
void page_note(pix *c,const look_t *l,const char *s){page_text(c,l,30,H/2-10,W-60,s,20,0,PAGE_CENTER,l->dim);}
void page_message(pix *c,const look_t *l,int y,const char *s){
 int px=22,w=(int)measure(face_for(l,s,look_classic(l),&px),s,px,0)+44;
 if(w>331)w=331;
 box(c,(W-w)/2,y,w,39,12,l->toast,0xee);
 page_text(c,l,(W-w)/2+8,y+8,w-16,s,22,look_classic(l),PAGE_CENTER,l->ink);
}
/* The firmware's speaker, 14 rows high, with its three arcs when loud. */
static void speaker(pix *c,int x,int y,int loud,unsigned rgb){
 static const float arc[3][3]={{9.55f,3.5f,2.5f},{9.14f,7,4.5f},{9.15f,10,6.2f}}; /* its centre, radius and half height */
 for(int j=0;j<14;j++)for(int i=0;i<(loud?22:9);i++){
  float px=i+.5f,py=fabsf(j+.5f-7),on=px>9?0:sat(.5f+(px<3.5f?2.5f:2.5f+(px-3.5f)*4/5.5f)-py);
  for(int k=0;loud&&k<3;k++)if(px>arc[k][0]&&py<arc[k][2]+.5f){
   float dx=px-arc[k][0],v=sat(1.25f-fabsf(sqrtf(dx*dx+py*py)-arc[k][1]));
   if(v>on)on=v;
  }
  dot(c,x+i,y+j,rgb,(int)(255*on+.5f));
 }
}
/* The firmware's panel: Minimal's with the number, else the flat one, the same in both halves
 * (Classic's own has a gloss). */
void page_volume(pix *c,const look_t *l,int percent){
 if(l->theme!=LOOK_MINIMAL){
  int on=227*percent/100;
  box(c,28,256,W-56,48,12,0x2b2b2b,0xee);
  box(c,68,278,227,4,2,0x6b6b6b,255);
  if(on)box(c,68,278,on<4?4:on,4,2,0xffffff,255);
  speaker(c,44,273,0,0xffffff);speaker(c,W-66,273,1,0xffffff);
  return;
 }
 char n[12];snprintf(n,sizeof n,"%d",percent);
 int on=231*percent/100;
 box(c,26,256,W-52,48,12,l->toast,0xd9);
 box(c,46,275,231,10,5,look_flip(l,0x5a5a5a),255);
 if(on)box(c,46,275,on<10?10:on,10,5,l->ink,255);
 page_text(c,l,277,270,52,n,20,0,PAGE_CENTER,l->ink);
}
/* ---- The pop-up: the firmware's, 281 px wide with 32 px rows, each theme's shape ---- */
#define POP_W 281
#define POP_ROW 32
#define POP_X ((W-POP_W)/2)
static int pop_top(const look_t *l){return POP_ROW+(l->pop==LOOK_CLASSIC?1:6);} /* the first choice, in the box */
static int pop_h(const look_t *l,int n){return pop_top(l)+n*POP_ROW+(l->pop==LOOK_CLASSIC?0:8);}
void page_popup(pix *c,const look_t *l,const char *title,const char *const *items,int n,int chosen){
 int classic=l->pop==LOOK_CLASSIC,minimal=l->pop==LOOK_MINIMAL,h=pop_h(l,n),y=(H-h)/2;
 for(int i=0;i<W*H;i++)c[i]=0xff000000u|look_mix(c[i]&0xffffff,0,1,2);
 if(classic){ /* the title on a strip as the bar's, under its line */
  box(c,POP_X-1,y-1,POP_W+2,h+2,13,l->pop_frame,255);box(c,POP_X,y,POP_W,h,12,l->pop_box,255);
  box(c,POP_X,y,POP_W,24,12,l->bar,255);fill(c,POP_X,y+12,POP_W,POP_ROW-12,l->bar);fill(c,POP_X,y+POP_ROW,POP_W,1,l->pop_frame);
 }else{
  float r=minimal?6:12;
  box(c,POP_X,y,POP_W,h,r,l->pop_frame,255);box(c,POP_X+2,y+2,POP_W-4,h-4,r-2,l->pop_box,255);
 }
 for(int k=-1;k<n;k++){ /* the title, then the choices; Minimal's words are spaced capitals */
  char s[96];snprintf(s,sizeof s,"%s",k<0?title:items[k]);
  if(minimal)for(char *p=s;*p;p++)if(*p>='a'&&*p<='z')*p-=32;
  int on=k>=0&&k==chosen,ry=k<0?y+(classic?0:4):y+pop_top(l)+k*POP_ROW;
  int px=k<0?classic?21:20:classic?23:18,at=k<0||l->pop==LOOK_MODERN?12:classic?16:92;
  if(on&&classic){ /* a band to the box's edges, its round corners under the last row */
   fill(c,POP_X,ry,POP_W,k<n-1?POP_ROW:POP_ROW-12,l->pop_pick);
   if(k==n-1)box(c,POP_X,ry+POP_ROW-24,POP_W,24,12,l->pop_pick,255);
  }else if(on&&minimal)box(c,POP_X+76,ry+(POP_ROW-6)/2,6,6,3,l->pop_pick,255);
  else if(on)box(c,POP_X+10,ry+1,POP_W-20,POP_ROW-2,6,l->pop_pick,255);
  set_text(c,l,POP_X+at,ry+(POP_ROW-px)/2,POP_W-12-at,s,px,classic,at==12?PAGE_CENTER:PAGE_LEFT,k<0?l->pop_title:on?l->pop_pick_text:l->pop_text,minimal?2:0);
 }
}
int page_popup_hit(const look_t *l,int n,int x,int y){
 int row=y-(H-pop_h(l,n))/2-pop_top(l);
 return x<POP_X||x>=POP_X+POP_W||row<0||row>=n*POP_ROW?-1:row/POP_ROW;
}
