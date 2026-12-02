/* SPDX-License-Identifier: GPL-3.0-only */
#include "factory.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 assert(FACTORY_COUNT>=9);
 for(unsigned i=0;i<FACTORY_COUNT;i++){
  int v[PARAMS],w[PARAMS];for(int j=0;j<PARAMS;j++)v[j]=w[j]=77;
  factory_apply(i,v,UINT64_C(1)<<KEY);factory_apply(i,w,UINT64_C(1)<<KEY);
  assert(v[VOLUME]==77&&v[KEY]==77&&!memcmp(v,w,sizeof v));
  for(int j=0;j<PARAMS;j++)assert(v[j]>=0&&v[j]<=100);
  for(unsigned j=0;j<factory_presets[i].count;j++){factory_value x=factory_presets[i].settings[j];assert(x.param>=0&&x.param<PARAMS);if(x.param!=VOLUME&&x.param!=KEY)assert(v[x.param]==x.value);}
 }
 int v[PARAMS]=AMBIENT_DEFAULTS,w[PARAMS]=AMBIENT_DEFAULTS;
 factory_apply(FACTORY_COUNT,v,0);assert(!memcmp(v,w,sizeof v));
 puts("Factory presets: deterministic, bounded, preserve volume and locks");return 0;
}
