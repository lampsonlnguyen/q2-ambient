/* SPDX-License-Identifier: GPL-3.0-only */
#include "engine.h"
#include "wav.h"
#include <unistd.h>
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static short out[512], reference[512];
static int peak;
static void block(void){
 ambient_render(out,256);
 for(int i=0;i<512;i++){int a=abs(out[i]);assert(a<=31129);if(a>peak)peak=a;}
}
int main(void){
 ambient_init(123);
 for(int k=0;k<100;k++)block();
 memcpy(reference,out,sizeof out);
 ambient_init(123);
 for(int k=0;k<100;k++)block();
 assert(memcmp(reference,out,sizeof out)==0);
 for(int k=0;k<11000;k++){
  if(k%1500==0){ambient_scene((k/1500)%3);ambient_note(k%4);}
  if(k==3000)ambient_freeze(1);
  if(k==4500)ambient_freeze(0);
  if(k==6000){ambient_param(SPACE,100);ambient_param(DENSITY,100);ambient_param(VOLUME,100);}
  block();
 }
 assert(peak>100);
 ambient_param(VOLUME,0);for(int k=0;k<160;k++)block();
 for(int i=0;i<512;i++)assert(abs(out[i])<=1);
 ambient_param(VOLUME,100);ambient_play(0);for(int k=0;k<1000;k++)block();
 for(int i=0;i<512;i++)assert(abs(out[i])<=1);
 ambient_play(1);ambient_sleep_gain(0);for(int k=0;k<200;k++)block();
 for(int i=0;i<512;i++)assert(abs(out[i])<=1);
 assert(ambient_meter()<=1);
 ambient_sleep_gain(1000);for(int k=0;k<200;k++)block();
 assert(ambient_meter()>0);
 ambient_render(out,127);
 char path[]="/tmp/ambient-wav-XXXXXX";int fd=mkstemp(path);assert(fd>=0);close(fd);
 short stereo[]={1000,-1000,3000,1000,-32768,-32768};
 short mono[3];assert(wav_save_stereo(path,stereo,3));
 assert(wav_load_mono(path,mono,3)==3);assert(mono[0]==0&&mono[1]==2000&&mono[2]==-32768);unlink(path);
 short *sample=ambient_sample_buffer();for(unsigned i=0;i<1000;i++)sample[i]=(short)(i*20);
 ambient_sample_loaded(1000);ambient_source(1);
 assert(ambient_record_start());assert(!ambient_record_start());
 for(unsigned i=0;i<(AMBIENT_SAMPLE_MAX+255)/256;i++)block();
 assert(ambient_record_status()==3&&ambient_record_data()!=NULL);
 ambient_record_done();assert(ambient_record_status()==0);
 puts("ambient DSP deterministic reset, stress, mute and pause checks passed");return 0;
}
