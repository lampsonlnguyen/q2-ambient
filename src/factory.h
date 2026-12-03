/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef AMBIENT_FACTORY_H
#define AMBIENT_FACTORY_H
#include "engine.h"
#include <stdint.h>
typedef struct { int param, value; } factory_value;
typedef struct {const char *name,*description,*wallpaper;int wall_id,scene; const factory_value *settings; unsigned count;} factory_preset;
static const factory_value factory_0[]={{DENSITY,24},{SPACE,72},{DECAY,65},{SHIMMER,20},{RATE,24},{PAD_GAIN,35},{GRAIN_GAIN,35},{BELL_GAIN,42},{TIMBRE,25},{SCALE,29},{DJ_DEPTH,15},{COMPOSITION,21}};
static const factory_value factory_1[]={{DENSITY,38},{SPACE,90},{DECAY,90},{SHIMMER,65},{RATE,12},{PAD_GAIN,65},{GRAIN_GAIN,42},{BELL_GAIN,15},{TIMBRE,70},{DRIFT,35},{DJ_DEPTH,20},{COMPOSITION,71}};
static const factory_value factory_2[]={{DENSITY,32},{SPACE,58},{DECAY,60},{SHIMMER,14},{RATE,35},{PAD_GAIN,28},{GRAIN_GAIN,50},{BELL_GAIN,38},{TIMBRE,10},{WOW,45},{FLUTTER,25},{HISS,18},{DJ_DEPTH,12},{COMPOSITION,51}};
static const factory_value factory_3[]={{DENSITY,50},{SPACE,80},{DECAY,75},{SHIMMER,25},{RATE,15},{PAD_GAIN,35},{GRAIN_GAIN,60},{BELL_GAIN,12},{TIMBRE,96},{SIZE,85},{ROAM,40},{DJ_DEPTH,15},{COMPOSITION,61}};
static const factory_value factory_spa[]={{COMPOSITION,11},{SCALE,29},{PAD_GAIN,35},{BELL_GAIN,65},{GRAIN_GAIN,25},{TIMBRE,10},{RATE,55},{SPACE,72},{DENSITY,20}};
static const factory_value factory_yoga[]={{COMPOSITION,31},{SCALE,58},{PAD_GAIN,30},{BELL_GAIN,65},{GRAIN_GAIN,30},{RATE,72},{TEMPO,65},{TIMBRE,25},{SPACE,50}};
static const factory_value factory_meditation[]={{COMPOSITION,41},{SCALE,29},{PAD_GAIN,65},{BELL_GAIN,30},{GRAIN_GAIN,12},{RATE,20},{SPACE,85},{DECAY,85}};
static const factory_value factory_sleep[]={{COMPOSITION,81},{PAD_GAIN,50},{BELL_GAIN,15},{GRAIN_GAIN,15},{RATE,12},{TONE,20},{SPACE,85},{DENSITY,10}};
static const factory_value factory_mix[]={{COMPOSITION,100},{PAD_GAIN,45},{BELL_GAIN,55},{GRAIN_GAIN,30},{RATE,50}};
static const factory_preset factory_presets[]={
 {"Spa & Massage","Soft piano and gentle phrases","Mist Forest",42,0,factory_spa,sizeof factory_spa/sizeof factory_spa[0]},
 {"Gentle Yoga","Flowing arpeggios","Lavender Fields",39,0,factory_yoga,sizeof factory_yoga/sizeof factory_yoga[0]},
 {"Deep Meditation","Sparse bells and drones","Moonlit Lake",42,0,factory_meditation,sizeof factory_meditation/sizeof factory_meditation[0]},
 {"Deep Sleep","Slow quiet harmonies","Aurora Ice",2,2,factory_sleep,sizeof factory_sleep/sizeof factory_sleep[0]},
 {"Auto Mix","Evolving composition styles","Dusk Lake",41,0,factory_mix,sizeof factory_mix/sizeof factory_mix[0]},
 {"Zen Garden","Soft bells and gentle reverb","Zen Garden",42,0,factory_0,sizeof factory_0/sizeof factory_0[0]},
 {"Deep Space","Long drones and shimmer","Saturn",2,2,factory_1,sizeof factory_1/sizeof factory_1[0]},
 {"Rainy Evening","Felt piano and warm tape","Rainy Cafe",39,1,factory_2,sizeof factory_2/sizeof factory_2[0]},
 {"Ocean Dreams","Slow granular textures","Vietnam Beach",41,1,factory_3,sizeof factory_3/sizeof factory_3[0]}
};
enum { FACTORY_COUNT=sizeof factory_presets/sizeof factory_presets[0] };
/* A factory sound starts from a reproducible baseline, but preserves master
 * volume and user-locked controls. It never writes a personal preset slot. */
static inline void factory_apply(unsigned index,int values[PARAMS],uint64_t locked){
 if(index>=FACTORY_COUNT)return;
 const int defaults[PARAMS]=AMBIENT_DEFAULTS;
 const factory_preset *p=&factory_presets[index];
 for(int i=0;i<PARAMS;i++)if(i!=VOLUME&&!(locked&(UINT64_C(1)<<i)))values[i]=defaults[i];
 for(unsigned j=0;j<p->count;j++){int k=p->settings[j].param;if(k!=VOLUME&&!(locked&(UINT64_C(1)<<k)))values[k]=p->settings[j].value;}
}
#endif
