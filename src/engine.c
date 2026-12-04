/* SPDX-License-Identifier: GPL-3.0-only */
#include "engine.h"
#include <stdint.h>
#include <stdatomic.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#define TABLE 2048
#define GRAINS 16
#define HISTORY (1u<<19)
#define HIST_MASK (HISTORY-1u)
static short history[HISTORY];
#define SAMPLE_MAX (FS*20u)
static short external[SAMPLE_MAX];
static unsigned external_len;
static short recording[SAMPLE_MAX*2u];
static unsigned rec_frames, rec_pos;
static int rec_ordered;
#define RECYCLE_MAX (FS*8u)
static short recycled[2][RECYCLE_MAX];
static unsigned recycled_len[2];
static atomic_int recycle_active,recycle_requested,recycle_enabled;
#define BUILTIN_LEN (FS*2u)
#define BUILTIN_COUNT 12
static short instruments[BUILTIN_COUNT][BUILTIN_LEN];
static int external_root=-1;
static unsigned instrument_recorded;
static const char *instrument_names[]={"Live","Felt Piano","Singing Bowl","Glass Bell","Choir","Strings","Soft Organ","Mallet","Harp","Warm Drone","Wind Chime","Rain","Ocean"};
const char *ambient_timbre_name(int value){unsigned n=(unsigned)(value<0?0:value>100?100:value)*13u/101u;return instrument_names[n];}
static atomic_uint held_notes, pressed_notes, loop_notes;
static atomic_int note_mode, note_crossfade;
static float held_env[4];
static uint32_t held_phase[4];
static struct {unsigned pos,frac,step; int source; float env;} direct_notes[4];
static unsigned perf_wait,perf_index;
static atomic_int rec_state; /* 0 rolling, 1 snapshot requested, 3 frozen snapshot */
static atomic_int source_enabled;

static unsigned hist_write,hist_count;
static uint32_t wow,flutter,noise_rng;
static float shimmer_buf[4096], diff_buf[4][512];
static unsigned shimmer_pos, shimmer_phase, diff_pos;
static float shimmer_feedback, shimmer_low;
static float chorus[2][2048], hp[2], grain_norm;
static unsigned chorus_pos;
static uint32_t wind_phase, chorus_phase, roam_phase;
static unsigned tune_key, tune_scale, tune_octave;
static const unsigned diff_len[4]={113,173,241,397};
static atomic_int sleep_gain, meter;
static float sleep_level;
#define DELAY 32768
static float wave_table[4][TABLE], band_table[5][3][TABLE], wave_select, left[DELAY], right[DELAY];
static const unsigned band_harmonics[5]={1,3,7,15,31};
static atomic_int params[PARAMS], scene, playing, freeze, pending;
static uint32_t rng, phase[4], inc[4];
static unsigned pos, tick, chord, grainwait, current_scene;
static float level, smooth[PARAMS], lp[2];
#define REV_SIZE 32768
static float rev[8][REV_SIZE], damp[8];
static unsigned revpos;
static const unsigned revlen[8]={11003,14503,19163,25471,12203,16607,21317,29201};
static int reverb_lines=8;
static int voicing[4];
static unsigned motif_pos,motif_variant,composition,composition_request,piece_chords;
static const unsigned char roots[8][8]={{48,53,57,55,48,50,53,55},{48,48,57,53,48,55,53,48},{48,55,57,55,53,48,50,55},{48,48,48,55,48,48,53,48},{48,55,57,52,53,48,50,55},{48,53,48,57,53,48,55,48},{48,50,55,48,48,53,50,48},{48,48,48,48,53,48,48,48}};
static const unsigned char phrases[8][8]={{0,2,1,2,3,1,2,0},{0,2,0,1,2,1,0,0},{0,1,2,3,2,1,0,2},{0,0,2,0,0,1,0,0},{0,1,2,1,3,2,1,0},{2,1,0,2,3,2,0,1},{0,3,2,1,0,2,3,1},{0,0,1,0,0,2,0,0}};
static const unsigned char chord_seconds[8]={10,14,5,22,7,13,16,25};
static const unsigned char note_tenths[8]={18,45,8,70,10,32,40,85};
static const unsigned char motifs[4][8]={{0,1,2,1,3,2,1,0},{0,2,1,3,2,1,0,1},{1,0,2,3,1,2,0,2},{0,1,3,2,1,0,2,1}};
static uint32_t pitch_table[128], drift[4], drift_step[4];
static unsigned chord_length, bell_wait;
static float mood[3];
static struct {uint32_t phase, step; float env, pan; unsigned age, len;} bells[6];
static uint32_t old_phase[4], old_inc[4];
static unsigned transition;
static unsigned dsp_rate=FS;
static float rate_scale=1.f, time_scale=1.f;
static unsigned diff_taps[4],shimmer_window;
static unsigned resample_phase;
static short resample_a[2],resample_b[2];
static int resample_ready;
#define TRANSITION (dsp_rate*3u)
static struct {uint32_t phase, step; unsigned age, len, read, fraction, rate; float pan, amp, inv_len, shape; int sampled, reverse;} grains[GRAINS];
static const int notes[3][4][4]={
 {{48,55,60,64},{45,52,57,60},{41,48,53,57},{43,50,55,59}},
 {{45,52,57,60},{41,48,53,57},{48,55,60,64},{43,50,55,59}},
 {{50,57,62,65},{46,53,58,62},{48,55,60,63},{45,52,57,60}}};
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static float osc(uint32_t p){return wave_table[0][p>>21];}
static atomic_int nature_volume[NATURE_COUNT];
#include "nature.h"
#include "wav.h"
int ambient_nature_load(int effect,const char *path){
 int i=effect;
 if(i<0||i>=NATURE_COUNT||!path)return 0;
 /* Only called before audio starts. Decode straight to 22.05 kHz,
  * then allocate precisely the populated frames. */
 unsigned len=wav_load_mono_rate(path,external,NATURE_CLIP_MAX,NATURE_CLIP_RATE);
 if(len<NATURE_CLIP_RATE)return 0;
 short *clip=malloc((size_t)len*sizeof *clip);
 if(!clip)return 0;
 memcpy(clip,external,(size_t)len*sizeof *clip);
 free(nature_clips[i]);nature_clips[i]=clip;nature_clip_len[i]=len;return 1;
}
void ambient_nature(int effect,int volume){if(effect>=0&&effect<NATURE_COUNT)atomic_store(&nature_volume[effect],volume<0?0:volume>100?100:volume);}
/* Phase increments are cycles per 2^32 samples. Select a table whose highest
 * harmonic stays below Nyquist; interpolate adjacent samples to suppress stepping. */
static unsigned voice_band(uint32_t step){if(step<=69273666u)return 4;if(step<=143165576u)return 3;if(step<=306783378u)return 2;if(step<=715827882u)return 1;return 0;}
static float lookup(const float *t,uint32_t p){unsigned i=p>>21;float f=(p&2097151u)*(1.f/2097152.f);return t[i]+(t[(i+1)&(TABLE-1)]-t[i])*f;}
static float voice(uint32_t p,uint32_t step){if(step>=2147483648u)return 0;unsigned band=voice_band(step);int a=(int)wave_select;if(a<0)a=0;if(a>3)a=3;int b=a<3?a+1:a;float f=wave_select-a;const float *ta=a?band_table[band][a-1]:wave_table[0],*tb=b?band_table[band][b-1]:wave_table[0];return lookup(ta,p)*(1.f-f)+lookup(tb,p)*f;}
static float harmonic_voice(uint32_t p,uint32_t step,unsigned h){if(step>2147483647u/h)return 0;return voice(p*h,step*h);}
/* Diatonic chord tones: the progression supplies a root, then stack scale thirds.
 * Pentatonic scales use their own five-note degree cycle. */
static int chord_note(unsigned s,unsigned c,int voice,int extra_octaves){
 static const unsigned char sc[7][7]={{0,2,4,5,7,9,11},{0,2,3,5,7,8,10},{0,2,4,7,9,0,0},{0,3,5,7,10,0,0},{0,2,3,5,7,9,10},{0,2,4,5,7,9,10},{0,2,4,6,7,9,11}};
 int key=atomic_load(&params[KEY])*12/101,scale=atomic_load(&params[SCALE])*7/101,oct=atomic_load(&params[OCTAVE])*3/101-1;
 int root=composition?roots[composition-1][c%8]:notes[s][c%4][0],len=(scale==2||scale==3)?5:7,pc=root%12,best=0,dist=99;
 for(int i=0;i<len;i++){int d=pc-sc[scale][i];if(d<0)d=-d;if(d<dist){dist=d;best=i;}}
 int degree=best+2*voice;
 int n=(root/12+oct+extra_octaves+degree/len)*12+key+sc[scale][degree%len];
 return n<0?0:n>127?127:n;
}
static uint32_t chord_step(unsigned s,unsigned c,int voice,int extra_octaves){return pitch_table[chord_note(s,c,voice,extra_octaves)];}
/* Select an octave inversion nearest the previous voice while retaining ascending voices. */
/* Keep ascending chord voices even when a high previous inversion would
 * otherwise exhaust the remaining range. Leave an octave of room per voice. */
static void next_voicing(unsigned s,unsigned c){
 int lower=23;
 for(int i=0;i<4;i++){
  int root=chord_note(s,c,i,0),best=-1,cost=999,upper=108-12*(3-i);
  for(int o=-10;o<=10;o++){
   int n=root+12*o;
   if(n<36||n>upper||n<=lower)continue;
   int d=n-voicing[i];if(d<0)d=-d;
   int penalty=d+(o<0?-o:o);
   if(penalty<cost){best=n;cost=penalty;}
  }
  /* The search bounds guarantee a pitch-class candidate in the available range. */
  if(best<0)best=lower+1;
  voicing[i]=best;lower=best;
 }
}
static int next_motif(void){unsigned p=motif_pos++&7u;int n=motifs[motif_variant&3u][p];if(p==7){if((rnd()&3u)==0)motif_variant=(motif_variant+1)%4;}return n;}
/* All twelve sounds are synthesized from original oscillator/noise recipes at startup. */
static float fm(uint32_t p,uint32_t mod,float depth){int32_t shift=(int32_t)(osc(mod)*depth*341782638.f);return osc(p+(uint32_t)shift);}
static void build_instruments(void){
 instrument_recorded=0;
 uint32_t seed=0x12345678u;float filtered=0;
 for(unsigned k=0;k<BUILTIN_COUNT;k++){
  uint32_t p=0,det=0;float peak=0;uint32_t base=(uint32_t)(261.6255653*4294967296.0/FS);
  /* Fractional-period Karplus–Strong string, and two formant resonators. */
  float pluck[169],f1=0,f1z=0,f2=0,f2z=0;unsigned kp=0;
  for(unsigned j=0;j<169;j++){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;pluck[j]=((int)(seed&65535u)-32768)/32768.f;}
  filtered=0;
  for(unsigned i=0;i<BUILTIN_LEN;i++){
   float t=(float)i/BUILTIN_LEN,tail=1.f-t,attack=t<.03f?t/.03f:1.f;
   p+=base;det+=base+base/127u;seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
   float noise=((int)(seed&65535u)-32768)/32768.f;filtered+=.035f*(noise-filtered);
   float a=osc(p),b=osc(p*2u),c=osc(p*3u),d=osc(p*5u),x=0;
   switch(k){
    case 0:{float env=tail*tail;float index=.25f+2.2f*env*env;x=(.65f*fm(p,p*2u,index)+.23f*fm(det,det*3u,index*.45f)+.12f*a)*env;break;}
    case 1:x=(.62f*a+.22f*osc(p*2u+p/9u)*tail+.10f*osc(p*5u+p/7u)*tail*tail+.06f*fm(p,p*3u,tail))*tail;break;
    case 2:x=(.68f*fm(p,p*3u+p/3u,1.4f*tail)+.22f*osc(p*4u+p/3u)*tail+.10f*d*tail*tail)*tail*tail;break;
    case 3:{float excitation=.55f*a+.23f*b+.12f*c+.08f*osc(p*4u)+.06f*d;float y1=.012f*excitation+1.97f*f1-.978f*f1z;float y2=.015f*excitation+1.92f*f2-.967f*f2z;f1z=f1;f1=y1;f2z=f2;f2=y2;x=(.48f*a+.22f*y1+.12f*y2+.08f*osc(det))*attack*tail;break;}
    case 4:{uint32_t vib=(uint32_t)i*439000u;int32_t phase_mod=(int32_t)(osc(vib)*18000000.f);uint32_t q=p+(uint32_t)phase_mod;float bow=osc(q)+.35f*osc(q*2u)+.20f*osc(q*3u)+.12f*osc(q*4u);x=(.55f*bow+.30f*osc(det)+.11f*filtered)*attack*tail;break;}
    case 5:x=(a+.25f*b+.12f*c+.08f*osc(p/2u))*attack*tail;break;
    case 6:x=(a+.45f*c*tail+.15f*d*tail)*tail*tail;break;
    case 7:{unsigned next=(kp+1)%169u;float z=pluck[kp];pluck[kp]=.997f*(.56f*z+.44f*pluck[next]);kp=next;x=(.75f*z+.25f*a*tail)*tail;break;}
    case 8:x=(.7f*a+.35f*osc(det)+.20f*osc(p/2u))*attack*tail;break;
    case 9:x=(a+.30f*osc(p*3u+p/4u)+.18f*d)*tail*tail;break;
    case 10:x=(noise*.32f+filtered*.9f)*(.65f+.35f*osc((uint32_t)i*32000u))*attack*tail;break;
    default:x=filtered*(.6f+.4f*osc((uint32_t)i*12000u))*attack*tail;break;
   }
   float fade=t<.004f?t/.004f:1.f;x*=fade*.55f;
   if(fabsf(x)>peak)peak=fabsf(x);
   instruments[k][i]=(short)(x*30000.f);
  }
  if(peak>.001f){float gain=.65f/peak;for(unsigned i=0;i<BUILTIN_LEN;i++)instruments[k][i]=(short)(instruments[k][i]*gain);}
 }
}
/* Rendered SoundFont notes use exactly the existing two-second C4 grain buffer.
 * Load before audio starts; failed imports leave the procedural patch intact. */
int ambient_instrument_load(int index,const char *path){
 if(index<0||index>=BUILTIN_COUNT||!path)return 0;
 unsigned n=wav_load_mono(path,external,BUILTIN_LEN);
 if(n<FS/2u)return 0;
 memcpy(instruments[index],external,n*sizeof(short));
 memset(instruments[index]+n,0,(BUILTIN_LEN-n)*sizeof(short));
 instrument_recorded|=1u<<index;return 1;
}
unsigned ambient_instrument_recorded(void){return instrument_recorded;}
/* Pitch estimate on a short, decimated window. Reject weak or unpitched input. */
static int estimate_root(const short *s,unsigned n){
 enum { N=1024, L=180 };float x[N],corr[L+1];
 if(n<N*4u)return -1;
 unsigned start=(n-N*4u)/2u;float mean=0,energy=0;
 for(unsigned i=0;i<N;i++){x[i]=s[start+i*4u]/32768.f;mean+=x[i];}mean/=N;
 for(unsigned i=0;i<N;i++){x[i]-=mean;energy+=x[i]*x[i];}if(energy<.02f)return -1;
 float best=0;unsigned lag=0;corr[0]=0;
 for(unsigned j=1;j<=L;j++){float ab=0,aa=0,bb=0;for(unsigned i=j;i<N;i++){ab+=x[i]*x[i-j];aa+=x[i]*x[i];bb+=x[i-j]*x[i-j];}corr[j]=aa*bb>1e-8f?ab/sqrtf(aa*bb):0;if(j>=8&&corr[j]>best){best=corr[j];lag=j;}}
 if(best<.72f)return -1;
 for(unsigned j=8;j<L;j++)if(corr[j]>=best*.90f&&corr[j]>=corr[j-1]&&corr[j]>=corr[j+1]){lag=j;break;}
 if(!lag)return -1;
 float fine=lag;if(lag>1&&lag<L){float denom=corr[lag-1]-2*corr[lag]+corr[lag+1];if(fabsf(denom)>.0001f)fine+=.5f*(corr[lag-1]-corr[lag+1])/denom;}
 int midi=(int)lroundf(69.f+12.f*log2f((FS/4.f/fine)/440.f));return midi>=24&&midi<=100?midi:-1;
}
int ambient_sample_root(void){return external_root;}
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
int bt_gain(int v){v=clamp(v,0,100);return 65536*(v<50?2*v:18*v-800)/1000;}
unsigned ambient_quality_rate(int mode){return mode==0?22050u:mode==1?32000u:44100u;}
void ambient_init(unsigned seed){ambient_init_quality(seed,2);}
void ambient_init_quality(unsigned seed,int quality){
 reverb_lines=quality==0?4:8;motif_pos=motif_variant=0;composition=composition_request=piece_chords=0;
 dsp_rate=ambient_quality_rate(quality);rate_scale=(float)dsp_rate/FS;time_scale=(float)FS/dsp_rate;
 nature_reset(seed,dsp_rate);for(int i=0;i<NATURE_COUNT;i++)atomic_store(&nature_volume[i],0);
 resample_phase=0;resample_ready=0;memset(resample_a,0,sizeof resample_a);memset(resample_b,0,sizeof resample_b);
 for(int i=0;i<4;i++)diff_taps[i]=(unsigned)(diff_len[i]*rate_scale);
 shimmer_window=(unsigned)(1024*rate_scale);shimmer_window&=~1u;
 external_len=rec_frames=rec_pos=0;rec_ordered=0;
 recycled_len[0]=recycled_len[1]=0;atomic_store(&recycle_active,-1);atomic_store(&recycle_requested,-1);atomic_store(&recycle_enabled,0);external_root=-1;atomic_store(&rec_state,0);atomic_store(&source_enabled,0);
 atomic_store(&held_notes,0);atomic_store(&pressed_notes,0);atomic_store(&loop_notes,0);atomic_store(&note_mode,NOTE_ONE_SHOT);atomic_store(&note_crossfade,80);memset(held_env,0,sizeof held_env);memset(held_phase,0,sizeof held_phase);perf_wait=perf_index=0;memset(direct_notes,0,sizeof direct_notes);
 hist_write=hist_count=wow=flutter=0;memset(history,0,sizeof history);sleep_level=1;atomic_store(&sleep_gain,1000);atomic_store(&meter,0);
 noise_rng=(seed^0x9e3779b9u)|1u;shimmer_pos=shimmer_phase=diff_pos=0;
 shimmer_feedback=shimmer_low=0;memset(shimmer_buf,0,sizeof shimmer_buf);memset(diff_buf,0,sizeof diff_buf);
 memset(chorus,0,sizeof chorus);memset(hp,0,sizeof hp);chorus_pos=wind_phase=chorus_phase=roam_phase=0;grain_norm=1; tune_key=tune_scale=0;tune_octave=50;
 rng=seed?seed:1;pos=tick=chord=grainwait=current_scene=0;level=0;
 chord_length=dsp_rate*14u;bell_wait=dsp_rate*2u;transition=TRANSITION;
 memset(bells,0,sizeof bells);memset(old_phase,0,sizeof old_phase);memset(old_inc,0,sizeof old_inc);
 for(int i=0;i<128;i++){double step=440.0*pow(2.0,(i-69)/12.0)*4294967296.0/dsp_rate;pitch_table[i]=(uint32_t)(step>1073741823.0?1073741823.0:step);}
 for(int i=0;i<4;i++){drift[i]=rnd();drift_step[i]=(unsigned)((3500u+1900u*(unsigned)i)*time_scale);}
 mood[0]=1; mood[1]=mood[2]=0;
 revpos=0;memset(rev,0,sizeof rev);memset(damp,0,sizeof damp);
 memset(left,0,sizeof left);memset(right,0,sizeof right);memset(grains,0,sizeof grains);memset(phase,0,sizeof phase);memset(lp,0,sizeof lp);
 for(int i=0;i<TABLE;i++){
  float phase=6.28318530718f*i/TABLE;
  wave_table[0][i]=sinf(phase);
  float tri=0,saw=0,pulse=0;
  for(int h=1;h<=31;h++){
   float q=sinf(phase*h);
   if(h&1){tri+=((h&2)?-1.f:1.f)*q/(h*h);pulse+=q/h;}
   saw+=(h&1?1.f:-1.f)*q/h;
  }
  wave_table[1][i]=tri*1.25f;
  wave_table[2][i]=saw*.72f;
  wave_table[3][i]=pulse*.55f;
 }
 for(int w=1;w<4;w++){float peak=0;for(int i=0;i<TABLE;i++)if(fabsf(wave_table[w][i])>peak)peak=fabsf(wave_table[w][i]);if(peak>0)for(int i=0;i<TABLE;i++)wave_table[w][i]/=peak;}
 /* Precompute band-limited tables once. Common normalization retains timbre
  * amplitude across table changes instead of boosting each narrow band. */
 for(unsigned b=0;b<5;b++)for(unsigned i=0;i<TABLE;i++){
  float p=6.28318530718f*i/TABLE,tri=0,saw=0,pulse=0;
  for(unsigned h=1;h<=band_harmonics[b];h++){float q=sinf(p*h);if(h&1){tri+=(h&2?-1.f:1.f)*q/(h*h);pulse+=q/h;}saw+=(h&1?1.f:-1.f)*q/h;}
  band_table[b][0][i]=tri*.78f;band_table[b][1][i]=saw*.55f;band_table[b][2][i]=pulse*.85f;
 }
 build_instruments();
 int defaults[PARAMS]=AMBIENT_DEFAULTS;
 for(int i=0;i<PARAMS;i++){atomic_store(&params[i],defaults[i]);smooth[i]=defaults[i]/100.f;}
 wave_select=smooth[WAVEFORM]*3.f;
 for(int i=0;i<4;i++){voicing[i]=chord_note(0,0,i,0);inc[i]=pitch_table[voicing[i]];}
 chord_length=(unsigned)(dsp_rate*(4.f+20.f*(1.f-smooth[TEMPO])));
 
 atomic_store(&scene,0);atomic_store(&playing,1);atomic_store(&freeze,0);atomic_store(&pending,0);
}
void ambient_param(int p,int v){if(p>=0&&p<PARAMS)atomic_store(&params[p],clamp(v,0,100));}
void ambient_scene(int s){atomic_store(&scene,clamp(s,0,2));}
void ambient_play(int on){atomic_store(&playing,!!on);}
void ambient_freeze(int on){atomic_store(&freeze,!!on);}
void ambient_sleep_gain(int permille){atomic_store(&sleep_gain,clamp(permille,0,1000));}
int ambient_meter(void){return atomic_load(&meter);}
/* Import only before audio starts. The external buffer is immutable thereafter. */
short *ambient_sample_buffer(void){return external;}
void ambient_sample_loaded(unsigned frames){external_len=frames<=SAMPLE_MAX?frames:0;external_root=estimate_root(external,external_len);/* Caller must stop audio before replacing the source. */for(int i=0;i<GRAINS;i++)if(grains[i].sampled==2)grains[i].age=grains[i].len;}
void ambient_source(int enabled){atomic_store(&source_enabled,!!enabled);}
int ambient_record_start(void){int idle=0;return atomic_compare_exchange_strong(&rec_state,&idle,1);}
int ambient_record_status(void){return atomic_load(&rec_state);}
unsigned ambient_record_frames(void){return atomic_load(&rec_state)==3?rec_frames:0;}
static void reverse_frames(unsigned a,unsigned b){while(a<b){--b;if(a>=b)break;for(unsigned ch=0;ch<2;ch++){short x=recording[2*a+ch];recording[2*a+ch]=recording[2*b+ch];recording[2*b+ch]=x;}a++;}}
const short *ambient_record_data(void){
 if(atomic_load(&rec_state)!=3)return 0;
 /* Audio thread freezes the ring before publishing ready. Reorder only in UI thread. */
 if(!rec_ordered){if(rec_frames==SAMPLE_MAX&&rec_pos){reverse_frames(0,rec_pos);reverse_frames(rec_pos,rec_frames);reverse_frames(0,rec_frames);}rec_pos=rec_frames%SAMPLE_MAX;rec_ordered=1;}
 return recording;
}
void ambient_record_done(void){if(atomic_load(&rec_state)==3)atomic_store(&rec_state,0);}
void ambient_recycle_enable(int enabled){atomic_store(&recycle_enabled,!!enabled);}
/* Main-thread publication: write only a slot that the render thread has released. */
int ambient_recycle_recording(void){
 const short *data=ambient_record_data();if(!data)return 0;
 int active=atomic_load(&recycle_active);if(active!=atomic_load(&recycle_requested))return 0;
 int slot=active==0?1:0;unsigned n=rec_frames>RECYCLE_MAX?RECYCLE_MAX:rec_frames;
 if(n<FS)return 0;
 unsigned start=rec_frames-n;
 for(unsigned i=0;i<n;i++)recycled[slot][i]=(short)(((int)data[2*(start+i)]+data[2*(start+i)+1])/2);
 recycled_len[slot]=n;atomic_store(&recycle_requested,slot);return 1;
}
void ambient_note(int note){atomic_store(&pending,clamp(note,0,3)+1);}
void ambient_note_mode(int mode,int crossfade_ms){mode=clamp(mode,0,NOTE_MODE_COUNT-1);if(atomic_exchange(&note_mode,mode)!=mode)ambient_notes_off();atomic_store(&note_crossfade,clamp(crossfade_ms,20,200));}
void ambient_note_on(int note){unsigned bit=1u<<clamp(note,0,3);if(atomic_load(&note_mode)==NOTE_LOOP){unsigned old=atomic_fetch_xor(&loop_notes,bit);if(old&bit)return;}atomic_fetch_or(&held_notes,bit);atomic_fetch_or(&pressed_notes,bit);}
void ambient_note_off(int note){atomic_fetch_and(&held_notes,~(1u<<clamp(note,0,3)));}
void ambient_notes_off(void){atomic_store(&held_notes,0);atomic_store(&pressed_notes,0);atomic_store(&loop_notes,0);}
static void grain(int n){
 for(int i=0;i<GRAINS;i++)if(grains[i].age>=grains[i].len){
  grains[i].phase=rnd();grains[i].step=chord_step(current_scene,chord,n,1+(rnd()%3==0?1:0));
  grains[i].age=0;grains[i].len=(unsigned)(dsp_rate*(.04f+1.46f*smooth[SIZE]));
  grains[i].shape=smooth[WINDOW];grains[i].reverse=(rnd()%100u)<(unsigned)(smooth[REVERSE]*100.f);
  float pitch=powf(2.f,2.f*smooth[PITCH]-1.f);
  double scaled_step=(double)grains[i].step*pitch;grains[i].step=scaled_step>2147483647.0?2147483647u:(uint32_t)scaled_step;
  grains[i].pan=.5f+((rnd()%1000)/1000.f-.5f)*smooth[SPREAD];grains[i].amp=.10f;
  grains[i].sampled=hist_count>=dsp_rate*4u && rnd()%4!=0;
  int timbre=atomic_load(&params[TIMBRE])*13/101;
  if(timbre>0)grains[i].sampled=timbre+2;
  else if(external_len>=2&&atomic_load(&source_enabled))grains[i].sampled=2;
  else if(atomic_load(&recycle_enabled)){int slot=atomic_load(&recycle_active);if(slot>=0&&rnd()%4u==0)grains[i].sampled=15+slot;}
  if(grains[i].sampled){
   float loc=smooth[POSITION]+((int)(rnd()%2001)-1000)/2000.f*smooth[SPRAY]+osc(roam_phase)*.5f*smooth[ROAM];
   if(loc<0)loc=0;
   if(loc>1)loc=1;
   grains[i].fraction=0;grains[i].rate=(unsigned)(pitch*65536.f);grains[i].amp=.25f;
   if(grains[i].sampled==1){
    unsigned span=(unsigned)(grains[i].len*(pitch+1.f))+4u;
    if(hist_count<=span*2u){grains[i].sampled=0;grains[i].amp=.10f;}
    else {unsigned delay=span+(unsigned)((hist_count-2u*span)*loc);grains[i].read=(hist_write-delay)&HIST_MASK;}
   }else{
    unsigned len=grains[i].sampled==2?external_len:grains[i].sampled>=15?recycled_len[grains[i].sampled-15]:BUILTIN_LEN;
    int root=grains[i].sampled==2?external_root:grains[i].sampled<=12?60:-1;
    if(root>=0){float ratio=powf(2.f,(chord_note(current_scene,chord,n,0)-root)/12.f)*pitch;
     if(ratio<.125f)ratio=.125f;
     if(ratio>4.f)ratio=4.f;
     grains[i].rate=(unsigned)(ratio*65536.f);}
    grains[i].rate=(unsigned)(grains[i].rate*time_scale);
    grains[i].read=(unsigned)(loc*(len-1));
   }
  }
  grains[i].inv_len=1.f/grains[i].len;
  break;
 }
}
static void change_chord(unsigned next_scene,unsigned next_chord){
 next_voicing(next_scene,next_chord);
 for(int i=0;i<4;i++){old_phase[i]=phase[i];old_inc[i]=inc[i];inc[i]=pitch_table[voicing[i]];}
 current_scene=next_scene;chord=next_chord;tick=0;
 chord_length=(unsigned)(dsp_rate*(4.f+20.f*(1.f-smooth[TEMPO])))*(85u+rnd()%31u)/100u;
 if(composition)chord_length=(unsigned)(dsp_rate*chord_seconds[composition-1]*(1.25f-.5f*smooth[TEMPO]))*(90u+rnd()%21u)/100u;
 transition=0;
}
static void bell(int n){
 for(int i=0;i<6;i++)if(bells[i].age>=bells[i].len){
 bells[i].phase=0; bells[i].step=chord_step(current_scene,chord,n,1+((rnd()%100)<(unsigned)(smooth[SPREAD]*60)?1:0));
 bells[i].age=0;bells[i].len=dsp_rate*(3u+rnd()%5u);
 if(composition){bells[i].len=dsp_rate*(composition==3?2u:composition==5?3u:composition==8?8u:5u);}
 bells[i].env=.045f+(rnd()%30)*.001f;bells[i].pan=.5f+((rnd()%1000)/1000.f-.5f)*smooth[SPREAD];break;
 }
}
static short pcm(float x){if(x>0.95f)x=.95f;if(x<-.95f)x=-.95f;return (short)(x*32767.f);}
static void render_dsp(short *out,int frames){
 int requested=atomic_load(&recycle_requested);
 if(requested!=atomic_load(&recycle_active)){
  /* Retire old grains before releasing their immutable sample slot to the UI. */
  for(int i=0;i<GRAINS;i++)if(grains[i].sampled>=15)grains[i].age=grains[i].len;
  atomic_store(&recycle_active,requested);
 }
 float p[PARAMS];for(int j=0;j<PARAMS;j++)p[j]=atomic_load(&params[j])/100.f;
 float nature_target[NATURE_COUNT];for(int i=0;i<NATURE_COUNT;i++)nature_target[i]=atomic_load(&nature_volume[i])/100.f;
 int mix_nature=nature_needed(nature_target);
 float sleep_target=atomic_load(&sleep_gain)/1000.f;
 int on=atomic_load(&playing),hold=atomic_load(&freeze),s=atomic_load(&scene),note=atomic_exchange(&pending,0);
 unsigned requested_style=(unsigned)atomic_load(&params[COMPOSITION])*10u/101u;
 if(requested_style!=composition_request&&transition>=TRANSITION){composition_request=requested_style;composition=requested_style==9?1+rnd()%8:requested_style;piece_chords=motif_pos=0;bell_wait=1;change_chord((unsigned)s,0);}
 if((unsigned)s!=current_scene&&transition>=TRANSITION)change_chord((unsigned)s,0);
 unsigned key=(unsigned)atomic_load(&params[KEY]),scale=(unsigned)atomic_load(&params[SCALE]),octave=(unsigned)atomic_load(&params[OCTAVE]);
 if((key!=tune_key||scale!=tune_scale||octave!=tune_octave)&&transition>=TRANSITION){tune_key=key;tune_scale=scale;tune_octave=octave;change_chord(current_scene,chord);}
 unsigned held=atomic_load(&held_notes),pressed=atomic_exchange(&pressed_notes,0),style=(unsigned)atomic_load(&params[STYLE])*6u/101u;
 int mode=atomic_load(&note_mode);unsigned latched=atomic_load(&loop_notes);
 unsigned fade=(unsigned)atomic_load(&note_crossfade)*FS/1000u;
 int direct=atomic_load(&params[TIMBRE])*13/101;
 if(!direct&&external_len>=2&&atomic_load(&source_enabled))direct=-1;
 for(int i=0;i<4;i++){
  if(direct_notes[i].source!=direct||!on)direct_notes[i].env=0;
  if(on&&(pressed&(1u<<i))){
   if(direct){
    int root=direct<0?external_root:direct<=10?60:-1;
    float ratio=root<0?1.f:powf(2.f,(chord_note(current_scene,chord,i,1)-root)/12.f);
    ratio*=powf(2.f,2.f*p[PITCH]-1.f);
    if(ratio<.125f)ratio=.125f;
    if(ratio>4.f)ratio=4.f;
    direct_notes[i].pos=direct_notes[i].frac=0;direct_notes[i].step=(unsigned)(ratio*time_scale*65536.f);
    direct_notes[i].source=direct;direct_notes[i].env=1.f;
   }else{if(style!=2)bell(i);if(style==0||style==5)grain(i);perf_wait=0;}
  }
 }
 uint32_t perf_pitch[4]={0};for(int i=0;i<4;i++)if((held&(1u<<i))||held_env[i]>.000001f)perf_pitch[i]=chord_step(current_scene,chord,i,1);
 /* RT60 mapping, recalculated once per callback rather than per sample. */
 float rt=1.5f+58.5f*smooth[DECAY]*smooth[DECAY];
 float decay[8];for(int j=0;j<reverb_lines;j++)decay[j]=powf(.001f,revlen[j]/(FS*rt));
 float reflection=2.f/reverb_lines;
 if(note&&on){grain(note-1);bell(note-1);}
 for(int f=0;f<frames;f++){
  /* Smooth control values every eighth sample; expensive control work stays off the hot path. */
  if((f&7)==0)for(int j=0;j<PARAMS;j++)smooth[j]+=(p[j]-smooth[j])*(.003993f*time_scale);
  wave_select=smooth[WAVEFORM]*3.f;
  /* Pause fades to silence within about one second, including nature sounds. */
  level+=((float)on-level)*((on?.0001f:.00025f)*time_scale);
  if(!on&&level<.00003f)level=0;
  if(on&&!hold&&++tick>=chord_length&&transition>=TRANSITION){if(composition_request==9&&++piece_chords>=16){composition=1+(composition+rnd()%7)%8;piece_chords=motif_pos=0;}change_chord(current_scene,(chord+1)%(composition?8:4));}
  if(on&&!hold&&bell_wait>0&&--bell_wait==0){if(composition){unsigned step=motif_pos++%8;unsigned k=composition-1;if(smooth[RATE]>.001f&&((composition!=4&&composition!=8)||step%3==0))bell(phrases[k][step]);bell_wait=(unsigned)(dsp_rate*(note_tenths[k]*.1f)*(1.5f-smooth[RATE])*(.85f+(rnd()%301)/1000.f));}else{if(smooth[RATE]>.001f)bell(next_motif());bell_wait=(unsigned)(dsp_rate*(.6f+8.f*(1-smooth[RATE]))*(.7f+(rnd()%601)/1000.f));}}
  for(int j=0;j<3;j++)mood[j]+=(((unsigned)j==current_scene?1.f:0.f)-mood[j])*(.00002f*time_scale);
  if(on&&!hold&&smooth[DENSITY]>.001f&&grainwait++>=(unsigned)(dsp_rate*(.04f+1.76f*(1-smooth[DENSITY])*(1-smooth[DENSITY])))){grainwait=0;grain((int)(rnd()%4));}
  float a=0,b=0;
  float mix=(float)transition/TRANSITION;
  if(transition<TRANSITION)transition++;
  float harmonic=.08f+.16f*mood[0]+.08f*mood[1];
  for(int i=0;i<4;i++){
   drift[i]+=drift_step[i];
   float lfo=osc(drift[i]), amp=.75f+.25f*lfo;
   uint32_t delta=(uint32_t)((float)inc[i]*(1.f+.004f*smooth[DRIFT]*lfo));
   phase[i]+=delta;
   float x=voice(phase[i],delta)+harmonic*harmonic_voice(phase[i],delta,2);
   if(mix<1){old_phase[i]+=old_inc[i];float old=voice(old_phase[i],old_inc[i])+harmonic*harmonic_voice(old_phase[i],old_inc[i],2);x=old*(1-mix)+x*mix;}
   x*=amp*smooth[PAD_GAIN]*(i<2?1.f:smooth[LAYERS]);
   a+=x*(i%2?.035f:.065f);b+=x*(i%2?.065f:.035f);
  }
  for(int i=0;i<6;i++)if(bells[i].age<bells[i].len){
   float t=(float)bells[i].age/bells[i].len;
   float attack=bells[i].age<dsp_rate/25u?(float)bells[i].age/(dsp_rate/25u):1.f;
   float tail=1.f-t;float env=attack*tail*tail*bells[i].env;
   bells[i].phase+=bells[i].step;bells[i].age++;
   float x=(voice(bells[i].phase,bells[i].step)+.26f*harmonic_voice(bells[i].phase,bells[i].step,3))*env*smooth[BELL_GAIN];
   a+=x*(1-bells[i].pan);b+=x*bells[i].pan;
  }
  /* Six playable styles: soft repeats, sustain, swell, arp, rolled chord, grain stream. */
  if(on&&held&&!direct){if(perf_wait)perf_wait--;else{
    unsigned n=perf_index++%4u;for(unsigned j=0;j<4&&!(held&(1u<<n));j++)n=(n+1)%4u;
    if(style==0){bell((int)n);grain((int)n);perf_wait=dsp_rate;}
    else if(style==3){bell((int)((n+perf_index)%4));perf_wait=dsp_rate/3u;}
    else if(style==4){bell((int)((n+perf_index)%4));perf_wait=(perf_index%4u)?dsp_rate/12u:dsp_rate;}
    else if(style==5){grain((int)n);perf_wait=dsp_rate/12u;}else perf_wait=dsp_rate/4u;
  }}else perf_wait=0;
  for(int i=0;i<4;i++){
   float target=(on&&!direct&&(held&(1u<<i))&&(style==1||style==2))?.085f:0;
   /* Independent attack and release: swell rises slowly, release avoids abrupt note cuts. */
   float coeff=target>held_env[i]?(style==2?.000035f:.00035f):.000075f;
   held_env[i]+=(target-held_env[i])*(coeff*time_scale);
   if(held_env[i]>.000001f){held_phase[i]+=perf_pitch[i];float v=(osc(held_phase[i])+(perf_pitch[i]<1073741824u?.12f*osc(held_phase[i]*2u):0))*held_env[i];a+=v*.65f;b+=v*.65f;}
  }
  for(int i=0;i<4;i++)if(direct_notes[i].env>.0001f){
   unsigned len=direct_notes[i].source<0?external_len:BUILTIN_LEN;
   const short *src=direct_notes[i].source<0?external:instruments[direct_notes[i].source-1];
   unsigned pos=direct_notes[i].pos;
   if(len<2){direct_notes[i].env=0;continue;}
    int looping=mode==NOTE_LOOP?!!(latched&(1u<<i)):mode==NOTE_SUSTAIN?!!(held&(1u<<i)):0;
    unsigned cross=fade<len/4?fade:len/4;
    unsigned start=len>FS/2u?len/4:0,end=len-1;
    if(cross>end-start)cross=end-start;
    unsigned span=end-start-cross;
    if(pos>=end){if(looping&&span){pos=start+cross+(pos-end)%span;direct_notes[i].pos=pos;}else{direct_notes[i].env=0;continue;}}
   float frac=direct_notes[i].frac/65536.f;
   float attack=pos<128?pos/128.f:1.f;
   float tail=!looping&&len-pos<256?(len-pos)/256.f:1.f;
   float sample=src[pos]*(1-frac)+src[pos+1]*frac;
    if(looping&&cross&&span&&pos>=end-cross){unsigned other=start+pos-(end-cross);float blend=(pos-(end-cross)+frac)/cross;sample=sample*(1-blend)+(src[other]*(1-frac)+src[other+1]*frac)*blend;}
    float x=sample/32768.f*.20f*direct_notes[i].env*attack*tail;
   a+=x;b+=x;
   unsigned advance=direct_notes[i].frac+direct_notes[i].step;
   direct_notes[i].pos+=advance>>16;direct_notes[i].frac=advance&65535u;
   if(mode!=NOTE_ONE_SHOT&&!looping)direct_notes[i].env*=1.f-.00015f*time_scale;
  }
  /* Capture dry pad/bell mix before grains and effects: no recursive feedback. */
  if(on&&!hold){
   float dry=(a+b)*.5f;
   if(dry>1)dry=1;
   if(dry< -1)dry=-1;
   history[hist_write]=(short)(dry*32767.f);
   hist_write=(hist_write+1)&HIST_MASK;
   if(hist_count<HISTORY)hist_count++;
  }
  float ga=0,gb=0;unsigned active=0;
  roam_phase+=(unsigned)(16531u*time_scale);
  for(int i=0;i<GRAINS;i++)if(grains[i].age<grains[i].len){
   active++;
   float t=(float)grains[i].age*grains[i].inv_len, env=4*t*(1-t);
   float triangle=1.f-fabsf(2.f*t-1.f);env=triangle*(1.f-grains[i].shape)+env*grains[i].shape;
   if(grains[i].reverse)grains[i].phase-=grains[i].step;else grains[i].phase+=grains[i].step;grains[i].age++;
   float source=0;
   if(grains[i].sampled){
    unsigned read=grains[i].read;
    float frac=grains[i].fraction/65536.f;
    unsigned advance=grains[i].fraction+grains[i].rate;
    if(grains[i].sampled>=2){
     unsigned len=grains[i].sampled==2?external_len:grains[i].sampled>=15?recycled_len[grains[i].sampled-15]:BUILTIN_LEN;
     const short *src=grains[i].sampled==2?external:grains[i].sampled>=15?recycled[grains[i].sampled-15]:instruments[grains[i].sampled-3];
     if(len<2||read>=len){grains[i].age=grains[i].len;continue;}
     unsigned next=grains[i].reverse?(read?read-1:len-1):(read+1==len?0:read+1);
     source=(src[read]*(1-frac)+src[next]*frac)/32768.f;
     unsigned skip=advance>>16;
     if(grains[i].reverse){while(skip--){read=read?read-1:len-1;}}
     else {while(skip--){if(++read==len)read=0;}}
     grains[i].read=read;
    }else{
     unsigned next=(read+(grains[i].reverse?HIST_MASK:1u))&HIST_MASK;
     source=(history[read]*(1-frac)+history[next]*frac)/32768.f;
     grains[i].read=(grains[i].reverse?read-(advance>>16):read+(advance>>16))&HIST_MASK;
    }
    grains[i].fraction=advance&65535u;
   }else source=voice(grains[i].phase,grains[i].step);
   float x=source*env*grains[i].amp*smooth[GRAIN_GAIN];
   ga+=x*(1-grains[i].pan);gb+=x*grains[i].pan;
  }
  static const float norms[17]={1,1,.84746f,.73529f,.64935f,.58140f,.52632f,.48077f,.44248f,.40984f,.38168f,.35714f,.33557f,.31646f,.29940f,.28409f,.27027f};
  float norm=norms[active];grain_norm+=(norm-grain_norm)*(.001f*time_scale);
  a+=ga*grain_norm;b+=gb*grain_norm;
  float cut=(.035f+.30f*smooth[TONE])*time_scale;if(cut>.95f)cut=.95f;
  lp[0]+=cut*(a-lp[0]);lp[1]+=cut*(b-lp[1]);
  /* Short stereo ensemble delay, modulated without heap allocations. */
  chorus_phase+=(unsigned)(39017u*time_scale);wind_phase+=(unsigned)(17003u*time_scale);
  float wet_ch=smooth[ENSEMBLE]*.32f;
  for(int j=0;j<2;j++){
   chorus[j][chorus_pos]=lp[j];
   float tap=(620.f+osc(chorus_phase+(j?0x40000000u:0))*140.f)*rate_scale;
   unsigned d=(unsigned)tap;float f=tap-d;
   float z=chorus[j][(chorus_pos-d)&2047u]*(1-f)+chorus[j][(chorus_pos-d-1)&2047u]*f;
   lp[j]+=(z-lp[j])*wet_ch;
   hp[j]+=((.003f+.018f*smooth[LOWCUT])*time_scale)*(lp[j]-hp[j]);
  }
  chorus_pos=(chorus_pos+1)&2047u;
  wow+=(unsigned)(29217u*time_scale);flutter+=(unsigned)(419287u*time_scale);
  float mod=osc(wow)*60.f*smooth[WOW]+osc(flutter)*12.f*smooth[FLUTTER];
  float tap=(14321.f+mod)*rate_scale;
  unsigned d=(unsigned)tap;float frac=tap-d;
  float dl=left[(pos-d)&(DELAY-1)]*(1-frac)+left[(pos-d-1)&(DELAY-1)]*frac;
  tap=(19763.f-mod)*rate_scale;d=(unsigned)tap;frac=tap-d;
  float dr=right[(pos-d)&(DELAY-1)]*(1-frac)+right[(pos-d-1)&(DELAY-1)]*frac;
  float fb=.25f+.50f*smooth[SPACE];
  left[pos]=lp[0]*level+dr*fb;right[pos]=lp[1]*level+dl*fb;
  pos=(pos+1)&(DELAY-1);
  /* Orthogonal Householder network: four lines in Eco, eight otherwise. */
  float v[8],sum=0;
  for(int j=0;j<reverb_lines;j++){
   float tap=(revlen[j]+osc(wind_phase+0x20000000u*(unsigned)j)*smooth[WIND]*48.f)*rate_scale;
   unsigned d=(unsigned)tap;float f=tap-d;
   float z=rev[j][(revpos-d)&(REV_SIZE-1)]*(1-f)+rev[j][(revpos-d-1)&(REV_SIZE-1)]*f;
   damp[j]+=((.04f+.45f*smooth[TONE])*time_scale)*(z-damp[j]);
   v[j]=damp[j];sum+=v[j];
  }
  /* Original allpass diffusion and feed-forward octave-up shimmer. */
  float diffuse=(lp[0]+lp[1]-(hp[0]+hp[1])*smooth[LOWCUT])*.5f*level;
  float dry_send=diffuse, diffusion=.15f+.60f*smooth[DIFFUSE];
  for(int j=0;j<4;j++){
   float z=diff_buf[j][(diff_pos-diff_taps[j])&511u];
   float q=diffuse-diffusion*z;
   diff_buf[j][diff_pos]=q;diffuse=z+diffusion*q;
  }
  diff_pos=(diff_pos+1)&511u;
  diffuse=dry_send*(1-smooth[DIFFUSE])+diffuse*smooth[DIFFUSE];
  /* Bounded feedback: damped octave-up return plus the new diffuse input. */
  shimmer_buf[shimmer_pos]=diffuse+.28f*smooth[SHIMMER]*shimmer_feedback;
  unsigned half=shimmer_window/2u,q1=shimmer_phase,q2=q1+half;if(q2>=shimmer_window)q2-=shimmer_window;
  float w1=1.f-(float)(q1>half?q1-half:half-q1)/half;
  float sh=shimmer_buf[(shimmer_pos-2u*shimmer_window+q1)&4095u]*w1+
           shimmer_buf[(shimmer_pos-2u*shimmer_window+q2)&4095u]*(1.f-w1);
  shimmer_pos=(shimmer_pos+1)&4095u;if(++shimmer_phase==shimmer_window)shimmer_phase=0;
  shimmer_low+=(.014f*time_scale)*(sh-shimmer_low);shimmer_feedback=(sh-shimmer_low)*.65f+.35f*shimmer_feedback;
  float send=.13f*(diffuse+sh*.5f*smooth[SHIMMER]);
  for(int j=0;j<reverb_lines;j++)rev[j][revpos]=send*(j&2?-1.f:1.f)+(v[j]-reflection*sum)*decay[j];
  revpos=(revpos+1)&(REV_SIZE-1);
  sleep_level+=(sleep_target-sleep_level)*(.0002f*time_scale);
  float gain=smooth[VOLUME]*level*sleep_level, wet=smooth[SPACE];
  float rev_l=0,rev_r=0;for(int j=0;j<reverb_lines;j++){if(j&1)rev_r+=v[j]*(j&2?-1.f:1.f);else rev_l+=v[j]*(j&2?-1.f:1.f);}
  float wet_norm=reverb_lines==8?.70710678f:1.f;
  float l=lp[0]+dl*wet*.4f+rev_l*wet*wet_norm;
  float r=lp[1]+dr*wet*.4f+rev_r*wet*wet_norm;
  /* Gentle bounded saturation, not a tape transport model. */
  noise_rng^=noise_rng<<13;noise_rng^=noise_rng>>17;noise_rng^=noise_rng<<5;
  float noise=((int)(noise_rng&65535u)-32768)/32768.f*.015f*smooth[HISS];
  l+=noise;r+=noise;
  float drive=1.f+smooth[DRIVE]*1.8f;
  l*=drive;r*=drive;
  l=l/(1.f+.25f*l*l);r=r/(1.f+.25f*r*r);
  if(mix_nature){float nature_pan=0,natural=nature_step(dsp_rate,nature_target,&nature_pan);l+=natural+nature_pan;r+=natural-nature_pan;}
  out[2*f]=pcm(l*gain);
  out[2*f+1]=pcm(r*gain);
 }
}
/* Batch internal rendering before streaming rational linear interpolation.
 * The two endpoint samples and phase persist across arbitrary callback sizes.
 * Record and recycle at the hardware sample rate, never the DSP rate. */
void ambient_render(short *out,int frames){
 if(frames<=0)return;
 int capture=atomic_load(&rec_state);if(capture==1&&rec_frames){rec_ordered=0;atomic_store(&rec_state,3);capture=3;}
 if(dsp_rate==FS)render_dsp(out,frames);
 else {
  for(int offset=0;offset<frames;){
   int n=frames-offset;if(n>256)n=256;
   short src[2*258];unsigned advance=(resample_phase+(unsigned)n*dsp_rate)/FS;
   unsigned need=advance+(resample_ready?0u:2u);
   if(need)render_dsp(src,(int)need);
   unsigned k=0;
   if(!resample_ready){memcpy(resample_a,src,2*sizeof(short));memcpy(resample_b,src+2,2*sizeof(short));k=2;resample_ready=1;}
   for(int i=0;i<n;i++){
    for(int ch=0;ch<2;ch++)out[2*(offset+i)+ch]=(short)(((int)resample_a[ch]*(int)(FS-resample_phase)+(int)resample_b[ch]*(int)resample_phase)/FS);
    resample_phase+=dsp_rate;
    if(resample_phase>=FS){resample_phase-=FS;memcpy(resample_a,resample_b,sizeof resample_a);memcpy(resample_b,src+2*k,sizeof resample_b);k++;}
   }
   offset+=n;
  }
 }
 int peak=0;
 for(int f=0;f<frames;f++){
  if(capture!=3){recording[2*rec_pos]=out[2*f];recording[2*rec_pos+1]=out[2*f+1];if(++rec_pos==SAMPLE_MAX)rec_pos=0;if(rec_frames<SAMPLE_MAX)rec_frames++;}
  int a=out[2*f],b=out[2*f+1];if(a<0)a=-a;if(b<0)b=-b;if(a>peak)peak=a;if(b>peak)peak=b;
 }
 atomic_store(&meter,peak);
}
