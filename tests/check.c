/* SPDX-License-Identifier: GPL-3.0-only */
#include "engine.h"
#include "wav.h"
#include <unistd.h>
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <math.h>
static short out[512], reference[512];
static int peak;
static void block(void){
 ambient_render(out,256);
 for(int i=0;i<512;i++){int a=abs(out[i]);assert(a<=31129);if(a>peak)peak=a;}
}
int main(int argc,char **argv){
 if(argc==2){ambient_init(123);assert(ambient_instrument_load(0,argv[1]));assert(ambient_instrument_recorded()&1u);assert(!ambient_instrument_load(-1,argv[1]));ambient_param(TIMBRE,8);for(int k=0;k<800;k++)block();assert(peak>100);puts("Bundled instrument load and render passed");return 0;}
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
  if(k==6000){for(int p=0;p<PARAMS;p++)ambient_param(p,100);}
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
 /* Each nature effect mixes independently, including sparse events. */
 for(int effect=0;effect<NATURE_COUNT;effect++){
  ambient_init(321);ambient_param(VOLUME,100);ambient_param(PAD_GAIN,0);ambient_param(GRAIN_GAIN,0);ambient_param(BELL_GAIN,0);ambient_nature(effect,100);
  int heard=0;for(int k=0;k<800;k++){block();for(int j=0;j<512;j++)if(abs(out[j])>5)heard=1;}assert(heard);
  ambient_play(0);for(int k=0;k<200;k++)block();for(int j=0;j<512;j++)assert(abs(out[j])<=1);
 }
 /* Instrument pads must produce distinct signals with the backing layers muted. */
 static short piano_pad[512];
 for(int mode=0;mode<3;mode++){
  for(int instrument=1;instrument<=12;instrument++){
   ambient_init_quality(123,mode);
   ambient_param(VOLUME,100);ambient_param(PAD_GAIN,0);ambient_param(GRAIN_GAIN,0);ambient_param(BELL_GAIN,0);
   ambient_param(DENSITY,0);ambient_param(RATE,0);ambient_param(TIMBRE,(instrument*101+12)/13);
   for(int j=0;j<200;j++)block();
   ambient_note_on(0);int heard=0;
   for(int j=0;j<30;j++){block();for(int k=0;k<512;k++)if(abs(out[k])>5)heard=1;}
   assert(heard);
   if(instrument==1)memcpy(piano_pad,out,sizeof piano_pad);
   if(instrument==2)assert(memcmp(piano_pad,out,sizeof piano_pad)!=0);
   ambient_note_off(0);
   for(int j=0;j<30;j++)block();
  }
 }
 /* A latched sample must outlive its original buffer and stop on a second press. */
 for(int mode=0;mode<3;mode++){
  ambient_init_quality(123,mode);
  for(int p=0;p<PARAMS;p++)ambient_param(p,0);
  ambient_param(VOLUME,100);ambient_param(PITCH,50);ambient_param(TONE,100);
  short *loop=ambient_sample_buffer();
  for(unsigned i=0;i<FS/4u;i++)loop[i]=(short)(10000*sin(6.28318530718*440*i/FS));
  ambient_sample_loaded(FS/4u);ambient_source(1);
  ambient_note_mode(NOTE_LOOP,80);
  for(int j=0;j<200;j++)block();
  ambient_note_on(0);block();ambient_note_off(0);
  for(int j=0;j<500;j++)block();
  int heard=0;for(int j=0;j<512;j++)if(abs(out[j])>5)heard=1;assert(heard);
  ambient_note_on(0);ambient_note_off(0);
  for(int j=0;j<500;j++)block();
  for(int j=0;j<512;j++)assert(abs(out[j])<=5);
 }
 /* Wavetable selector must produce a different signal for sine and saw. */
 static short sine_shape[512],saw_shape[512];
 ambient_init(456);ambient_param(VOLUME,100);ambient_param(DENSITY,0);ambient_param(RATE,0);ambient_param(WAVEFORM,0);ambient_render(sine_shape,256);
 ambient_init(456);ambient_param(VOLUME,100);ambient_param(DENSITY,0);ambient_param(RATE,0);ambient_param(WAVEFORM,67);ambient_render(saw_shape,256);
 assert(memcmp(sine_shape,saw_shape,sizeof sine_shape)!=0);
 ambient_init(123);
 short *tiny=ambient_sample_buffer();tiny[0]=1234;tiny[1]=-1234;ambient_sample_loaded(2);ambient_source(1);
 ambient_param(REVERSE,100);ambient_param(PITCH,100);ambient_param(DENSITY,100);ambient_param(SIZE,100);
 for(int k=0;k<600;k++)block();
 ambient_sample_loaded(0);for(int k=0;k<200;k++)block();
 ambient_init(123);
 for(int k=0;k<12;k++){ambient_param(TIMBRE,(k+1)*8);assert(strcmp(ambient_timbre_name((k+1)*8),"Live"));ambient_note(k%4);for(int j=0;j<40;j++)block();}
 for(int k=0;k<6;k++){ambient_param(STYLE,k*17);ambient_note_on(k%4);for(int j=0;j<120;j++)block();ambient_note_off(k%4);}
 ambient_notes_off();ambient_init(123);
 short *tone=ambient_sample_buffer();for(unsigned i=0;i<FS;i++)tone[i]=(short)(12000*sin(6.28318530718*440*i/FS));ambient_sample_loaded(FS);assert(ambient_sample_root()==69);
 ambient_render(out,127);
 char path[]="/tmp/ambient-wav-XXXXXX";int fd=mkstemp(path);assert(fd>=0);close(fd);
 short stereo[]={1000,-1000,3000,1000,-32768,-32768};
 short mono[3];assert(wav_save_stereo(path,stereo,3));
 assert(wav_load_mono(path,mono,3)==3);assert(mono[0]==0&&mono[1]==2000&&mono[2]==-32768);
 /* 8-bit mono at 22.05 kHz must resample to the 44.1 kHz engine rate. */
 unsigned char wh[48]={0};memcpy(wh,"RIFF",4);wh[4]=40;memcpy(wh+8,"WAVEfmt ",8);
 wh[16]=16;wh[20]=1;wh[22]=1;wh[24]=0x22;wh[25]=0x56;wh[28]=0x22;wh[29]=0x56;wh[32]=1;wh[34]=8;
 memcpy(wh+36,"data",4);wh[40]=4;wh[44]=0;wh[45]=85;wh[46]=170;wh[47]=255;
 fd=open(path,O_WRONLY|O_TRUNC);assert(fd>=0);assert(write(fd,wh,sizeof wh)==sizeof wh);close(fd);
 short resampled[8];assert(wav_load_mono(path,resampled,8)==8);
 assert(resampled[0]==-32768&&resampled[2]==-11008&&resampled[6]==32512&&resampled[7]==32512);
 short native[4];assert(wav_load_mono_rate(path,native,4,22050)==4);
 assert(native[0]==-32768&&native[1]==-11008&&native[2]==10752&&native[3]==32512);unlink(path);
 /* 24/32-bit PCM and IEEE float mono at 44100 Hz. */
 for(int k=0;k<3;k++){
  unsigned char ext[52]={0};memcpy(ext,"RIFF",4);unsigned bytes=k==0?3:4;ext[4]=(unsigned char)(36+2*bytes);memcpy(ext+8,"WAVEfmt ",8);ext[16]=16;ext[20]=k==2?3:1;ext[22]=1;ext[24]=0x44;ext[25]=0xac;unsigned br=44100*bytes;ext[28]=br;ext[29]=br>>8;ext[30]=br>>16;ext[32]=bytes;ext[34]=bytes*8;memcpy(ext+36,"data",4);ext[40]=2*bytes;
  if(k==2){ext[47]=0x3f;ext[51]=0xbf;}else{ext[44+bytes-1]=0x40;ext[44+2*bytes-1]=0xc0;}
  fd=open(path,O_WRONLY|O_CREAT|O_TRUNC,0600);assert(fd>=0);assert(write(fd,ext,44+2*bytes)==(ssize_t)(44+2*bytes));close(fd);
  assert(wav_load_mono(path,mono,2)==2);assert(mono[0]==16384&&mono[1]==-16384);unlink(path);
 }
 short *sample=ambient_sample_buffer();for(unsigned i=0;i<1000;i++)sample[i]=(short)(i*20);
 ambient_sample_loaded(1000);ambient_source(1);
 for(unsigned i=0;i<(AMBIENT_SAMPLE_MAX+255)/256;i++)block();
 short last[512];memcpy(last,out,sizeof last);
 assert(ambient_record_start());assert(!ambient_record_start());block();
 assert(ambient_record_status()==3&&ambient_record_frames()==AMBIENT_SAMPLE_MAX);
 const short *saved=ambient_record_data();assert(saved!=NULL);assert(memcmp(saved+2*AMBIENT_SAMPLE_MAX-512,last,sizeof last)==0);
 assert(ambient_recycle_recording());assert(!ambient_recycle_recording());ambient_recycle_enable(1);
 ambient_record_done();assert(ambient_record_status()==0);
 ambient_source(0);ambient_param(TIMBRE,0);ambient_param(DENSITY,100);ambient_param(REVERSE,100);ambient_param(PITCH,100);
 for(unsigned i=0;i<500;i++)block();
 assert(ambient_record_start());block();assert(ambient_recycle_recording());ambient_record_done();for(unsigned i=0;i<500;i++)block();
 for(int mode=0;mode<3;mode++){
  ambient_init_quality(123,mode);assert(ambient_quality_rate(mode)==(mode==0?22050u:mode==1?32000u:44100u));
  ambient_param(VOLUME,80);ambient_param(DENSITY,100);ambient_param(SHIMMER,100);ambient_param(REVERSE,100);ambient_param(TIMBRE,61);
  for(int j=0;j<200;j++){ambient_render(out,1+j%256);if(j%20==0)ambient_note(j%4);}
  for(int j=0;j<2100;j++){if(j%700==0){ambient_scene((j/700)%3);ambient_param(WAVEFORM,50+j/700*25);ambient_param(OCTAVE,100);ambient_param(PITCH,100);}block();}
  ambient_init_quality(123,mode);for(int j=0;j<100;j++)block();
  assert(ambient_record_start());block();assert(ambient_record_frames()==25600);ambient_record_done();
 }
 puts("ambient DSP deterministic reset, stress, mute and pause checks passed");return 0;
}
