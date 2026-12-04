/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_NATURE_H
#define AMBIENT_NATURE_H
/* Independent soundscape with optional recorded nature clips. No allocation, I/O or locks
 * in the render path. All mutable state belongs to the audio thread. */
typedef struct {
 uint32_t rng, phase[3];
 unsigned wait[4], age[4], duration[4], step[4], clock;
 uint32_t clip_pos[NATURE_COUNT],clip_step;
 float slow, low, mid, gust, drops, mix[NATURE_COUNT];
} nature_t;
static nature_t nature;
#define NATURE_CLIP_RATE 22050u
#define NATURE_CLIP_MAX (NATURE_CLIP_RATE*12u)
static short *nature_clips[NATURE_COUNT];
static unsigned nature_clip_len[NATURE_COUNT];
static uint32_t nature_rand(void){
 uint32_t x=nature.rng;x^=x<<13;x^=x>>17;x^=x<<5;return nature.rng=x;
}
static void nature_reset(unsigned seed,unsigned rate){
 memset(&nature,0,sizeof nature);nature.rng=(seed^0xa7c18253u)|1u;
 nature.clip_step=(NATURE_CLIP_RATE*4096u+rate/2u)/rate;
 for(int i=0;i<4;i++)nature.wait[i]=rate*(1u+nature_rand()%3u);
}
/* Q12 fixed-point position, linear interpolation; no file I/O or division
 * in the per-sample playback path. Loops are crossfaded offline. */
static float nature_recorded(int id,int loop){
 unsigned len=nature_clip_len[id];
 if(!len)return 0;
 uint32_t pos=nature.clip_pos[id],end=len*4096u;
 if(pos>=end){if(!loop)return 0;pos-=end;}
 unsigned a=pos>>12,b=a+1;
 if(b>=len)b=loop?0:a;
 int x=nature_clips[id][a],y=nature_clips[id][b];
 int v=x+((y-x)*(int)(pos&4095u))/4096;
 nature.clip_pos[id]=pos+nature.clip_step;
 return v*(.22f/32768.f);
}
static int nature_needed(const float *target){for(int i=0;i<NATURE_COUNT;i++)if(target[i]>0||nature.mix[i]>.00001f)return 1;return 0;}
static float nature_step(unsigned rate,const float *target,float *pan){
 unsigned active=0,procedural=0;
 for(int i=0;i<NATURE_COUNT;i++){
  float delta=target[i]-nature.mix[i];
  if(delta>-.00001f&&delta<.00001f)nature.mix[i]=target[i];
  else nature.mix[i]+=delta*.0008f*time_scale;
  if(nature.mix[i]>.00001f){active|=1u<<i;if(!nature_clip_len[i])procedural|=1u<<i;}
 }
 if(!active){memset(nature.age,0,sizeof nature.age);return 0;}
 float high=0,water=0,breeze=1;
 if(procedural&((1u<<NATURE_THUNDER)|(1u<<NATURE_RAIN)|(1u<<NATURE_CREEK)|(1u<<NATURE_WATERFALL)|(1u<<NATURE_WIND))){
 uint32_t u=nature_rand();
 float n=((int)(u&65535u)-32768)/32768.f;
 nature.slow+=.0007f*time_scale*(n-nature.slow);
 nature.low+=.024f*time_scale*(n-nature.low);
 nature.mid+=.19f*time_scale*(n-nature.mid);
 nature.gust+=.00008f*time_scale*(nature.low-nature.gust);
 high=n-nature.mid;water=nature.mid-nature.low;
 breeze=1.f+12.f*nature.gust;
 if(breeze<.2f)breeze=.2f;
 if(breeze>1.8f)breeze=1.8f;
 if((u>>16)%160u==0)nature.drops=.4f;
 nature.drops*=1.f-.007f*time_scale;
 }
 float result=0;
 static const int continuous[]={NATURE_RAIN,NATURE_CREEK,NATURE_WATERFALL,NATURE_WIND};
 const float fallback[]={.065f*high+.035f*water+nature.drops*high*.08f,(water*.15f+high*.025f)*breeze,nature.mid*.13f+high*.055f,(nature.low*.45f+nature.slow*.5f)*breeze};
 for(int j=0;j<4;j++){int id=continuous[j];if(nature.mix[id]>.00001f)result+=nature.mix[id]*(nature_clip_len[id]?nature_recorded(id,1):fallback[j]);}
 /* Sparse events: thunder, birds, chimes, bells. Independent schedules. */
 static const int ids[]={NATURE_THUNDER,NATURE_BIRDS,NATURE_CHIMES,NATURE_BELLS};
 static const unsigned gaps[]={35,3,5,28}, lengths[]={5,2,4,5};
 for(int i=0;i<4;i++){
  if(!(active&(1u<<ids[i]))){nature.age[i]=0;continue;}
  if(target[ids[i]]>0&&nature.mix[ids[i]]<.01f)nature.wait[i]=1;
  if(!nature.age[i]){
   if(nature.wait[i]&&--nature.wait[i])continue;
   nature.age[i]=1;nature.duration[i]=rate*lengths[i];
   if(nature_clip_len[ids[i]]){nature.duration[i]=(unsigned)(((uint64_t)nature_clip_len[ids[i]]*rate+NATURE_CLIP_RATE-1)/NATURE_CLIP_RATE);nature.clip_pos[ids[i]]=0;}
   if(!nature_clip_len[ids[i]])nature.step[i]=(unsigned)((uint64_t)(i==1?1800u+nature_rand()%1100u:i==2?700u+nature_rand()%500u:220u+nature_rand()%220u)*UINT64_C(4294967296)/rate);
   if(i>0)nature.phase[i-1]=0;
  }
  unsigned age=nature.age[i],duration=nature.duration[i];
  float v=0;
  if(nature_clip_len[ids[i]]){
   v=nature_recorded(ids[i],0);
  }else{
  float p=(float)age/duration,env=(1.f-p)*(1.f-p);
  if(i==0){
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
  }
  result+=v*nature.mix[ids[i]];
  if(++nature.age[i]>=duration){nature.age[i]=0;nature.wait[i]=rate*(gaps[i]+nature_rand()%gaps[i]);}
 }
 *pan=water*.025f*((nature_clip_len[NATURE_RAIN]?0:nature.mix[NATURE_RAIN])+(nature_clip_len[NATURE_CREEK]?0:nature.mix[NATURE_CREEK])+(nature_clip_len[NATURE_WATERFALL]?0:nature.mix[NATURE_WATERFALL]));
 return result;
}
#endif
