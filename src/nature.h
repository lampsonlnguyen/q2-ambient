/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_NATURE_H
#define AMBIENT_NATURE_H
/* Independent soundscape with optional recorded bird and chime clips. No allocation, I/O or locks
 * in the render path. All mutable state belongs to the audio thread. */
typedef struct {
 uint32_t rng, phase[3];
 unsigned wait[4], age[4], duration[4], step[4], clock;
 float slow, low, mid, gust, drops, mix[NATURE_COUNT];
} nature_t;
static nature_t nature;
#define NATURE_CLIP_RATE 22050u
#define NATURE_CLIP_MAX (NATURE_CLIP_RATE*12u)
static short nature_clips[2][NATURE_CLIP_MAX];
static unsigned nature_clip_len[2];
static uint32_t nature_rand(void){
 uint32_t x=nature.rng;x^=x<<13;x^=x>>17;x^=x<<5;return nature.rng=x;
}
static void nature_reset(unsigned seed,unsigned rate){
 memset(&nature,0,sizeof nature);nature.rng=(seed^0xa7c18253u)|1u;
 for(int i=0;i<4;i++)nature.wait[i]=rate*(1u+nature_rand()%3u);
}
static float nature_step(unsigned rate,const float *target,float *pan){
 float active=0;
 for(int i=0;i<NATURE_COUNT;i++){
  nature.mix[i]+=(target[i]-nature.mix[i])*.0008f*time_scale;
  active+=nature.mix[i];
 }
 if(active<.00001f)return 0;
 uint32_t u=nature_rand();
 float n=((int)(u&65535u)-32768)/32768.f;
 nature.slow+=.0007f*time_scale*(n-nature.slow);
 nature.low+=.024f*time_scale*(n-nature.low);
 nature.mid+=.19f*time_scale*(n-nature.mid);
 nature.gust+=.00008f*time_scale*(nature.low-nature.gust);
 float high=n-nature.mid,water=nature.mid-nature.low;
 float breeze=1.f+12.f*nature.gust;
 if(breeze<.2f)breeze=.2f;
 if(breeze>1.8f)breeze=1.8f;
 if((u>>16)%160u==0)nature.drops=.4f;
 nature.drops*=1.f-.007f*time_scale;
 float result=nature.mix[NATURE_RAIN]*(.065f*high+.035f*water+nature.drops*high*.08f)
  +nature.mix[NATURE_CREEK]*(water*.15f+high*.025f)*breeze
  +nature.mix[NATURE_WATERFALL]*(nature.mid*.13f+high*.055f)
  +nature.mix[NATURE_WIND]*(nature.low*.45f+nature.slow*.5f)*breeze;
 /* Sparse events: thunder, birds, chimes, bells. Independent schedules. */
 static const int ids[]={NATURE_THUNDER,NATURE_BIRDS,NATURE_CHIMES,NATURE_BELLS};
 static const unsigned gaps[]={35,3,5,28}, lengths[]={5,2,4,5};
 for(int i=0;i<4;i++){
  if(nature.mix[ids[i]]<.00001f){nature.age[i]=0;continue;}
  if(target[ids[i]]>0&&nature.mix[ids[i]]<.01f)nature.wait[i]=1;
  if(!nature.age[i]){
   if(nature.wait[i]&&--nature.wait[i])continue;
   nature.age[i]=1;nature.duration[i]=rate*lengths[i];
   if((i==1||i==2)&&nature_clip_len[i-1])nature.duration[i]=(unsigned)((uint64_t)nature_clip_len[i-1]*rate/NATURE_CLIP_RATE);
   nature.step[i]=(unsigned)((uint64_t)(i==1?1800u+nature_rand()%1100u:i==2?700u+nature_rand()%500u:220u+nature_rand()%220u)*UINT64_C(4294967296)/rate);
   if(i>0)nature.phase[i-1]=0;
  }
  unsigned age=nature.age[i],duration=nature.duration[i];
  float p=(float)age/duration,env=(1.f-p)*(1.f-p),v=0;
  if((i==1||i==2)&&nature_clip_len[i-1]){
   unsigned index=(unsigned)((uint64_t)(age-1)*NATURE_CLIP_RATE/rate);
   if(index<nature_clip_len[i-1])v=nature_clips[i-1][index]*(.30f/32768.f);
  }else if(i==0){
   float attack=p<.12f?p/.12f:1.f;
   v=(nature.low*.75f+nature.slow*1.2f)*attack*env;
  }else{
   uint32_t *phase=&nature.phase[i-1];
   *phase+=nature.step[i];
   if(i==1){
    unsigned syllable=(age*5u/rate)%5u;
    unsigned sub=(age*5u)%rate;
    float q=(float)sub/rate;
    float chirp=q<.5f?q*2.f:(1.f-q)*2.f;
    *phase+=nature.step[i]/3u*(unsigned)(syllable%2u);
    if(syllable<3u)v=osc(*phase)*chirp*.15f*env;
   }else{
    float attack=age<rate/100u?(float)age/(rate/100u):1.f;
    v=(osc(*phase)+.35f*osc(*phase*3u)+.16f*osc(*phase*5u))*attack*env*(i==2?.12f:.045f);
   }
  }
  result+=v*nature.mix[ids[i]];
  if(++nature.age[i]>=duration){nature.age[i]=0;nature.wait[i]=rate*(gaps[i]+nature_rand()%gaps[i]);}
 }
 *pan=water*.025f*(nature.mix[NATURE_RAIN]+nature.mix[NATURE_CREEK]+nature.mix[NATURE_WATERFALL]);
 return result;
}
#endif
