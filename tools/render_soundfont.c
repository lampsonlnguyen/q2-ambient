/* SPDX-License-Identifier: MIT
 * Offline SoundFont renderer for Ambient. TinySoundFont is fetched at a pinned
 * revision by render_soundfont.py; no third-party synth runs on the Q2. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#define TSF_IMPLEMENTATION
#include "tsf.h"
static void u16(FILE *f,unsigned v){fputc(v&255,f);fputc((v>>8)&255,f);}
static void u32(FILE *f,unsigned v){u16(f,v);u16(f,v>>16);}
enum{RATE=44100,FRAMES=RATE*2};
static short pcm[FRAMES];
int main(int argc,char **argv){
 if(argc!=4)return 2;
 char *end;long program=strtol(argv[2],&end,10);
 if(*end||program<0||program>127)return 2;
 tsf *s=tsf_load_filename(argv[1]);if(!s)return 3;
 int preset=tsf_get_presetindex(s,0,(int)program);
 if(preset<0){tsf_close(s);return 4;}
 tsf_set_output(s,TSF_MONO,RATE,-6.f);
 if(!tsf_set_max_voices(s,16)||!tsf_note_on(s,preset,60,.65f)){tsf_close(s);return 5;}
 tsf_render_short(s,pcm,RATE*3/2,0);
 tsf_note_off(s,preset,60);
 tsf_render_short(s,pcm+RATE*3/2,RATE/2,0);
 tsf_close(s);
 int peak=0;for(int i=0;i<FRAMES;i++){int v=abs((int)pcm[i]);if(v>peak)peak=v;}
 if(peak<32)return 6;
 float gain=fminf(4.f,22000.f/peak);
 for(int i=0;i<FRAMES;i++){
  float fade=i<220?(float)i/220:i>FRAMES-2205?(float)(FRAMES-1-i)/2205:1.f;
  pcm[i]=(short)(pcm[i]*gain*fade);
 }
 FILE *f=fopen(argv[3],"wb");if(!f)return 7;
 fwrite("RIFF",1,4,f);u32(f,36+2*FRAMES);fwrite("WAVEfmt ",1,8,f);u32(f,16);u16(f,1);u16(f,1);u32(f,RATE);u32(f,RATE*2);u16(f,2);u16(f,16);fwrite("data",1,4,f);u32(f,2*FRAMES);
 for(int i=0;i<FRAMES;i++)u16(f,(unsigned short)pcm[i]);
 int good=!ferror(f);return fclose(f)||!good?8:0;
}
