/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_WAVE_POLYGON_H
#define AMBIENT_WAVE_POLYGON_H
#include "groovebox.h"
#include <stdint.h>
#include <string.h>
/* Coordinates are percentages in clockwise perimeter order. Concave shapes
 * are allowed; intersecting, collapsed and zero-area polygons are not. */
static inline int wave_cross(int ax,int ay,int bx,int by,int cx,int cy){
 return (bx-ax)*(cy-ay)-(by-ay)*(cx-ax);
}
static inline int wave_between(int a,int b,int c){return (a<=c&&c<=b)||(b<=c&&c<=a);}
static inline int wave_intersect(const int *a,const int *b,const int *c,const int *d){
 int p=wave_cross(a[0],a[1],b[0],b[1],c[0],c[1]),q=wave_cross(a[0],a[1],b[0],b[1],d[0],d[1]);
 int r=wave_cross(c[0],c[1],d[0],d[1],a[0],a[1]),s=wave_cross(c[0],c[1],d[0],d[1],b[0],b[1]);
 if(!p&&wave_between(a[0],b[0],c[0])&&wave_between(a[1],b[1],c[1]))return 1;
 if(!q&&wave_between(a[0],b[0],d[0])&&wave_between(a[1],b[1],d[1]))return 1;
 if(!r&&wave_between(c[0],d[0],a[0])&&wave_between(c[1],d[1],a[1]))return 1;
 if(!s&&wave_between(c[0],d[0],b[0])&&wave_between(c[1],d[1],b[1]))return 1;
 return ((p<0&&q>0)||(p>0&&q<0))&&((r<0&&s>0)||(r>0&&s<0));
}
static inline int wave_polygon_valid(const int *p){
 int area=0;
 for(int i=0;i<4;i++){
  int j=(i+1)%4,k=(i+2)%4;
  if(p[2*i]<0||p[2*i]>100||p[2*i+1]<0||p[2*i+1]>100)return 0;
  if(p[2*i]==p[2*j]&&p[2*i+1]==p[2*j+1])return 0;
  if(!wave_cross(p[2*i],p[2*i+1],p[2*j],p[2*j+1],p[2*k],p[2*k+1]))return 0;
  area+=p[2*i]*p[2*j+1]-p[2*j]*p[2*i+1];
 }
 return area>=50&&!wave_intersect(p,p+2,p+4,p+6)&&!wave_intersect(p+2,p+4,p+6,p);
}
static inline void wave_rectangle(int *p,int l,int r,int t,int b){
 int v[]={l,t,r,t,r,b,l,b};memcpy(p,v,sizeof v);
}
/* Half-open scanline spans. Concave quadrilaterals can have two spans.
 * Build once when coordinates or viewport change; no per-frame mask scan. */
typedef struct {
 int points[8],top,h,valid,xmin,xmax,ymin,ymax;
 uint16_t span[H][4];
} wave_mask;
static inline void wave_mask_build(wave_mask *m,const int *p,int top,int h){
 if(m->valid&&m->top==top&&m->h==h&&!memcmp(m->points,p,sizeof m->points))return;
 m->valid=0;memset(m->span,0,sizeof m->span);
 if(top<0||h<=0||top>=H||h>H-top||!wave_polygon_valid(p))return;
 memcpy(m->points,p,sizeof m->points);m->top=top;m->h=h;
 int x[4],y[4];m->xmin=W;m->xmax=0;m->ymin=top+h;m->ymax=top;
 for(int i=0;i<4;i++){
  x[i]=p[2*i]*W/100;y[i]=top+p[2*i+1]*h/100;
  if(x[i]<m->xmin)m->xmin=x[i];
  if(x[i]>m->xmax)m->xmax=x[i];
  if(y[i]<m->ymin)m->ymin=y[i];
  if(y[i]>m->ymax)m->ymax=y[i];
 }
 for(int row=m->ymin;row<m->ymax;row++){
  int hit[4],n=0;
  for(int i=0;i<4;i++){
   int j=(i+1)%4,a=i,b=j;
   if(y[a]>y[b]){a=j;b=i;}
   if(row<y[a]||row>=y[b])continue;
   /* Intersect at pixel centers, using fixed-point x in 1/256 pixels. */
   hit[n++]=x[a]*256+(x[b]-x[a])*(2*(row-y[a])+1)*128/(y[b]-y[a]);
  }
  for(int i=1;i<n;i++)for(int j=i;j>0&&hit[j]<hit[j-1];j--){int tmp=hit[j];hit[j]=hit[j-1];hit[j-1]=tmp;}
  for(int i=0;i+1<n;i+=2){
   int l=(hit[i]+127)/256,r=(hit[i+1]+127)/256;
   if(l<0)l=0;
   if(r>W)r=W;
   if(r>l){m->span[row][i]=(uint16_t)l;m->span[row][i+1]=(uint16_t)r;}
  }
 }
 m->valid=1;
}
static inline int wave_mask_has(const wave_mask *m,int x,int y){
 if(!m->valid||y<m->ymin||y>=m->ymax||x<0||x>=W)return 0;
 const uint16_t *s=m->span[y];return (x>=s[0]&&x<s[1])||(x>=s[2]&&x<s[3]);
}
#endif
