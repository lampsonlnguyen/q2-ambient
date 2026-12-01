/* SPDX-License-Identifier: GPL-3.0-only */
#include "wheel.h"
#include <assert.h>
int main(void){
 wheel_t w;wheel_init(&w,50);assert(w.units==448);
 assert(wheel_steps(&w,-13,0)==0);assert(wheel_steps(&w,-15,30)==1);
 assert(wheel_steps(&w,-28,60)==1);assert(wheel_steps(&w,28,90)==-1);
 assert(wheel_steps(&w,-20,120)==0);assert(wheel_steps(&w,10,130)==0);assert(wheel_steps(&w,18,140)==-1);
 assert(wheel_steps(&w,-20,150)==0);assert(wheel_steps(&w,-8,400)==0);
 wheel_reset(&w);assert(wheel_steps(&w,-28,401)==1);
 wheel_init(&w,100);assert(wheel_steps(&w,-14,0)==1);
 wheel_init(&w,200);assert(wheel_steps(&w,-7,0)==1);
 wheel_init(&w,150);assert(w.units==149);assert(wheel_steps(&w,-9,0)==0);assert(wheel_steps(&w,-1,10)==1);
 wheel_init(&w,10);assert(wheel_steps(&w,-140,0)==1);
 wheel_init(&w,55);assert(w.units==448);
 assert(wheel_clamp(13,5,13)==13);assert(wheel_clamp(0,-2,13)==0);
 FILE *fp=tmpfile();assert(fp);fputs("[OTHER]\nWHEELSENSITIVITY=200\n[Q2POD]\nWHEELSENSITIVITY = 80\r\n",fp);rewind(fp);assert(wheel_read_pct(fp)==80);fclose(fp);
 assert(wheel_read_pct(NULL)==50);
 puts("Q2 Pod sensitivity, fine steps, reversals and menu boundaries passed");return 0;
}
