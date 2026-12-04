#include "knob.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
static unsigned a[80*80],b[80*80];
int main(void){
 for(int i=0;i<80*80;i++)a[i]=b[i]=0xff101820u;
 knob_draw(a,80,80,40,40,50,0,0);
 knob_draw(b,80,80,40,40,50,1,0);
 assert(a[0]==0xff101820u&&b[0]==a[0]);
 assert(memcmp(a,b,sizeof a));
 assert(a[40*80+40]==0xfffafbfbu);
 assert(a[40*80+65]==0xff101820u);
 unsigned before=b[40*80+57];knob_focus(b,80,80,40,40);assert(b[40*80+57]!=before);
 knob_draw(a,80,80,0,0,-1,0,0);knob_draw(a,80,80,79,79,101,1,0);knob_focus(a,80,80,0,0);
 puts("Knob geometry, selection, edit ring and clipping passed");
 return 0;
}
