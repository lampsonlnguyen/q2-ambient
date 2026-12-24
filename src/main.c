#include <errno.h>
/* SPDX-License-Identifier: GPL-3.0-only */
#include "engine.h"
#include "factory.h"
#include "environment.h"
#include "pixel_shader.h"
#include "platform.h"
#include "wheel.h"
#include "page.h"
#include "wav.h"
#include "wall_png.h"
#include "save_file.h"
#include "knob.h"
#include "ui_language.h"
#include "ui_glyphs.h"
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <stdint.h>
#include <dirent.h>
#include <strings.h>
static pix canvas[W*H];
static char ui_lang[12];
static ui_catalog ui_labels;
static const char *ui_tr(const char *s);
static unsigned ui_next(const char **s){const unsigned char *p=(const unsigned char *)*s;unsigned c=*p++;if(c>=0xc2&&c<=0xdf&&(*p&0xc0)==0x80)c=((c&31)<<6)|(*p++&63);else if(c>=0xe0&&c<=0xef&&p[0]&&p[1]&&(p[0]&0xc0)==0x80&&(p[1]&0xc0)==0x80){c=((c&15)<<12)|((p[0]&63)<<6)|(p[1]&63);p+=2;}*s=(const char *)p;return c;}
static int ui_glyph_index(unsigned cp){int lo=0,hi=(int)(sizeof ui_glyphs/sizeof ui_glyphs[0])-1;while(lo<=hi){int mid=(lo+hi)/2;if(ui_glyphs[mid].cp==cp)return mid;if(ui_glyphs[mid].cp<cp)lo=mid+1;else hi=mid-1;}return -1;}
static int ui_width(const char *s,int z){int width=0;while(*s){unsigned cp=ui_next(&s);int i=cp>=128?ui_glyph_index(cp):-1;width+=(i>=0?ui_glyphs[i].width:6)*z;}return width;}
static const char *ui_tr(const char *s){
 if(!ui_lang[0]||!s)return s;
 const char *t=ui_lookup(&ui_labels,s),*p=t;
 while(*p){unsigned cp=ui_next(&p);if(cp>=128&&ui_glyph_index(cp)<0)return s;}
 return t;
}
static const char *system_config(void){const char *config=getenv("AMBIENT_SYSTEM_CONFIG");return config&&*config?config:"/mnt/data/config.ini";}
static look_t look;
/* At launch, and as the menu opens: Auto's hour may have come. */
static void read_look(void){
 const char *config=system_config(),*slash=strrchr(config,'/');char card[512];time_t now=time(NULL);struct tm tm;
 int n=snprintf(card,sizeof card,"%.*sq2pod-theme",slash?(int)(slash-config)+1:0,config);
 look=look_read(config,n>0&&(size_t)n<sizeof card?card:"",getenv("Q2_POPUP"),localtime_r(&now,&tm)?tm.tm_hour:12);
}
static void ui_init(void){
 const char *config=system_config();
 if(!ui_system_language(config,ui_lang))return;
 char path[512];const char *slash=strrchr(config,'/');int n=slash?snprintf(path,sizeof path,"%.*s/q2-lang-%s.tsv",(int)(slash-config),config,ui_lang):snprintf(path,sizeof path,"q2-lang-%s.tsv",ui_lang);
 if(n>0&&(size_t)n<sizeof path)ui_load(&ui_labels,path,1);
}
static int values[PARAMS]=AMBIENT_DEFAULTS;
static int page=0;
static int quality=2, active_quality=2;
static const char *quality_names[]={"Eco 22 kHz","Balanced 32 kHz","High 44 kHz"};
static uint64_t locked;
static long long last_tap=-1000;
static int tap_param=-1;
static const int defaults[PARAMS]=AMBIENT_DEFAULTS;
static int is_locked(int p){return (locked>>p)&1u;}
static void tap_knob(int p,long long now){if(tap_param==p&&now-last_tap<=350){values[p]=defaults[p];tap_param=-1;}else{tap_param=p;last_tap=now;}}
static void randomize_sound(void){for(int p=0;p<PARAMS;p++){if(p==VOLUME||p==WARMTH||p==DJ_DEPTH||p==COMPOSITION||p==KEY||p==SCALE||is_locked(p))continue;int v=defaults[p]+rand()%41-20;values[p]=v<0?0:v>100?100:v;}}
enum { BANKS=9 };
static const int banks[BANKS][4]={{POSITION,SPRAY,SIZE,DENSITY},{DECAY,SPACE,SHIMMER,TONE},{RATE,SPREAD,LAYERS,DRIFT},{WOW,FLUTTER,HISS,DRIVE},{PAD_GAIN,GRAIN_GAIN,BELL_GAIN,VOLUME},{KEY,SCALE,WAVEFORM,TEMPO},{PITCH,REVERSE,ROAM,WINDOW},{WIND,ENSEMBLE,LOWCUT,DIFFUSE},{TIMBRE,OCTAVE,STYLE,DJ_DEPTH}};
static int editing;
static int selected=0, scene=0, playing=1, frozen=0, audio_ok, gain=65536;
static int hidden=1, auto_mode=1, auto_dj=1, live_mode, tape_view, sleep_index;
static int instrument_mode=NOTE_ONE_SHOT, instrument_fade=80;
static const char *const note_modes[]={"One Shot","Sustain","Infinite Loop"};
static int touch_note=-1,key_note=-1,dj_chapter,dj_recycle,dj_capture_pending;
/* Visible menus map to the existing action IDs, preserving all sound features. */
enum { MENU_ROOT, MENU_PRESETS, MENU_ADVANCED, MENU_SOUND, MENU_PERFORMANCE, MENU_SETTINGS, MENU_PERSONAL, MENU_NATURE };
enum { OPEN_PRESETS=26, OPEN_ADVANCED, OPEN_SOUND, OPEN_PERFORMANCE, OPEN_SETTINGS, PERSONAL_1=32, PERSONAL_2, PERSONAL_3, PERSONAL_4, DOWNLOAD_WALLPAPERS, EXIT_APP, OPEN_NATURE, NATURE_FIRST=50, SHADER_ACTION=59, SCREEN_OFF_ACTION=60, NOTE_MODE_ACTION=61, NOTE_FADE_ACTION=62 };
static int menu_level,menu_parent_row[8];
static const int menu_root[]={OPEN_PRESETS,1,2,10,OPEN_ADVANCED,22,DOWNLOAD_WALLPAPERS,EXIT_APP,SCREEN_OFF_ACTION};
static int wallpaper_jump_pending, wallpaper_jump_exit, exit_pending,screen_pending;
static int wallpaper_jump_supported(void){
 const char *path=getenv("AMBIENT_ADDON_CAPS");if(!path||!*path)path="/tmp/q2-addon.caps";
 FILE *f=fopen(path,"r");if(!f)return 0;char line[2048];int ok=0;
 if(fgets(line,sizeof line,f)){char *p=strtok(line," \t\r\n");while(p){if(!strcmp(p,"wallpaperjump")){ok=1;break;}p=strtok(NULL," \t\r\n");}}fclose(f);return ok;
}
/* Wallpapers' program, where Q2 Pod keeps it: .q2/apps/wallpapers when it is there and its q2app
 * says relocatable=1 (Q2 Pod 2.x), else .wallpapers at the card's root. 0 if it doesn't fit. */
int wallpapers_program(char *out,size_t cap){
 char manifest[512],text[512]="";int n=snprintf(out,cap,"%s/.q2/apps/wallpapers/q2-wallpapers",plat_media());
 if(n>0&&(size_t)n<cap&&access(out,X_OK)==0){
  snprintf(manifest,sizeof manifest,"%s/.q2/apps/wallpapers/q2app",plat_media());
  FILE *f=fopen(manifest,"r");size_t got=f?fread(text,1,510,f):0;if(f)fclose(f);text[got]=0;
  for(char *line=strtok(text,"\n");line;line=strtok(NULL,"\n"))if(!strcmp(line,"relocatable=1")||!strcmp(line,"relocatable=1\r"))return 1;
 }
 n=snprintf(out,cap,"%s/.wallpapers/q2-wallpapers",plat_media());
 return n>0&&(size_t)n<cap;
}
static int wallpapers_installed(void){char path[512];return wallpapers_program(path,sizeof path)&&access(path,X_OK)==0;}
static const int menu_presets[]={20,PERSONAL_1,PERSONAL_2,PERSONAL_3,PERSONAL_4};
static const int menu_personal[]={6,5};
static const int menu_advanced[]={3,OPEN_SOUND,OPEN_PERFORMANCE,9,OPEN_SETTINGS};
static const int menu_sound[]={7,8,25,15,16,17,OPEN_NATURE};
static const int menu_nature[]={NATURE_FIRST,NATURE_FIRST+1,NATURE_FIRST+2,NATURE_FIRST+3,NATURE_FIRST+4,NATURE_FIRST+5,NATURE_FIRST+6,NATURE_FIRST+7};
static const char *const nature_names[]={"Mild Thunder","Rainfall","Flowing Creek","Waterfall","Birdsong","Wind","Wind Chimes","Bells"};
static int nature_values[NATURE_COUNT];
static const int menu_performance[]={11,12,13,14,NOTE_MODE_ACTION,NOTE_FADE_ACTION};
static const int menu_settings[]={0,18,21,23,24,SHADER_ACTION};
static int shader_mode;
static shader_work shader_workspace;
static const int *menu_entries(int *count){
 switch(menu_level){
 case MENU_NATURE:*count=NATURE_COUNT;return menu_nature;
 case MENU_PERSONAL:*count=sizeof menu_personal/sizeof *menu_personal;return menu_personal;
 case MENU_PRESETS:*count=sizeof menu_presets/sizeof *menu_presets;return menu_presets;
 case MENU_ADVANCED:*count=sizeof menu_advanced/sizeof *menu_advanced;return menu_advanced;
 case MENU_SOUND:*count=sizeof menu_sound/sizeof *menu_sound;return menu_sound;
 case MENU_PERFORMANCE:*count=sizeof menu_performance/sizeof *menu_performance;return menu_performance;
 case MENU_SETTINGS:*count=sizeof menu_settings/sizeof *menu_settings;return menu_settings;
 default:*count=sizeof menu_root/sizeof *menu_root;return menu_root;
 }
}
static int menu_count(void){int n;menu_entries(&n);return n;}
static int menu_item(int row){int n;const int *items=menu_entries(&n);return row>=0&&row<n?items[row]:-1;}
static int quick_edit, brightness=-1, brightness_max;
static int visualizer=1;
static long long volume_until;
static const char *const visualizer_names[]={"Off","Spectrum","Waveform","Ambient Pulse"};
static char brightness_path[512];
static int screen_off, screen_saved_raw=-1,screen_fb_blank,screen_dim;
static int write_backlight_raw(int raw){
 FILE *f=fopen(brightness_path,"w");if(!f)return 0;
 int ok=fprintf(f,"%d\n",raw)>0;if(fclose(f)!=0)ok=0;return ok;
}
static int read_level(const char *path);
static int screen_blank(void){
 if(screen_off)return 1;
 /* Paint black before power-down so wake never flashes stale artwork. */
 memset(canvas,0,sizeof canvas);plat_show(canvas);
 screen_saved_raw=-1;screen_fb_blank=plat_screen_power(0);screen_dim=0;
#ifndef HOST
 if(!screen_fb_blank&&brightness>=0){
  int raw=read_level(brightness_path);
  if(raw>0&&write_backlight_raw(0))screen_saved_raw=raw;
 }
 if(!screen_fb_blank&&screen_saved_raw<0)screen_dim=plat_screen_dim(1);
#endif
 screen_off=1;
 return 1;
}
static int screen_wake(void){
 if(!screen_off)return 1;
 if(screen_saved_raw>=0&&!write_backlight_raw(screen_saved_raw))return 0;
 screen_saved_raw=-1;
 if(screen_fb_blank&&!plat_screen_power(1))return 0;
 screen_fb_blank=0;
 if(screen_dim&&!plat_screen_dim(0))return 0;
 screen_dim=0;screen_off=0;return 1;
}
static int read_level(const char *path){int v=-1;FILE *f=fopen(path,"r");if(f){if(fscanf(f,"%d",&v)!=1)v=-1;fclose(f);}return v;}
static void probe_brightness(void){
 DIR *d=opendir("/sys/class/backlight");if(!d)return;
 struct dirent *e;while((e=readdir(d))){
  if(e->d_name[0]=='.')continue;
  char p[512];int n=snprintf(p,sizeof p,"/sys/class/backlight/%s/max_brightness",e->d_name);
  if(n<0||(size_t)n>=sizeof p)continue;
  int max=read_level(p);if(max<=0||max>1000000)continue;
  n=snprintf(p,sizeof p,"/sys/class/backlight/%s/brightness",e->d_name);
  if(n<0||(size_t)n>=sizeof p||access(p,W_OK))continue;
  int cur=read_level(p);if(cur<0||cur>max)continue;
  memcpy(brightness_path,p,(size_t)n+1);brightness_max=max;brightness=(cur*100+max/2)/max;break;
 }closedir(d);
}
static int set_brightness(int pct){
 if(brightness<0)return 0;
 int raw=(pct*brightness_max+50)/100;if(raw<1)raw=1;
 FILE *f=fopen(brightness_path,"w");if(!f)return 0;
 int ok=fprintf(f,"%d\n",raw)>0;if(fclose(f)!=0)ok=0;
 if(ok)brightness=pct;
 return ok;
}
static int environment=ENV_OFF, env_density=50, env_speed=50, wall_interval=6, wall_random;
static int animation_page,wave_editor,wave_selected,wave_axis,wave_drag,wave_ignore_release;
/* Four perimeter vertices, each x/y in screen-relative percentages. */
static int wave_area[8]={0,67,100,67,100,100,0,100},wave_draft[8];
static wave_mask wave_cached_mask;
static const int wall_seconds[]={5,10,15,30,60,120,180,300,600,900,1800,0};
static const char *wall_intervals[]={"5 SEC","10 SEC","15 SEC","30 SEC","1 MIN","2 MIN","3 MIN","5 MIN","10 MIN","15 MIN","30 MIN","NEVER"};
static long long wall_changed,env_clock_at;
static uint32_t env_clock;
static void animation_adjust(int n);
static void centre_action(void);
#define SAMPLE_SLOTS 8
/* Dynamic catalog: only existing, correctly sized regular files are selectable. */
#define WALL_CAPACITY 512
#define WALL_PATH_LEN 384
#define ART_W 320
#define ART_H 375
static int wallpaper,wall_mode,wall_cached=-1,wall_picker,wall_previous,wall_previous_mode;
static int wall_count,wall_valid;
static char wall_filter[65]="all",wall_previous_filter[65]="all";
static int wall_previous_random;
static char wall_pack[WALL_CAPACITY][65],wall_favorite_key[WALL_CAPACITY][130];
static unsigned char wall_favorite[WALL_CAPACITY];
#define WALL_COUNT wall_count
static pix wall_pixels[ART_W*ART_H];
#define WALL_RAW_BYTES (ART_W*ART_H*2)
#define WALL_RGBA_BYTES (ART_W*ART_H*4)
static int wall_raw_size(const char *ext){if(!ext)return 0;if(!strcasecmp(ext,".rgb565"))return WALL_RAW_BYTES;if(!strcasecmp(ext,".rgba8888"))return WALL_RGBA_BYTES;return 0;}
static pix wall_fade_from[W*H];
static long long wall_fade_start=-1,wall_title_until=0;
#define WALL_FADE_MS 2000
static int read_wall(void);
static pix wall_color(unsigned v);
static unsigned wall_fade_alpha(long long now){if(wall_fade_start<0||now-wall_fade_start>=WALL_FADE_MS)return 256;long long elapsed=now-wall_fade_start;return elapsed<=0?0:(unsigned)(elapsed*256/WALL_FADE_MS);}
static int wall_ids[WALL_CAPACITY],wall_portrait[WALL_CAPACITY],wall_built_in[WALL_CAPACITY];
static char wall_names[WALL_CAPACITY][53],wall_paths[WALL_CAPACITY][WALL_PATH_LEN];
static int wall_id(const char *stem){
 if(!strcasecmp(stem,"custom"))return 6;
 if(!*stem||strlen(stem)>5)return -1;
 int v=0;for(const char *s=stem;*s;s++){if(*s<'0'||*s>'9')return -1;v=v*10+*s-'0';}
 if(v>99999)return -1;
 return v;
}
static int wall_is_portrait(int id){return id>=0&&id<=6;}
static int wall_filename_ok(const char *s){
 size_t n=strlen(s);if(!n||n>180||s[0]=='.')return 0;
 for(;*s;s++)if((unsigned char)*s<32||*s==127)return 0;
 return 1;
}
static int wall_full_path(char *out,size_t n,const char *relative){
 const char *prefix="shared/";int k;
 if(!strncmp(relative,prefix,strlen(prefix)))k=snprintf(out,n,"%s/lockscreenimage/packs/%s",plat_media(),relative+strlen(prefix));
 else if(!strncmp(relative,"system/",7))k=snprintf(out,n,"%s/lockscreenimage/%s",plat_media(),relative+7);
 else k=snprintf(out,n,"%s/%s",plat_dir(),relative);
 return k>=0&&(size_t)k<n;
}
static int wall_regular(const char *path,off_t size){
 struct stat st;return !lstat(path,&st)&&S_ISREG(st.st_mode)&&st.st_size==size;
}
/* Persist a bounded record per wallpaper using a stable shared ID or path. */
static char wave_key[WALL_PATH_LEN+8];
static void wave_current_key(char *key,size_t n){
 if(!WALL_COUNT){*key=0;return;}
 snprintf(key,n,"%s%s",wall_favorite_key[wallpaper][0]?"id:":"path:",wall_favorite_key[wallpaper][0]?wall_favorite_key[wallpaper]:wall_paths[wallpaper]);
}
static int wave_record_path(char *path,size_t n,const char *key,int temporary){
 uint64_t hash=UINT64_C(14695981039346656037);
 for(const unsigned char *p=(const unsigned char *)key;*p;p++){hash^=*p;hash*=UINT64_C(1099511628211);}
 char relative[80];snprintf(relative,sizeof relative,"wave-areas/%016llx.%s",(unsigned long long)hash,temporary?"tmp":"txt");
 return wall_full_path(path,n,relative);
}
static void wave_load(void){
 char key[sizeof wave_key];wave_current_key(key,sizeof key);
 if(!strcmp(key,wave_key))return;
 strcpy(wave_key,key);wave_rectangle(wave_area,0,100,67,100);
 char path[512],line[sizeof wave_key+2];
 if(!*key||!wave_record_path(path,sizeof path,key,0))return;
 FILE *f=fopen(path,"r");if(!f)return;
 if(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;
  if(!strcmp(line,key)&&fgets(line,sizeof line,f)){
   int v[8],a,b,c,d;char extra;
   if(sscanf(line,"POLY1 %d%d%d%d%d%d%d%d %c",&v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&v[6],&v[7],&extra)==8&&wave_polygon_valid(v))memcpy(wave_area,v,sizeof v);
   else if(sscanf(line,"%d%d%d%d %c",&a,&b,&c,&d,&extra)==4&&a>=0&&b<=100&&c>=0&&d<=100&&a<=b-5&&c<=d-5)wave_rectangle(wave_area,a,b,c,d);
  }
 }fclose(f);
}
static int wave_save(void){
 char dir[512],path[512],tmp[512];
 if(!*wave_key||!wall_full_path(dir,sizeof dir,"wave-areas")||!wave_record_path(path,sizeof path,wave_key,0)||!wave_record_path(tmp,sizeof tmp,wave_key,1))return 0;
 if(mkdir(dir,0755)&&errno!=EEXIST)return 0;
 FILE *f=fopen(tmp,"w");if(!f)return 0;
 int ok=fprintf(f,"%s\nPOLY1 %d %d %d %d %d %d %d %d\n",wave_key,wave_draft[0],wave_draft[1],wave_draft[2],wave_draft[3],wave_draft[4],wave_draft[5],wave_draft[6],wave_draft[7])>0;
 ok=save_file_close(f,ok);
 if(ok&&rename(tmp,path)==0){memcpy(wave_area,wave_draft,sizeof wave_area);return 1;}
 unlink(tmp);return 0;
}
static int wall_find_path(const char *path){
 for(int i=0;i<WALL_COUNT;i++)if(!strcmp(wall_paths[i],path))return i;
 return -1;
}
static int wall_find_id(int id){
 if(id<0)return -1;
 for(int i=0;i<WALL_COUNT;i++)if(wall_ids[i]==id)return i;
 return -1;
}
static int wall_effect_id(int id,const char *name){
 if(id>=0)return id;
 static const struct {const char *name;int id;} aliases[]={
 {"Dusk Lake",0},{"Moon Cove",1},{"Aurora Ice",2},{"Sunlit Meadow",3},{"Mist Forest",4},{"Desert Dawn",5},
 {"Sigiriya",37},{"New York",38},{"Snow Cabin",39},{"Huangshan",40},{"Vietnam Beach",41},{"Sakura Japan",42}
 };
 for(unsigned i=0;i<sizeof aliases/sizeof aliases[0];i++)if(!strcasecmp(name,aliases[i].name))return aliases[i].id;
 return -1;
}
static void wall_add(const char *relative,int id,int portrait,const char *name){
 if(WALL_COUNT>=WALL_CAPACITY||strlen(relative)>=WALL_PATH_LEN||wall_find_path(relative)>=0)return;
 int i=wall_count++;
 strcpy(wall_paths[i],relative);wall_pack[i][0]=0;wall_favorite_key[i][0]=0;wall_favorite[i]=0;wall_ids[i]=id;wall_portrait[i]=portrait;wall_built_in[i]=0;
 size_t k=0;for(;name[k]&&k<sizeof wall_names[i]-1;k++){
  unsigned char c=(unsigned char)name[k];wall_names[i][k]=(c>=32&&c<127)?(char)c:' ';
 }
 wall_names[i][k]=0;
}
static int wall_order(int a,int b){
 if(wall_built_in[a]!=wall_built_in[b])return wall_built_in[a]>wall_built_in[b];
 int ia=wall_ids[a]<0?100000:wall_ids[a],ib=wall_ids[b]<0?100000:wall_ids[b];
 if(ia!=ib)return ia<ib;
 return strcmp(wall_paths[a],wall_paths[b])<0;
}
static void wall_sort(void){
 for(int i=1;i<WALL_COUNT;i++)for(int j=i;j>0&&wall_order(j,j-1);j--){
  int t=wall_ids[j];wall_ids[j]=wall_ids[j-1];wall_ids[j-1]=t;
  t=wall_portrait[j];wall_portrait[j]=wall_portrait[j-1];wall_portrait[j-1]=t;
  t=wall_built_in[j];wall_built_in[j]=wall_built_in[j-1];wall_built_in[j-1]=t;
  char pk[65],fk[130];strcpy(pk,wall_pack[j]);strcpy(wall_pack[j],wall_pack[j-1]);strcpy(wall_pack[j-1],pk);strcpy(fk,wall_favorite_key[j]);strcpy(wall_favorite_key[j],wall_favorite_key[j-1]);strcpy(wall_favorite_key[j-1],fk);unsigned char fv=wall_favorite[j];wall_favorite[j]=wall_favorite[j-1];wall_favorite[j-1]=fv;
   char p[WALL_PATH_LEN],n[53];memcpy(p,wall_paths[j],sizeof p);memcpy(wall_paths[j],wall_paths[j-1],sizeof p);memcpy(wall_paths[j-1],p,sizeof p);
  memcpy(n,wall_names[j],sizeof n);memcpy(wall_names[j],wall_names[j-1],sizeof n);memcpy(wall_names[j-1],n,sizeof n);
 }
}
/* Store-managed packs retain their existing format and identity. */
static int shared_token(const char *s,size_t max){
 size_t n=strlen(s);if(!n||n>max||strstr(s,".."))return 0;
 if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')))return 0;
 for(;*s;s++)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')||*s=='-'||*s=='_'||*s=='.'))return 0;
 return 1;
}
static int wall_directory(const char *path){struct stat st;return !lstat(path,&st)&&S_ISDIR(st.st_mode);}
static void scan_shared_wallpapers(void){
 char root[512],dir[512],relative[WALL_PATH_LEN],path[512],marker[512];
 int k=snprintf(root,sizeof root,"%s/lockscreenimage",plat_media());
 if(k<0||(size_t)k>=sizeof root||!wall_directory(root))return;
 if(!wall_full_path(root,sizeof root,"shared/")||!wall_directory(root))return;
 DIR *packs=opendir(root);if(!packs)return;struct dirent *p;
 while(WALL_COUNT<WALL_CAPACITY&&(p=readdir(packs))){
  if(!shared_token(p->d_name,129))continue;
  k=snprintf(relative,sizeof relative,"shared/%.129s",p->d_name);
  if(k<0||(size_t)k>=sizeof relative||!wall_full_path(dir,sizeof dir,relative)||!wall_directory(dir))continue;
  k=snprintf(marker,sizeof marker,"%s/.pack",dir);
  if(k<0||(size_t)k>=sizeof marker)continue;
  struct stat st;if(lstat(marker,&st)||!S_ISREG(st.st_mode)||st.st_size<65||st.st_size>1024)continue;
  char pack_id[65]="";FILE *meta=fopen(marker,"r");if(meta){char digest[70],row[1025];if(fgets(digest,sizeof digest,meta)&&fgets(row,sizeof row,meta)){char *tab=strchr(row,'\t');if(tab){*tab=0;if(shared_token(row,64))strcpy(pack_id,row);}}fclose(meta);}
  DIR *images=opendir(dir);if(!images)continue;struct dirent *e;
  while(WALL_COUNT<WALL_CAPACITY&&(e=readdir(images))){
   const char *name=e->d_name;if(!wall_filename_ok(name)||!shared_token(name,136))continue;
   const char *ext=strrchr(name,'.');if(!wall_raw_size(ext)||ext==name)continue;
   k=snprintf(relative,sizeof relative,"shared/%.129s/%.136s",p->d_name,name);
   if(k<0||(size_t)k>=sizeof relative||!wall_full_path(path,sizeof path,relative)||!wall_regular(path,wall_raw_size(ext)))continue;
   char stem[181];size_t n=(size_t)(ext-name);memcpy(stem,name,n);stem[n]=0;
   int before=WALL_COUNT;wall_add(relative,-1,0,stem);
   if(WALL_COUNT>before&&pack_id[0]){size_t len=strlen(pack_id);if(!strncmp(stem,pack_id,len)&&stem[len]=='-'&&shared_token(stem+len+1,64)){strcpy(wall_pack[before],pack_id);snprintf(wall_favorite_key[before],sizeof wall_favorite_key[before],"%s/%s",pack_id,stem+len+1);}}

  }closedir(images);
 }closedir(packs);
}
static int wall_image_ext(const char *ext){return ext&&(!strcasecmp(ext,".png")||!strcasecmp(ext,".jpg")||!strcasecmp(ext,".jpeg"));}
static void scan_system_wallpapers(void){
 char dir[512],relative[WALL_PATH_LEN],path[512];
 if(!wall_full_path(dir,sizeof dir,"system/")||!wall_directory(dir))return;
 DIR *d=opendir(dir);if(!d)return;struct dirent *e;
 while(WALL_COUNT<WALL_CAPACITY&&(e=readdir(d))){
  const char *name=e->d_name;if(!wall_filename_ok(name))continue;
  const char *ext=strrchr(name,'.');if(!wall_image_ext(ext)||ext==name)continue;
  int n=snprintf(relative,sizeof relative,"system/%s",name);
  if(n<0||(size_t)n>=sizeof relative||!wall_full_path(path,sizeof path,relative)||!wall_image_probe(path))continue;
  char stem[181];size_t len=(size_t)(ext-name);memcpy(stem,name,len);stem[len]=0;
  wall_add(relative,-1,0,stem);
 }
 closedir(d);
}
static void scan_wallpapers(void){
 char previous[WALL_PATH_LEN]="";
 if(wall_count&&wallpaper>=0&&wallpaper<wall_count)strcpy(previous,wall_paths[wallpaper]);
 wall_count=0;wallpaper=0;wall_cached=-1;wall_valid=0;
 wall_ids[0]=-1;strcpy(wall_names[0],"NO WALLPAPERS");wall_paths[0][0]=0;wall_portrait[0]=0;
 char dir[512],relative[WALL_PATH_LEN],path[512],target[512];
 if(!wall_full_path(dir,sizeof dir,"wallpapers"))return;
 mkdir(dir,0755);
 DIR *d=opendir(dir);struct dirent *e;
 if(d){
  /* First import PNGs; a second directory pass sees the newly generated caches. */
  while((e=readdir(d))){
   const char *name=e->d_name;if(!wall_filename_ok(name))continue;
   const char *ext=strrchr(name,'.');if(!wall_image_ext(ext)||ext==name)continue;
   char stem[181];size_t n=(size_t)(ext-name);memcpy(stem,name,n);stem[n]=0;
   snprintf(relative,sizeof relative,"wallpapers/%.180s",name);
   if(!wall_full_path(path,sizeof path,relative))continue;
   snprintf(relative,sizeof relative,"wallpapers/%s.rgb565",stem);
   if(!wall_full_path(target,sizeof target,relative))continue;
   /* Preserve old PNG identities and caches; JPEGs are read directly. */
   if(!strcasecmp(ext,".png"))wall_png_convert(path,target,wall_is_portrait(wall_id(stem)));
   else if(wall_image_probe(path)){
    snprintf(relative,sizeof relative,"wallpapers/%.180s",name);
    wall_add(relative,wall_id(stem),0,stem);
   }
  }
  rewinddir(d);
  while((e=readdir(d))){
   const char *name=e->d_name;if(!wall_filename_ok(name))continue;
   const char *ext=strrchr(name,'.');if(!wall_raw_size(ext)||ext==name)continue;
   char stem[181];size_t n=(size_t)(ext-name);memcpy(stem,name,n);stem[n]=0;
   snprintf(relative,sizeof relative,"wallpapers/%.180s",name);
   if(!wall_full_path(path,sizeof path,relative)||!wall_regular(path,wall_raw_size(ext)))continue;
   int id=wall_id(stem);
   wall_add(relative,id,wall_raw_size(ext)==WALL_RAW_BYTES&&wall_is_portrait(id),stem);
  }
  closedir(d);
 }
 /* Retain support for existing installed wallpaper packs, without phantom slots. */
 for(int id=100;id<=115;id++){
  snprintf(relative,sizeof relative,"wallpaper-packs/%d/wallpaper.rgb565",id);
  if(!wall_full_path(path,sizeof path,relative)||!wall_regular(path,WALL_RAW_BYTES))continue;
  char label[32],np[512],nr[80];snprintf(label,sizeof label,"WALLPAPER %d",id);
  snprintf(nr,sizeof nr,"wallpaper-packs/%d/name.txt",id);
  if(wall_full_path(np,sizeof np,nr)){
   struct stat st;if(!lstat(np,&st)&&S_ISREG(st.st_mode)&&st.st_size>0&&st.st_size<=33){
    FILE *f=fopen(np,"r");if(f){char line[34];if(fgets(line,sizeof line,f)){size_t n=strcspn(line,"\r\n");if(n&&n<sizeof label){line[n]=0;memcpy(label,line,n+1);}}fclose(f);}
   }
  }
  wall_add(relative,id,0,label);
 }
 if(wall_full_path(path,sizeof path,"wallpapers/built-in-wallpapers.txt")){
  FILE *list=fopen(path,"r");
  if(list){
   char name[184];
   while(fgets(name,sizeof name,list)){
    size_t end=strcspn(name,"\r\n");
    if(!name[end])break;
    name[end]=0;
    if(!wall_filename_ok(name))continue;
    snprintf(relative,sizeof relative,"wallpapers/%.180s",name);
    int i=wall_find_path(relative);
    if(i>=0)wall_built_in[i]=1;
   }
   fclose(list);
  }
 }
 scan_shared_wallpapers();
 scan_system_wallpapers();
 char favpath[512];if(wall_full_path(favpath,sizeof favpath,"shared/.favorites.tsv")){struct stat st;if(!lstat(favpath,&st)&&S_ISREG(st.st_mode)&&st.st_size<=131072){FILE *ff=fopen(favpath,"r");if(ff){char line[132];while(fgets(line,sizeof line,ff)){char *end=strchr(line,'\n');if(!end&&!feof(ff)){int ch;while((ch=fgetc(ff))!=EOF&&ch!='\n'){}continue;}line[strcspn(line,"\r\n")]=0;if(!*line)continue;for(int i=0;i<WALL_COUNT;i++)if(!strcmp(line,wall_favorite_key[i]))wall_favorite[i]=1;}fclose(ff);}}}
 wall_sort();int prev=wall_find_path(previous);if(prev>=0)wallpaper=prev;
}
static int wall_matches(int i){if(!strcmp(wall_filter,"all"))return 1;if(!strcmp(wall_filter,"favorites"))return wall_favorite[i];if(!strcmp(wall_filter,"downloaded"))return !strncmp(wall_paths[i],"shared/",7);if(!strcmp(wall_filter,"built-in"))return wall_built_in[i];return wall_filter[0]=='@'&&!strcmp(wall_filter+1,wall_pack[i]);}
static int filtered_count(void){int n=0;for(int i=0;i<WALL_COUNT;i++)n+=wall_matches(i);return n;}
static int filter_next(int from,int step,int wrap){if(!WALL_COUNT)return from;int i=from;for(int j=0;j<WALL_COUNT;j++){i+=step;if(i<0||i>=WALL_COUNT){if(!wrap)return from;i=(i+WALL_COUNT)%WALL_COUNT;}if(wall_matches(i))return i;}return from;}
static void cycle_filter(void){char options[68][65]={{"all"},{"favorites"},{"downloaded"},{"built-in"}};int n=4,idx=0;for(int i=0;i<WALL_COUNT&&n<68;i++){if(!wall_pack[i][0])continue;int exists=0;for(int j=0;j<n;j++)if(options[j][0]=='@'&&!strcmp(options[j]+1,wall_pack[i]))exists=1;if(!exists){if(strlen(wall_pack[i])<64){options[n][0]='@';strcpy(options[n++]+1,wall_pack[i]);}}}for(int i=0;i<n;i++)if(!strcmp(options[i],wall_filter))idx=i;strcpy(wall_filter,options[(idx+1)%n]);if(!wall_matches(wallpaper)&&filtered_count()){wallpaper=filter_next(wallpaper,1,1);wall_cached=-1;}}
static void save_wall(void){
 char p[512],t[512];if(!wall_full_path(p,sizeof p,"wallpaper.txt")||!wall_full_path(t,sizeof t,"wallpaper.tmp"))return;
 FILE *f=fopen(t,"w");if(!f)return;
 int ok=fprintf(f,"%d %d %d\n%s\n%d %d %d %d\n",wall_ids[wallpaper],wall_mode,environment,WALL_COUNT?wall_paths[wallpaper]:"",env_density,env_speed,wall_interval,wall_random)>0;
 if(ok)ok=fprintf(f,"VISUALIZER %d\nFILTER %s\nSHADER1 %d\n",visualizer,wall_filter,shader_mode)>0;
 ok=save_file_close(f,ok);
 if(ok){if(rename(t,p))unlink(t);}else unlink(t);
}
static void load_wall(void){
 char p[512];if(!wall_full_path(p,sizeof p,"wallpaper.txt"))return;
 FILE *f=fopen(p,"r");if(!f)return;
 char line[WALL_PATH_LEN+2];int id,m,e=ENV_OFF;
 if(fgets(line,sizeof line,f)&&sscanf(line,"%d%d%d",&id,&m,&e)>=2&&m>=0&&m<4){
  wall_mode=m;if(e>=ENV_OFF&&e<ENV_COUNT)environment=e;
  int i=-1;if(fgets(line,sizeof line,f)){line[strcspn(line,"\r\n")]=0;i=wall_find_path(line);}
  int d,v,t,r;wall_random=m==2;if(fscanf(f,"%d%d%d%d",&d,&v,&t,&r)==4&&d>=0&&d<=100&&v>=0&&v<=100&&t>=0&&t<12&&(r==0||r==1)){env_density=d;env_speed=v;wall_interval=t;wall_random=r;}
  int vm;if(fscanf(f," VISUALIZER %d",&vm)==1&&vm>=0&&vm<4)visualizer=vm;
  char filter[65];if(fscanf(f," FILTER %64s",filter)==1&&(shared_token(filter,64)||(filter[0]=='@'&&shared_token(filter+1,63))))strcpy(wall_filter,filter);
  int sh;if(fscanf(f," SHADER1 %d",&sh)==1&&sh>=SHADER_OFF&&sh<SHADER_COUNT)shader_mode=sh;
  if(i<0)i=wall_find_id(id);
  if(i>=0)wallpaper=i;
 }
 fclose(f);
}
static pix wall_at(int x,int y){int crop=ART_W*H/W,offset=(ART_H-crop)/2;return wall_pixels[wall_portrait[wallpaper]?(offset+y*crop/H)*ART_W+x*ART_W/W:y*W+x];}
static void choose_wall(int w){if(!WALL_COUNT)return;int target=(w+WALL_COUNT)%WALL_COUNT;if(target==wallpaper)return;long long now=plat_ms();
 if(!screen_off&&!wall_picker&&read_wall()){
  unsigned alpha=wall_fade_alpha(now);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;pix to=wall_at(x,y);wall_fade_from[i]=alpha==256?to:env_mix(wall_fade_from[i],to,alpha);}
  wall_fade_start=now;
 }else wall_fade_start=-1;
 wallpaper=target;wall_cached=-1;wall_changed=now;wall_title_until=now+3000;save_wall();}
static void choose_wall_id(int id){int i=wall_find_id(id);if(i<0)for(int j=0;j<WALL_COUNT;j++)if(wall_effect_id(wall_ids[j],wall_names[j])==id){i=j;break;}if(i>=0&&i!=wallpaper)choose_wall(i);}
static int decode_wall(void){
 if(!WALL_COUNT)return 0;
 if(wall_cached==wallpaper)return wall_valid;
 wall_cached=wallpaper;wall_valid=0;char path[512];
 if(!wall_full_path(path,sizeof path,wall_paths[wallpaper]))return 0;
 const char *ext=strrchr(path,'.');
 if(wall_image_ext(ext))return wall_valid=wall_image_read(path,wall_pixels,wall_portrait[wallpaper]);
 int raw_size=wall_raw_size(ext);if(!raw_size||!wall_regular(path,raw_size))return 0;
 if(raw_size==WALL_RGBA_BYTES){
  FILE *f=fopen(path,"rb");if(!f)return 0;
  unsigned char row[W*4];size_t pos=0;
  while(pos<ART_W*ART_H){size_t n=ART_W*ART_H-pos;if(n>W)n=W;if(fread(row,4,n,f)!=n){fclose(f);return 0;}for(size_t i=0;i<n;i++){const unsigned char *v=row+4*i;wall_pixels[pos+i]=0xff000000u|((pix)v[0]<<16)|((pix)v[1]<<8)|v[2];}pos+=n;}
  wall_valid=fgetc(f)==EOF&&!ferror(f);fclose(f);return wall_valid;
 }
 /* Existing raw IDs and saved selections stay stable. Prefer original PNG
  * where available instead of expanding its quantized compatibility cache. */
 if(!strncmp(wall_paths[wallpaper],"wallpapers/",11)&&ext&&!strcasecmp(ext,".rgb565")){
  char source[512];size_t n=(size_t)(ext-path);
  if(n+5<=sizeof source){
   memcpy(source,path,n);memcpy(source+n,".png",5);
   if(wall_image_read(source,wall_pixels,wall_portrait[wallpaper]))return wall_valid=1;
   memcpy(source+n,".PNG",5);
   if(wall_image_read(source,wall_pixels,wall_portrait[wallpaper]))return wall_valid=1;
  }
 }
 FILE *f=fopen(path,"rb");if(!f)return 0;
 unsigned char row[ART_W*2+110];size_t pos=0;
 while(pos<ART_W*ART_H){
  size_t count=ART_W*ART_H-pos;if(count>sizeof row/2)count=sizeof row/2;
  if(fread(row,2,count,f)!=count){fclose(f);return 0;}
  for(size_t i=0;i<count;i++)wall_pixels[pos+i]=wall_color((unsigned)row[2*i]|((unsigned)row[2*i+1]<<8));
  pos+=count;
 }
 wall_valid=fgetc(f)==EOF&&!ferror(f);fclose(f);return wall_valid;
}
static int read_wall(void){
 if(wall_cached==wallpaper)return wall_valid;
 if(!decode_wall())return 0;
 if(shader_mode!=SHADER_OFF)shader_apply(wall_pixels,wall_portrait[wallpaper]?ART_W:W,wall_portrait[wallpaper]?ART_H:H,shader_mode,&shader_workspace);
 return 1;
}
static void browse_wall(int step){if(WALL_COUNT<2)return;choose_wall(filter_next(wallpaper,step<0?-1:1,1));}
static int wall_step(int w,int step){if(!WALL_COUNT)return 0;int sign=step<0?-1:1;for(int i=0;i<abs(step)&&i<WALL_COUNT;i++)w=filter_next(w,sign,0);return w;}
static pix wall_color(unsigned v){static const unsigned char c5[32]={0,8,16,24,32,41,49,57,65,74,82,90,98,106,115,123,131,139,148,156,164,172,180,189,197,205,213,222,230,238,246,255},c6[64]={0,4,8,12,16,20,24,28,32,36,40,44,48,52,56,60,64,68,72,76,80,85,89,93,97,101,105,109,113,117,121,125,129,133,137,141,145,149,153,157,161,165,170,174,178,182,186,190,194,198,202,206,210,214,218,222,226,230,234,238,242,246,250,255};return 0xff000000u|((pix)c5[(v>>11)&31]<<16)|((pix)c6[(v>>5)&63]<<8)|c5[v&31];}
static int ask, ask_row; /* the pop-up before a saved preset is replaced */
static int menu, menu_row, preset_slot, sample_available, sample_on;
static void menu_close_or_back(void){
 if(quick_edit){quick_edit=0;return;}
 if(menu_level==MENU_ROOT){menu=0;return;}
 int child=menu_level;menu_level=child==MENU_NATURE?MENU_SOUND:child==MENU_PERSONAL?MENU_PRESETS:child==MENU_PRESETS||child==MENU_ADVANCED?MENU_ROOT:MENU_ADVANCED;menu_row=menu_parent_row[child];
}
static void menu_reset(void){menu=1;menu_level=MENU_ROOT;menu_row=0;quick_edit=0;read_look();}
static int factory_open,factory_row;
static int help_open,help_page; /* help_open: 1 the topics, 2 one of them */
#define HELP_PAGES 6
static const char *help_titles[HELP_PAGES]={"Home","Sound Controls","Music Presets","Animation","Wallpapers","Relax & Listen"};
static const char *help_labels[HELP_PAGES][4]={
 {"Return","Wheel","Centre","Swipe Left or Right"},
 {"Wheel","Centre","Previous and Next","Return"},
 {"Factory Presets","Auto Mix","Auto DJ","Personal Presets"},
 {"Type","Density","Speed","Auto and Random"},
 {"Interval","Auto Off","Swipe","Crossfade"},
 {"Press Centre Twice","Wake the Screen","Sleep Timer","Hold Return"}};
static const char *help_lines[HELP_PAGES][4]={
 {"Opens the menu, then goes back","Sets the volume","Shows the sound knobs","Browses wallpapers"},
 {"Chooses a knob or turns it","Edits a knob, then finishes","Switch the sound page","Ends editing or hides the knobs"},
 {"In Presets, whole pieces that evolve","Moves between composition styles","Changes the sound slowly","Keep your own settings"},
 {"Picks a visual effect","Sets how heavy the effect is","Sets how fast the effect moves","Rotate and shuffle wallpapers"},
 {"5 seconds to 30 minutes, or Never","Keeps the same wallpaper","Browses wallpapers by hand","Two seconds between wallpapers"},
 {"Turns the screen off, music plays on","Press a button, the wheel or tap","In the menu, fades out later","Saves and closes Ambient"}};
static char sample_paths[SAMPLE_SLOTS][512];
static int sample_count, sample_index;
#define PACK_SLOTS 16
static char pack_names[PACK_SLOTS][32];
enum { BUILTIN_ROWS=13 };
static int pack_count, pack_index=-1, pack_open, pack_row;
static int timbre_value(int row){return (row*101+12)/13;}
static const char *message="";
static long long message_until;
static void say(const char *s){message=s;message_until=plat_ms()+2000;}
static void scan_samples(void){
 char dir[512],path[512];snprintf(dir,sizeof dir,"%s/samples",plat_dir());mkdir(dir,0755);
 DIR *d=opendir(dir);
 if(d){struct dirent *ent;while((ent=readdir(d))&&sample_count<SAMPLE_SLOTS){
  if(ent->d_name[0]=='.')continue;
  const char *ext=strrchr(ent->d_name,'.');if(!ext||strcasecmp(ext,".wav"))continue;
  size_t dl=strlen(dir),nl=strlen(ent->d_name);if(dl+nl+2>sizeof path)continue;
  memcpy(path,dir,dl);path[dl]='/';memcpy(path+dl+1,ent->d_name,nl+1);
  struct stat st;if(stat(path,&st)||!S_ISREG(st.st_mode))continue;
  memcpy(sample_paths[sample_count],path,dl+nl+2);sample_count++;
 }closedir(d);}
 for(int i=1;i<sample_count;i++)for(int j=i;j>0&&strcasecmp(sample_paths[j-1],sample_paths[j])>0;j--){char tmp[512];memcpy(tmp,sample_paths[j-1],sizeof tmp);memcpy(sample_paths[j-1],sample_paths[j],sizeof tmp);memcpy(sample_paths[j],tmp,sizeof tmp);}
 if(!sample_count){snprintf(path,sizeof path,"%s/sample.wav",plat_dir());if(access(path,R_OK)==0){snprintf(sample_paths[0],sizeof sample_paths[0],"%s",path);sample_count=1;}}
}
/* One named, single-sample instrument per directory. No executable content. */
static void scan_packs(void){
 char dir[512],path[512];int n=snprintf(dir,sizeof dir,"%s/instruments",plat_dir());
 pack_count=0;if(n<0||(size_t)n>=sizeof dir)return;
 mkdir(dir,0755);DIR *d=opendir(dir);if(!d)return;
 struct dirent *ent;
 while((ent=readdir(d))&&pack_count<PACK_SLOTS){
  size_t len=strlen(ent->d_name);
  if(!len||len>=sizeof pack_names[0]||ent->d_name[0]=='.')continue;
  if(strspn(ent->d_name,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_")!=len)continue;
  n=snprintf(path,sizeof path,"%s/%s",dir,ent->d_name);
  struct stat st;if(n<0||(size_t)n>=sizeof path||lstat(path,&st)||!S_ISDIR(st.st_mode))continue;
  n=snprintf(path,sizeof path,"%s/%s/instrument.wav",dir,ent->d_name);
  if(n<0||(size_t)n>=sizeof path||lstat(path,&st)||!S_ISREG(st.st_mode)||st.st_size<44||st.st_size>32*1024*1024)continue;
  memcpy(pack_names[pack_count++],ent->d_name,len+1);
 }
 closedir(d);
 for(int i=1;i<pack_count;i++)for(int j=i;j>0&&strcmp(pack_names[j-1],pack_names[j])>0;j--){
  char tmp[32];memcpy(tmp,pack_names[j-1],sizeof tmp);memcpy(pack_names[j-1],pack_names[j],sizeof tmp);memcpy(pack_names[j],tmp,sizeof tmp);
 }
}
static int load_pack(int index,int restart){
 if(index<0||index>=pack_count)return 0;
 char path[512];int n=snprintf(path,sizeof path,"%s/instruments/%s/instrument.wav",plat_dir(),pack_names[index]);
 if(n<0||(size_t)n>=sizeof path)return 0;
 struct stat st;if(lstat(path,&st)||!S_ISREG(st.st_mode)||st.st_size<44||st.st_size>32*1024*1024)return 0;
 /* Decode before stopping audio; one transient bounded buffer, never allocated in callback. */
 short *stage=malloc((size_t)AMBIENT_SAMPLE_MAX*sizeof *stage);
 if(!stage)return 0;
 unsigned frames=wav_load_mono(path,stage,AMBIENT_SAMPLE_MAX);
 if(frames<2){free(stage);return 0;}
 if(restart){plat_audio_stop();audio_ok=0;}ambient_source(0);
 memcpy(ambient_sample_buffer(),stage,(size_t)frames*sizeof *stage);
 free(stage);
 ambient_sample_loaded(frames);sample_available=sample_on=1;values[TIMBRE]=0;pack_index=index;
 ambient_source(1);ambient_param(TIMBRE,0);if(restart)audio_ok=plat_audio_start(ambient_render);
 return 1;
}
static int load_sample(int restart){
 if(sample_count<=0)return 0;
 if(restart){plat_audio_stop();audio_ok=0;}
 ambient_source(0);
 unsigned n=wav_load_mono(sample_paths[sample_index],ambient_sample_buffer(),AMBIENT_SAMPLE_MAX);
 ambient_sample_loaded(n);pack_index=-1;sample_available=n>=2;sample_on=sample_available;
 ambient_source(sample_on);
 if(restart)audio_ok=plat_audio_start(ambient_render);
 return sample_available;
}
static void next_sample(void){
 if(!sample_count){say("Add a WAV to samples");return;}
 sample_index=(sample_index+1)%sample_count;
 if(load_sample(1)){static char result[48];int root=ambient_sample_root();const char *keys[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};if(root>=0)snprintf(result,sizeof result,"Tuned from %s",keys[root%12]);else snprintf(result,sizeof result,"Sample loaded, not tuned");say(result);}else say("Can't load the sample");
}
static void menu_action(int row);
static void quick_adjust(int value){
 int action=menu_item(menu_row);
 if(value<0)value=0;
 if(value>100)value=100;
 if(action>=NATURE_FIRST&&action<NATURE_FIRST+NATURE_COUNT){int i=action-NATURE_FIRST;nature_values[i]=value;ambient_nature(i,value);return;}
 if(action==0){if(value<5)value=5;if(!set_brightness(value))say("Brightness unavailable");}
 
}
static const int sleep_minutes[]={0,15,30,60,120};
static long long sleep_end;
static void cycle_sleep(long long now){sleep_index=(sleep_index+1)%5;sleep_end=sleep_index?now+60000LL*sleep_minutes[sleep_index]:0;ambient_sleep_gain(1000);}
/* Original compact 5x7 glyphs, A-Z and digits. */
static const unsigned char glyph[36][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,1,14}};
static void rect(int x,int y,int w,int h,pix c){for(int j=y;j<y+h;j++)if(j>=0&&j<H)for(int i=x;i<x+w;i++)if(i>=0&&i<W)canvas[j*W+i]=c;}
static void text_raw(int x,int y,const char *s,int z,pix c){while(*s){unsigned ch=ui_next(&s);int gi=ch>=128?ui_glyph_index(ch):-1;if(gi>=0){for(int j=0;j<12;j++)for(int i=0;i<ui_glyphs[gi].width;i++)if(ui_glyphs[gi].bits[j]&(1u<<i))rect(x+i*z,y+(j-2)*z,z,z,c);x+=ui_glyphs[gi].width*z;continue;}int at=x;x+=6*z;if(ch>='a'&&ch<='z')ch-=32;
 {int x=at;
 if(ch=='#'){rect(x+z,y+z,z,5*z,c);rect(x+3*z,y+z,z,5*z,c);rect(x,y+2*z,5*z,z,c);rect(x,y+4*z,5*z,z,c);continue;}
 if(ch=='.'){rect(x+2*z,y+6*z,z,z,c);continue;}if(ch=='-'){rect(x,y+3*z,5*z,z,c);continue;}if(ch=='/'){for(int j=0;j<5;j++)rect(x+(4-j)*z,y+(j+1)*z,z,z,c);continue;}
 int n=ch>='A'&&ch<='Z'?(int)(ch-'A'):ch>='0'&&ch<='9'?(int)(26+ch-'0'):-1;if(n<0)continue;for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(glyph[n][j]&(16>>i))rect(x+i*z,y+j*z,z,z,c);}}}
static void text(int x,int y,const char*s,int z,pix c){const char *t=ui_tr(s);if(ui_width(t,z)>W-x-12&&t!=s)t=s;text_raw(x,y,t,z,c);}
static void apply(void){ambient_note_mode(instrument_mode,instrument_fade);for(int i=0;i<NATURE_COUNT;i++)ambient_nature(i,nature_values[i]);for(int i=0;i<PARAMS;i++)ambient_param(i,i==VOLUME?values[i]*gain/65536:values[i]);ambient_scene(scene);ambient_play(playing);ambient_freeze(frozen);ambient_recycle_enable(dj_recycle&&auto_dj);}
static pix blend(pix a,pix b,int t){
 unsigned rr=(((a>>16)&255)*(256-t)+((b>>16)&255)*t)>>8;
 unsigned gg=(((a>>8)&255)*(256-t)+((b>>8)&255)*t)>>8;
 unsigned bb=((a&255)*(256-t)+(b&255)*t)>>8;
 return 0xff000000u|(rr<<16)|(gg<<8)|bb;
}
static void landscape(long long ms,int top,int h){
 unsigned fade=wall_picker?256:wall_fade_alpha(ms);
 if(fade==256&&!wall_picker)wall_fade_start=-1;
 if(environment==ENV_OFF||wall_picker)ms=0;
 if(read_wall()){ /* Cover-fit legacy portrait artwork without stretching. */
  int crop=ART_W*h/W, offset=(ART_H-crop)/2;
  const int portrait=wall_portrait[wallpaper];
  for(int y=0;y<h;y++) {
   const pix *src=wall_pixels+(portrait?(offset+y*crop/h)*ART_W:(y*H/h)*W);
   pix *dst=canvas+(top+y)*W;const pix *from=wall_fade_from+(y*H/h)*W;
   if(!portrait){if(fade==256){memcpy(dst,src,W*sizeof *dst);}else{for(int x=0;x<W;x++)dst[x]=env_mix(from[x],src[x],fade);}}
   else if(fade==256){for(int x=0;x<W;x++)dst[x]=src[x*ART_W/W];}
   else{for(int x=0;x<W;x++)dst[x]=env_mix(from[x],src[x*ART_W/W],fade);}
  }
  /* Animation stays off in the wallpaper picker. */
  int effect_id=wall_effect_id(wall_ids[wallpaper],wall_names[wallpaper]);
  int effect=env_effect(environment,effect_id);
  if(!wall_picker&&effect!=ENV_OFF){
   if(effect==ENV_WATER)wave_load();
   const int *area=wave_editor?wave_draft:wave_area;
   if(effect==ENV_WATER){
    wave_mask_build(&wave_cached_mask,area,top,h);
    env_draw_mask(canvas,effect,effect_id,env_clock,top,h,ambient_meter(),env_density,&wave_cached_mask);
   }else env_draw_density(canvas,effect,effect_id,env_clock,top,h,ambient_meter(),env_density);
  }
  int strength=environment!=ENV_OFF&&effect!=ENV_WATER&&!wall_picker?ambient_meter()/1100:0;
  for(int i=0;i<strength&&i<18;i++){
   unsigned u=(unsigned)(i+1)*2654435761u;
   int x=30+(int)(u%(W-60)),y=top+50+(int)((u>>12)%(unsigned)(h-100));
   int a=(int)((ms/190+i*3)%12);if(a>6)a=12-a;
   canvas[y*W+x]=blend(canvas[y*W+x],0xfff8e5c4,a*15);
  }
  return;
 }
 static const pix zenith[]={0xff292343,0xff122c46,0xff0f1634};
 static const pix horizon[]={0xffab6575,0xff467b88,0xff49456f};
 static const pix moon[]={0xffffd2a3,0xffb6e4dc,0xffd2ceff};
 int water=top+h*62/100, cy=top+h*35/100, radius=24+(hidden?7:0)+ambient_meter()/6000;
 for(int y=0;y<h;y++)rect(0,top+y,W,1,blend(zenith[scene],horizon[scene],y*255/h));
 for(int i=0;i<56;i++){
 unsigned u=(unsigned)(i+1)*2654435761u;
 int x=8+u%(W-16),y=top+8+(u>>12)%(unsigned)(h/2);
 int bright=(int)((ms/900+i*7)%16);if(bright>8)bright=16-bright;
 rect(x,y,1+(i%9==0),1,blend(zenith[scene],moon[scene],110+bright*15));
 }
 for(int y=-radius;y<=radius;y++)for(int x=-radius;x<=radius;x++)
 if(x*x+y*y<=radius*radius)rect(W/2+x,cy+y,1,1,moon[scene]);
 for(int x=0;x<W;x++){
 float q=(float)x;
 int ridge=water-12+(int)(12*sinf(q*.037f)+8*sinf(q*.081f));
 rect(x,ridge,1,water-ridge,blend(zenith[scene],horizon[scene],85));
 int near=water-3+(int)(5*sinf(q*.06f)+3*sinf(q*.12f));
 rect(x,near,1,water-near+2,zenith[scene]);
 }
 for(int y=water;y<top+h;y++)rect(0,y,W,1,blend(horizon[scene],zenith[scene],120+(y-water)*120/(top+h-water)));
 for(int i=0;i<35;i++){
 unsigned u=(unsigned)(i+7)*2246822519u;
 int y=water+3+(int)(u%(unsigned)(top+h-water-3));
 int width=6+(y-water)/3+(int)((u>>17)%19);
 int x=(int)((u>>8)%W)+(int)(5*sinf((float)(ms%30000)*.00020944f+i));
 rect(x-width/2,y,width,1,blend(zenith[scene],moon[scene],65));
 }
 for(int i=0;i<14;i++){
 int y=water+5+i*(top+h-water-7)/14;
 int w=8+i*2+(int)(6*sinf((float)(ms%14000)*.0004488f+i));
 rect(W/2-w/2,y,w,1,blend(horizon[scene],moon[scene],110));
 }
}
/* Pixel instrument dial: dark face, radial ticks and a clear pointer. */
static void dial(int x,int y,int value,int active,pix c){
 (void)c;
 knob_draw(canvas,W,H,x,y,value,active,0);
}
static void outlined(int x,int y,const char *s,pix c){
 text(x-1,y, s,1,0xff0c1020);text(x+1,y,s,1,0xff0c1020);
 text(x,y-1,s,1,0xff0c1020);text(x,y+1,s,1,0xff0c1020);
 text(x,y,s,1,c);
}
static void outlined_center(int x,int y,const char *s,pix c){const char *t=ui_tr(s);if(ui_width(t,1)>2*(x<W-x?x:W-x)-4)t=s;outlined(x-ui_width(t,1)/2,y,t,c);}
/* Wallpaper names are user/content data, not translation keys. Keep them
 * inside the header's left column, clear of playback status. */
static void wallpaper_title(int x,int y,int max_chars,pix c){
 char label[53];size_t n=strlen(wall_names[wallpaper]);
 if(n>(size_t)max_chars){size_t keep=(size_t)max_chars-3;memcpy(label,wall_names[wallpaper],keep);memcpy(label+keep,"...",4);}
 else memcpy(label,wall_names[wallpaper],n+1);
 text_raw(x-1,y,label,1,0xff0c1020);text_raw(x+1,y,label,1,0xff0c1020);
 text_raw(x,y-1,label,1,0xff0c1020);text_raw(x,y+1,label,1,0xff0c1020);text_raw(x,y,label,1,c);
}
static const char *dj_mood_name(void){
 static const char *const moods[]={"DUSK","MOONLIT TIDE","STARRY NIGHT"};
 static const char *const chapters[]={"STILL WATER","LANTERNS","CATHEDRAL","STARS","DEEP","BLOOM"};
 return auto_dj?chapters[dj_chapter]:moods[scene];
}
static void wall_title_overlay(long long ms,pix c){
 if(ms>=wall_title_until)return;
 /* Blend only the small title region during the last half second. */
 pix old[9][278];
 int left=47,top=57;
 for(int y=0;y<9;y++)for(int x=0;x<278;x++)old[y][x]=canvas[(top+y)*W+left+x];
 wallpaper_title(48,58,46,c);
 int alpha=(int)(wall_title_until-ms);
 if(alpha<500)for(int y=0;y<9;y++)for(int x=0;x<278;x++){
  int i=(top+y)*W+left+x;canvas[i]=env_mix(old[y][x],canvas[i],(unsigned)(alpha*256/500));
 }
}
/* iPod-inspired inset pill: an understated edge, subtle face shading and
 * centered native-font lettering. Keep the original generous touch target. */
static void menu_button(pix c){
 enum { X=262,Y=14,BW=63,BH=30,R=15 };
 pix base=0xff000000u|look.page,ink=0xff000000u|look.ink;
 pix edge=blend(base,ink,look_classic(&look)?88:65);
 pix top=blend(base,ink,look_classic(&look)?43:23);
 pix bottom=blend(base,ink,look_classic(&look)?9:15);
 /* Four subpixel samples smooth the curved edge without a float or buffer. */
 for(int y=0;y<BH;y++)for(int x=0;x<BW;x++){
  int outer=0,inner=0;
  for(int sy=1;sy<=3;sy+=2)for(int sx=1;sx<=3;sx+=2){
   int px=x*4+sx,py=y*4+sy;
   int dx=px<R*4?R*4-px:px>(BW-R)*4?px-(BW-R)*4:0,dy=py-R*4;
   int d=dx*dx+dy*dy;
   outer+=d<=R*R*16;inner+=d<=(R-1)*(R-1)*16;
  }
  if(!outer)continue;
  pix face=blend(top,bottom,y*256/(BH-1));
  pix *p=&canvas[(Y+y)*W+X+x];
  *p=blend(*p,edge,outer*64);
  if(inner)*p=blend(*p,face,inner*64);
 }
 /* MENU alone evokes the clickwheel's printed key; no hamburger icon. */
 page_text(canvas,&look,X+5,Y+BH/2-7,BW-10,ui_tr("Menu"),15,1,PAGE_CENTER,look.ink);
}
static void edit_marker(int x,int y,pix c){(void)c;knob_focus(canvas,W,H,x,y);}
static void tint(int y0,int y1,pix color,int alpha){
 for(int y=y0;y<y1;y++)for(int x=0;x<W;x++)canvas[y*W+x]=blend(canvas[y*W+x],color,alpha);
}
static const char *names[BANKS][4]={{"POS","SPRAY","SIZE","DENSE"},{"DECAY","MIX","SHIMMER","TONE"},{"RATE","SPREAD","LAYERS","DRIFT"},{"WOW","FLUTTER","HISS","DRIVE"},{"PAD","GRAINS","BELLS","VOL"},{"KEY","SCALE","WAVE","TEMPO"},{"PITCH","REVERSE","ROAM","WINDOW"},{"WIND","ENS","LOWCUT","DIFFUSE"},{"SOUND","OCTAVE","STYLE","DJ"}};
static const char *hint[BANKS][4]={{"WHERE GRAINS ARE TAKEN FROM","RANDOM SAMPLE POSITION","LENGTH OF EACH GRAIN","HOW OFTEN GRAINS PLAY"},{"LENGTH OF REVERB TAIL","AMOUNT OF SPACE","OCTAVE UP REVERB COLOR","BRIGHTNESS OF REVERB"},{"HOW OFTEN NOTES PLAY","STEREO AND OCTAVE VARIATION","UPPER CHORD VOICE LEVEL","SLOW PITCH MOVEMENT"},{"SLOW DELAY PITCH WOBBLE","FAST DELAY PITCH WOBBLE","TAPE NOISE LEVEL","HARMONIC SATURATION"},{"PAD LEVEL","GRAIN LEVEL","BELL LEVEL","MASTER OUTPUT VOLUME"},{"ROOT NOTE","MUSICAL SCALE","OSCILLATOR SHAPE","CHORD CHANGE SPEED"},{"GRAIN PITCH ONE OCTAVE EACH WAY","CHANCE OF REVERSED GRAINS","SLOW SAMPLE POSITION MOVEMENT","GRAIN ENVELOPE SHAPE"},{"REVERB DELAY MODULATION","STEREO ENSEMBLE CHORUS","REMOVE LOWS FROM REVERB","REVERB INPUT DIFFUSION"},{"BUILT IN GRAIN SOUND","GLOBAL OCTAVE","LIVE NOTE BEHAVIOR","AUTO DJ EVOLUTION DEPTH"}};
static const char *styles[]={"SOFT","HOLD","SWELL","ARP","STRUM","GRAIN"};
static const int groups[3][3]={{0,6,4},{1,7,3},{2,5,8}};
static int group_of(int p){for(int g=0;g<3;g++)for(int b=0;b<3;b++)if(groups[g][b]==p)return g;return 0;}
static int bank_of(int p){int g=group_of(p);for(int b=0;b<3;b++)if(groups[g][b]==p)return b;return 0;}
static int step_page(int p,int delta,int tape){int g=group_of(p),b=bank_of(p);int i=(g*3+b+9+delta*(tape?3:1))%9;return groups[i/3][i%3];}
static void navigate_knobs(int n){int total=tape_view?36:42;int index=animation_page?36+selected:(group_of(page)*3+bank_of(page))*4+selected;index=(index+n%total+total)%total;animation_page=index>=36;if(animation_page)selected=index-36;else{page=groups[index/12][(index/4)%3];selected=index%4;}}
static void animation_adjust(int n){if(!n)return;switch(selected){case 0:environment=wheel_clamp(environment,n,ENV_COUNT-1);break;case 1:env_density=wheel_clamp(env_density,n,100);break;case 2:env_speed=wheel_clamp(env_speed,n,100);break;case 3:wall_interval=wheel_clamp(wall_interval,n,11);break;default:return;}wall_changed=plat_ms();save_wall();}
static int wave_available(void){return animation_page&&!hidden&&!live_mode&&!tape_view&&WALL_COUNT&&env_effect(environment,wall_effect_id(wall_ids[wallpaper],wall_names[wallpaper]))==ENV_WATER;}
static void wave_open(void){wave_load();memcpy(wave_draft,wave_area,sizeof wave_area);wave_selected=0;wave_axis=0;wave_drag=0;wave_ignore_release=0;wave_editor=1;editing=0;wall_fade_start=-1;}
static int wave_percent(int value){return value<0?0:value>100?100:value;}
static void wave_set(int x,int y){
 int candidate[8];memcpy(candidate,wave_draft,sizeof candidate);
 candidate[2*wave_selected]=wave_percent(x);candidate[2*wave_selected+1]=wave_percent(y);
 if(wave_polygon_valid(candidate))memcpy(wave_draft,candidate,sizeof candidate);
}
static int wave_screen(int percent,int extent){
 int v=percent*extent/100;return v>=extent?extent-1:v;
}
/* Put handles a few pixels in from the glass, even when the actual
 * vertices lie at the four masked screen corners. */
static int wave_handle_x(int i){
 int x=wave_screen(wave_draft[2*i],W);
 return x<22?22:x>W-23?W-23:x;
}
static int wave_handle_y(int i){
 int y=wave_screen(wave_draft[2*i+1],H);
 if(y<42)return 42;
 if(y>H-23)return H-23;
 return y;
}
static int wave_touch_percent(int pos,int extent){
 return wave_percent((pos*100+extent/2)/extent);
}
static void wave_close(int commit){if(commit&&!wave_save()){say("Can't save wave area");return;}wave_editor=0;wave_drag=0;wall_changed=plat_ms();}
static void centre_action(void){if(hidden){hidden=0;editing=0;return;}if(animation_page&&selected>=4){if(selected==4)wall_mode=wall_mode?0:(wall_random?2:1);else{wall_random=!wall_random;if(wall_mode)wall_mode=wall_random?2:1;}wall_changed=plat_ms();save_wall();editing=0;}else editing=!editing;}
static void change_page(int delta){if(!tape_view&&!live_mode){int i=animation_page?9:group_of(page)*3+bank_of(page);i=(i+10+delta)%10;animation_page=i==9;if(!animation_page)page=groups[i/3][i%3];}else{animation_page=0;page=step_page(page,delta,tape_view);}selected=0;editing=0;}
static void value_label(char *s,size_t n,int p,int v){
 float x=v/100.f;
 switch(p){
 case SIZE:snprintf(s,n,"%d MS",40+1460*v/100);break;
 case DENSITY:snprintf(s,n,"%.0f MS",40+1760*(1-x)*(1-x));break;
 case RATE:snprintf(s,n,"%.1f S",.6f+8*(1-x));break;
 case WOW:snprintf(s,n,"%.2f MS",60*x*1000/FS);break;
 case FLUTTER:snprintf(s,n,"%.2f MS",12*x*1000/FS);break;
 case DRIVE:snprintf(s,n,"%.1f DB",20*log10f(1+1.8f*x));break;
 case TIMBRE:snprintf(s,n,"SRC %d",v*13/101);break;
 case DECAY:snprintf(s,n,"%.1f S",1.5f+58.5f*x*x);break;
 case TEMPO:snprintf(s,n,"%d S",24-v/5);break;
 case PITCH:snprintf(s,n,"%.1f ST",24*x-12);break;
 case OCTAVE:snprintf(s,n,"%d OCT",v*3/101-1);break;
 case VOLUME:case PAD_GAIN:case GRAIN_GAIN:case BELL_GAIN:if(v)snprintf(s,n,"%.0f DB",20*log10f(x));else snprintf(s,n,"MUTE");break;
 default:snprintf(s,n,"%d PCT",v);break;
 }
}
static void wall_arrows(pix c){
 if(WALL_COUNT<2)return;
 for(int side=0;side<2;side++){
  int x=side?W-29:5;
  for(int y=104;y<148;y++)for(int xx=x;xx<x+24;xx++)canvas[y*W+xx]=blend(canvas[y*W+xx],0xff101622,160);
  for(int k=0;k<10;k++){
   int px=side?x+6+k:x+17-k;
   rect(px,116+k,2,2,c);rect(px,134-k,2,2,c);
  }
 }
}
/* Cache four small thumbnails, not four full-size wallpapers. */
#define FACTORY_THUMB_W 92
#define FACTORY_THUMB_H 46
static pix factory_thumbs[FACTORY_COUNT][FACTORY_THUMB_W*FACTORY_THUMB_H];
static int factory_thumb_ready[FACTORY_COUNT];
static int configured_factory_wall(const char *preset){
 char path[512],line[WALL_PATH_LEN+64];
 if(!wall_full_path(path,sizeof path,"wallpapers/preset-wallpapers.tsv"))return -1;
 FILE *file=fopen(path,"r");if(!file)return -1;
 int found=-1;
 while(fgets(line,sizeof line,file)){
  size_t end=strcspn(line,"\r\n");if(!line[end])break;
  line[end]=0;
  char *name=strchr(line,'\t');if(!name)continue;
  *name++=0;
  if(strcasecmp(line,preset)||!wall_filename_ok(name)||strchr(name,'/')||strchr(name,'\\'))continue;
  char relative[WALL_PATH_LEN];
  snprintf(relative,sizeof relative,"wallpapers/%.180s",name);
  found=wall_find_path(relative);
  break;
 }
 fclose(file);
 return found;
}
static int factory_wall(int index){
 int configured=configured_factory_wall(factory_presets[index].name);
 if(configured>=0)return configured;
 const char *preferred=factory_presets[index].wallpaper;
 int i=wall_find_id(factory_presets[index].wall_id);
 if(preferred)for(int j=0;j<WALL_COUNT;j++)if(!strcasecmp(wall_names[j],preferred))return j;
 if(i<0)for(int j=0;j<WALL_COUNT;j++)if(wall_effect_id(wall_ids[j],wall_names[j])==factory_presets[index].wall_id)return j;
 return i;
}
static void factory_prepare_thumbs(void){
 memset(factory_thumb_ready,0,sizeof factory_thumb_ready);
 int previous=wallpaper;
 for(int i=0;i<FACTORY_COUNT;i++){
  int w=factory_wall(i);if(w<0)continue;
  wallpaper=w;wall_cached=-1;
  if(!read_wall())continue;
  int sw=wall_portrait[w]?ART_W:W,sh=wall_portrait[w]?ART_H:H;
  int crop=sw*FACTORY_THUMB_H/FACTORY_THUMB_W,offset=(sh-crop)/2;
  for(int y=0;y<FACTORY_THUMB_H;y++)for(int x=0;x<FACTORY_THUMB_W;x++)
   factory_thumbs[i][y*FACTORY_THUMB_W+x]=wall_pixels[(offset+y*crop/FACTORY_THUMB_H)*sw+x*sw/FACTORY_THUMB_W];
  factory_thumb_ready[i]=1;
 }
 wallpaper=previous;wall_cached=-1;
}
static int personal_exists(int slot){
 char relative[32],path[512];snprintf(relative,sizeof relative,"preset%d.txt",slot+1);
 return wall_full_path(path,sizeof path,relative)&&access(path,R_OK)==0;
}
/* Approximate, level-reactive visualizer. No FFT, allocations or audio-thread work. */
static void draw_visualizer(long long ms,pix c){
 static unsigned char heights[16];
 if(!visualizer)return;
 int level=playing&&audio_ok?ambient_meter():0;
 int amplitude=level>0?2+level*42/(level+1800):0;
 unsigned tick=(unsigned)(ms/100);
 for(int i=0;i<16;i++){
  unsigned phase=(tick*(unsigned)(1+i%3)+(unsigned)(i*13))%24;
  int shape=phase<12?(int)phase:24-(int)phase;
  int target=amplitude*(7+shape)/19;
  heights[i]=(unsigned char)((heights[i]*2+target)/3);
 }
 int y=H-54;
 pix color=env_mix(0xffc4cbd8,c,96);
 if(visualizer==1){for(int i=0;i<16;i++)if(heights[i]){
  int x=W/2-60+i*8;rect(x-1,y-heights[i],3,heights[i],color);
 }}
 else if(visualizer==2){int prev=y-18;
  for(int i=0;i<16;i++){int yy=y-18+(i%2?1:-1)*(int)heights[i]/2;int x=W/2-60+i*8;
   for(int j=0;j<8&&i>0;j++)rect(x-8+j,prev+(yy-prev)*j/8,2,2,color);
   prev=yy;
  }
 }else if(amplitude){int width=amplitude*3;rect(W/2-width/2,y-2,width,3,color);}
}
static void toast(long long ms){if(*message&&(wallpaper_jump_pending||ms<message_until))page_message(canvas,&look,PAGE_MESSAGE,ui_tr(message));}
static const char *const wall_modes[]={"Manual","Rotate","Random","Match Mood"};
static const char *on_off(int on){return ui_tr(on?"On":"Off");}
/* The row of one menu entry. Its strings last until the next draw. */
static page_row_t menu_line(int action,long long ms){
 static char timer[24],sample[24],personal[4][32];page_row_t r={0};
 if(action>=PERSONAL_1&&action<=PERSONAL_4){int i=action-PERSONAL_1;snprintf(personal[i],sizeof personal[i],"Personal %d",i+1);r.label=personal[i];r.value=ui_tr(personal_exists(i)?"Saved":"Empty");r.opens=1;return r;}
 if(action>=NATURE_FIRST&&action<NATURE_FIRST+NATURE_COUNT){int i=action-NATURE_FIRST;r.label=ui_tr(nature_names[i]);r.meter=1+nature_values[i];r.editing=quick_edit&&menu_item(menu_row)==action;return r;}
 switch(action){
 case SHADER_ACTION:r.label="Pixel Shader";r.value=ui_tr(shader_names[shader_mode]);break;
 case OPEN_NATURE:r.label="Nature Sounds";r.opens=1;break;
 case 0:r.label="Brightness";if(brightness<0)r.value=ui_tr("Unavailable");else{r.meter=1+brightness;r.editing=quick_edit;}break;
 case 1:r.label="Visualizer";r.value=ui_tr(visualizer_names[visualizer]);break;
 case 2:r.label="Wallpapers";r.opens=1;break;
 case 3:r.label="Wallpaper Mode";r.value=ui_tr(wall_modes[wall_mode]);break;
 case 5:r.label="Save Preset";break;
 case 6:r.label="Load Preset";break;
 case 7:r.label="Source";r.value=values[TIMBRE]*13/101?ambient_timbre_name(values[TIMBRE]):sample_on?pack_index>=0?"Pack":"WAV":"Live";break;
 case 8:r.label="Sample";if(sample_count)snprintf(sample,sizeof sample,"%d of %d",sample_index+1,sample_count);r.value=sample_count?sample:ui_tr("None");break;
 case 9:r.label="Save Last 20 Seconds";if(ambient_record_status())r.value="Saving";break;
 case 10:r.label="Sleep Timer";if(sleep_end){long long left=(sleep_end-ms+59999)/60000;snprintf(timer,sizeof timer,"%d min",left<0?0:(int)left);}r.value=sleep_end?timer:ui_tr("Off");break;
 case 11:r.label="Auto DJ";r.value=on_off(auto_dj);break;
 case 12:r.label="Live Mode";r.value=on_off(live_mode);break;
 case 13:r.label="Tape View";r.value=on_off(tape_view);break;
 case 14:r.label="DJ Recycle";r.value=on_off(dj_recycle);break;
 case 15:r.label=!animation_page&&selected<4&&is_locked(banks[page][selected])?"Unlock Selected":"Lock Selected";break;
 case 16:r.label="Randomize Sound";break;
 case 17:r.label="New Piece";break;
 case 18:r.label="Quality";r.value=ui_tr(quality_names[quality]);break;
 case 20:r.label="Factory Presets";r.opens=1;break;
 case 21:r.label="Animation";r.value=ui_tr(env_names[environment]);break;
 case 22:r.label="Guide";r.opens=1;break;
 case 23:r.label="Export Sound";break;
 case 24:r.label="Import Sound";break;
 case 25:r.label="Instrument Packs";r.opens=1;break;
 case OPEN_PRESETS:r.label="Presets";r.opens=1;break;
 case OPEN_ADVANCED:r.label="Advanced";r.opens=1;break;
 case OPEN_SOUND:r.label="Sound Design";r.opens=1;break;
 case OPEN_PERFORMANCE:r.label="Performance";r.opens=1;break;
 case OPEN_SETTINGS:r.label="Settings";r.opens=1;break;
 case NOTE_MODE_ACTION:r.label="Instrument Mode";r.value=note_modes[instrument_mode];break;
 case NOTE_FADE_ACTION:{static char fade[16];snprintf(fade,sizeof fade,"%d ms",instrument_fade);r.label="Loop Crossfade";r.value=fade;break;}
 case SCREEN_OFF_ACTION:r.label="Screen Off";break;
 case EXIT_APP:r.label="Exit";break;
 default:r.label="Download More Wallpapers";r.opens=1;break;
 }
 r.label=ui_tr(r.label);return r;
}
static void animation_switch(int x,int on,int focus,const char *label,pix c){
 /* Explicit label and position of the thumb communicate state without color. */
 outlined(x,298,label,focus?c:0xffe8e9f2);
 int left=x+94,top=292;
 pix track=on?c:0xff535d70;
 for(int y=0;y<20;y++)for(int xx=0;xx<38;xx++){
  int dx=xx<10?xx-10:xx>27?xx-27:0,dy=y-10;
  if(dx*dx+dy*dy<=100)rect(left+xx,top+y,1,1,track);
 }
 int cx=left+(on?27:10);
 for(int y=-7;y<=7;y++)for(int xx=-7;xx<=7;xx++)if(xx*xx+y*y<=49)rect(cx+xx,top+10+y,1,1,0xfff4f4f4);
 if(focus){rect(x-3,315,135,1,c);}
}
static void draw_wave_editor(long long ms,pix c){
 landscape(ms,0,H);
 for(int i=0;i<4;i++){
  int j=(i+1)%4,x=wave_screen(wave_draft[2*i],W),y=wave_screen(wave_draft[2*i+1],H);
  int dx=wave_screen(wave_draft[2*j],W)-x,dy=wave_screen(wave_draft[2*j+1],H)-y;
  int steps=abs(dx)>abs(dy)?abs(dx):abs(dy);
  for(int k=0;k<=steps;k++)if((k/5)%2==0)rect(x+(steps?dx*k/steps:0),y+(steps?dy*k/steps:0),2,2,0xffe8e9f2);
 }
 tint(0,30,0xff101622,205);
 outlined(8,11,"CANCEL",0xffe8e9f2);outlined_center(W/2,11,"WAVE AREA",c);outlined(W-48,11,"SAVE",c);
 char label[64];snprintf(label,sizeof label,"POINT %d  X %d%%  Y %d%%",wave_selected+1,wave_draft[2*wave_selected],wave_draft[2*wave_selected+1]);
 outlined_center(W/2,37,label,c);
 outlined_center(W/2,49,"DRAG CORNER / PREV NEXT",0xffe8e9f2);
 outlined_center(W/2,61,wave_axis?"WHEEL: Y  PLAY: SWITCH AXIS":"WHEEL: X  PLAY: SWITCH AXIS",0xffe8e9f2);
 for(int i=0;i<4;i++){
  int x=wave_handle_x(i),y=wave_handle_y(i);
  for(int dy=-10;dy<=10;dy++)for(int dx=-10;dx<=10;dx++){
   int dist=dx*dx+dy*dy;if(dist<=100)rect(x+dx,y+dy,1,1,dist>=70||i==wave_selected?c:0xff101622);
  }
  char number[2]={(char)('1'+i),0};outlined_center(x,y-3,number,i==wave_selected?0xff101622:0xffe8e9f2);
 }
 toast(ms);plat_show(canvas);
}
static void draw(long long ms){
 static const pix accent[]={0xffffbd91,0xff9edcd4,0xffbec4ff};
 pix c=accent[scene], white=0xffe8e9f2, muted=0xff9aa6bb;
 if(wave_editor){draw_wave_editor(ms,c);return;}
 if(wall_picker){
  /* The picture between the title bar and its name; the page's ink on the page's paper. */
  char filter[82];const char *f=wall_filter[0]=='@'?wall_filter+1:!strcmp(wall_filter,"all")?ui_tr("All"):!strcmp(wall_filter,"favorites")?ui_tr("Favourites"):!strcmp(wall_filter,"downloaded")?ui_tr("Downloaded"):!strcmp(wall_filter,"built-in")?ui_tr("Built-in"):wall_filter;
  snprintf(filter,sizeof filter,"%s: %.64s",ui_tr("Filter"),f);
  landscape(ms,0,H);page_bar(canvas,&look,ui_tr("Wallpapers"));rect(0,266,W,H-266,0xff000000u|look.page);
  if(!filtered_count())page_text(canvas,&look,70,272,W-140,ui_tr("No wallpapers"),20,0,PAGE_CENTER,look.dim);
  else{
   int px=look_classic(&look)?27:20;
   page_text(canvas,&look,70,282-px/2,W-140,wall_valid?wall_names[wallpaper]:ui_tr("Missing file"),px,look_classic(&look),PAGE_CENTER,look.ink);
   page_chevron(canvas,&look,46,282,0,look.ink);page_chevron(canvas,&look,W-47,282,1,look.ink);
  }
  page_text(canvas,&look,60,296,W-120,filter,16,0,PAGE_CENTER,look.dim);
  toast(ms);plat_show(canvas);return;
 }
 if(pack_open){
  page_row_t rows[BUILTIN_ROWS+PACK_SLOTS]={0};
  for(int i=0;i<BUILTIN_ROWS;i++)rows[i].label=ambient_timbre_name(timbre_value(i));
  for(int i=0;i<pack_count;i++)rows[BUILTIN_ROWS+i].label=pack_names[i];
  page_list(canvas,&look,ui_tr("Instrument Packs"),0,rows,BUILTIN_ROWS+pack_count,pack_row);
  toast(ms);plat_show(canvas);return;
 }
 if(factory_open){
  page_row_t rows[FACTORY_COUNT]={0};int step=page_step(&look,1),first=page_first(&look,1,factory_row),x=look_classic(&look)?22:38;
  for(int i=0;i<FACTORY_COUNT;i++)rows[i]=(page_row_t){.label=ui_tr(factory_presets[i].name),.value=ui_tr(factory_presets[i].description),.x=x+FACTORY_THUMB_W+12};
  page_list(canvas,&look,ui_tr("Factory Presets"),1,rows,FACTORY_COUNT,factory_row);
  for(int i=first;i<FACTORY_COUNT;i++){
   int y=page_top(&look)+(i-first)*step+(step-FACTORY_THUMB_H)/2;
   static const pix colors[]={0xff94728b,0xff434c83,0xff506777,0xff387d83};
   for(int yy=0;yy<FACTORY_THUMB_H&&y+yy<H;yy++)for(int xx=0;xx<FACTORY_THUMB_W;xx++)
    canvas[(y+yy)*W+x+xx]=factory_thumb_ready[i]?factory_thumbs[i][yy*FACTORY_THUMB_W+xx]:blend(colors[i%4],0xff101622,yy*3);
  }
  plat_show(canvas);return;
 }
 if(help_open){
  page_row_t rows[HELP_PAGES]={0};
  if(help_open==2){
   for(int i=0;i<4;i++){rows[i].label=ui_tr(help_labels[help_page][i]);rows[i].value=ui_tr(help_lines[help_page][i]);}
   page_list(canvas,&look,ui_tr(help_titles[help_page]),1,rows,4,-1);
  }else{
   for(int i=0;i<HELP_PAGES;i++){rows[i].label=ui_tr(help_titles[i]);rows[i].opens=1;}
   page_list(canvas,&look,ui_tr("Guide"),0,rows,HELP_PAGES,help_page);
  }
  plat_show(canvas);return;
 }
 if(menu){
  static const char *titles[]={"Ambient","Presets","Advanced","Sound Design","Performance","Settings","Personal","Nature Sounds"};
  char slot[24];snprintf(slot,sizeof slot,"Personal %d",preset_slot+1);
  int count;const int *entries=menu_entries(&count);page_row_t rows[sizeof menu_root/sizeof *menu_root];
  for(int i=0;i<count;i++)rows[i]=menu_line(entries[i],ms);
  page_list(canvas,&look,menu_level==MENU_PERSONAL?slot:ui_tr(titles[menu_level]),0,rows,count,menu_row);
  if(ask){const char *items[]={ui_tr("Cancel"),ui_tr("Replace")};char title[32];snprintf(title,sizeof title,"Replace Personal %d?",preset_slot+1);page_popup(canvas,&look,title,items,2,ask_row);}
  toast(ms);plat_show(canvas);return;
 }
 if(hidden){landscape(ms,0,H);draw_visualizer(ms,c);if(ms<wall_title_until&&WALL_COUNT)page_message(canvas,&look,24,wall_names[wallpaper]);if(ms<volume_until)page_volume(canvas,&look,values[VOLUME]);plat_show(canvas);return;}
 if(animation_page&&!live_mode&&!tape_view){
  landscape(ms,0,H);tint(0,48,0xff101622,115);tint(203,H,0xff101622,180);outlined(48,18,"ANIMATION",c);outlined(48,30,dj_mood_name(),white);wall_title_overlay(ms,white);menu_button(c);
  outlined_center(W/2,211,wave_available()&&selected==0&&!editing?"HOLD CENTRE / TAP HERE: WAVE AREA":editing?"TURN WHEEL - CENTRE TO FINISH":"ANIMATION & WALLPAPER",c);
  int v[]={environment*100/(ENV_COUNT-1),env_density,env_speed,wall_interval*100/11};const char *labels[]={"TYPE","DENSITY","SPEED","INTERVAL"};char d[16],sp[16];snprintf(d,sizeof d,"%d%%",env_density);snprintf(sp,sizeof sp,"%d%%",env_speed);const char *vals[]={env_names[environment],d,sp,wall_intervals[wall_interval]};
  for(int i=0;i<4;i++){int x=69+i*79;dial(x,247,v[i],selected==i,c);if(editing&&selected==i)edit_marker(x,247,c);outlined_center(x,268,vals[i],white);outlined_center(x,280,labels[i],selected==i?c:muted);}
  animation_switch(38,wall_mode!=0,selected==4,"AUTO WALL",c);animation_switch(193,wall_random,selected==5,"RANDOM",c);
  plat_show(canvas);return;
 }
 if(tape_view){
  rect(0,0,W,H,0xff111824);int group=group_of(page);static const char *group_names[]={"SOUND","EFFECTS","PERFORMANCE"};
  outlined(48,18,group_names[group],c);menu_button(c);
  for(int row=0;row<3;row++)for(int i=0;i<4;i++){int p=groups[group][row],x=69+i*79,y=65+row*76;int v=values[banks[p][i]];dial(x,y,v,p==page&&i==selected,c);if(editing&&p==page&&i==selected)edit_marker(x,y,c);outlined_center(x,y+26,names[p][i],p==page&&i==selected?c:white);char label[24];value_label(label,sizeof label,banks[p][i],v);outlined_center(x,y+36,label,white);if(is_locked(banks[p][i]))outlined_center(x,y-22,"L",c);}
  char diag[80];snprintf(diag,sizeof diag,"DSP %d%% PEAK %d%% LATE %d XRUN %d",plat_audio_load(),plat_audio_peak(),plat_audio_late(),plat_underruns());outlined_center(W/2,294,diag,muted);
  plat_show(canvas);return;
 }
 landscape(ms,0,H);
 wall_arrows(c);
 /* Keep the artwork visible through the instrument panel. */
 tint(0,48,0xff101622,115);
 tint(203,H,0xff101622,155);
 rect(30,203,W-60,1,blend(c,0xff101622,100));
 static const char *pages[]={"GRANULAR","CATHEDRAL","GENERATIVE","ANALOG TAPE","MIXER","MUSIC","GRAIN LAB","REVERB LAB","PERFORMANCE"};
 outlined(48,18,pages[page],c);
 outlined(48,30,dj_mood_name(),white);wall_title_overlay(ms,white);
 static const char *category[]={"SOUND","EFFECTS","PLAY"};outlined_center(W/2,7,category[group_of(page)],c);
 outlined(202,30,!audio_ok?"NO AUDIO":!playing?"PAUSED":frozen?"HOLD":auto_mode?"AUTO":"PLAY",white);
 menu_button(c);
 if(live_mode){
  outlined_center(W/2,211,(values[TIMBRE]*13/101||sample_on)?note_modes[instrument_mode]:styles[values[STYLE]*6/101],c);
  static const char *pads[]={"ROOT","THIRD","FIFTH","SEVENTH"};
  for(int i=0;i<4;i++){int x=34+i*79;rect(x,226,68,54,i==selected?0xff65536c:0xff222b40);rect(x,226,68,2,i==selected?c:0xff566078);outlined_center(x+34,242,pads[i],i==selected?c:white);char n[8];snprintf(n,sizeof n,"PAD %d",i+1);outlined_center(x+34,260,n,white);}
 }else{
  outlined_center(W/2,211,editing?"EDITING - CENTRE TO FINISH":page==8&&selected==0?ambient_timbre_name(values[TIMBRE]):page==8&&selected==2?styles[values[STYLE]*6/101]:hint[page][selected],c);
  for(int i=0;i<4;i++){
   int x=69+i*79;
   int v=values[banks[page][i]];dial(x,249,v,i==selected,c);if(editing&&i==selected)edit_marker(x,249,c);
   char num[24];value_label(num,sizeof num,banks[page][i],v);
   if(page==8&&i==2){outlined_center(x,270,styles[v*6/101],white);}
   else if(page==5){
    static const char *keys[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    static const char *scales[]={"MAJ","MIN","M-PEN","m-PEN","DOR","MIX","LYD"};
    static const char *waves[]={"SIN","TRI","SAW","PUL"};
    const char *label=num;
    if(i==0)label=keys[v*12/101];
    else if(i==1)label=scales[v*7/101];
    else if(i==2)label=waves[v*4/101];
    outlined_center(x,270,label,white);
   }else outlined_center(x,270,num,white);
   outlined_center(x,282,names[page][i],i==selected?c:muted);if(is_locked(banks[page][i]))outlined_center(x,230,"L",c);
  }
 }
 /* Footer actions centered away from the rounded glass. */
 outlined_center(112,300,frozen?"HOLD ON":"FREEZE",frozen?c:muted);
 outlined_center(W/2,300,auto_mode?"AUTO ON":"AUTO OFF",c);
 outlined_center(263,300,playing?"PAUSE":"PLAY",c);
 plat_show(canvas);
}
static int write_extra(FILE *fp){
 if(fprintf(fp,"V9 %d %d %d %llu",page,auto_dj,dj_recycle,(unsigned long long)locked)<0)return 0;
 for(int i=4;i<PARAMS;i++)if(fprintf(fp," %d",values[i])<0)return 0;
 return fprintf(fp," %d\n",quality)>0;
}
static void read_extra(FILE *fp){
 int p,v[PARAMS-4],dj=1,recycle=0;unsigned long long locks=0;char mark[8];
 if(fscanf(fp,"%7s%d",mark,&p)!=2||(strcmp(mark,"V2")&&strcmp(mark,"V3")&&strcmp(mark,"V4")&&strcmp(mark,"V5")&&strcmp(mark,"V6")&&strcmp(mark,"V7")&&strcmp(mark,"V8")&&strcmp(mark,"V9"))||p<0||p>=BANKS)return;
 int count=PARAMS-4-(strcmp(mark,"V9")!=0);
 if(!strcmp(mark,"V2"))count=17;
 else {if(fscanf(fp,"%d",&dj)!=1)return;if(!strcmp(mark,"V3"))count=21;else if(!strcmp(mark,"V4"))count=29;else if(!strcmp(mark,"V6")||!strcmp(mark,"V7")||!strcmp(mark,"V8")||!strcmp(mark,"V9")){if(fscanf(fp,"%d",&recycle)!=1)return;if((!strcmp(mark,"V7")||!strcmp(mark,"V8")||!strcmp(mark,"V9"))&&fscanf(fp,"%llu",&locks)!=1)return;}}
 for(int i=0;i<count;i++)if(fscanf(fp,"%d",&v[i])!=1||v[i]<0||v[i]>100)return;
 int q=2;if((!strcmp(mark,"V8")||!strcmp(mark,"V9"))&&(fscanf(fp,"%d",&q)!=1||q<0||q>2))return;quality=q;
 values[COMPOSITION]=0;memcpy(values+4,v,(size_t)count*sizeof v[0]);page=p;auto_dj=!!dj;dj_recycle=!!recycle;locked=(uint64_t)locks;
}
static int preset_io(int write){
 char path[512],tmp[512];snprintf(path,sizeof path,"%s/preset%d.txt",plat_dir(),preset_slot+1);
 snprintf(tmp,sizeof tmp,"%s/preset%d.tmp",plat_dir(),preset_slot+1);
 if(write){
 FILE *fp=fopen(tmp,"w");if(!fp)return 0;
 int ok=fprintf(fp,"%d %d %d %d %d %d\n",scene,values[0],values[1],values[2],values[3],sample_on)>0;
 if(ok)ok=write_extra(fp);
 ok=save_file_close(fp,ok);
 if(ok&&rename(tmp,path)==0)return 1;
 unlink(tmp);return 0;
 }
 FILE *fp=fopen(path,"r");if(!fp)return 0;
 int sc,v[4],src;int ok=fscanf(fp,"%d%d%d%d%d%d",&sc,&v[0],&v[1],&v[2],&v[3],&src)==6;
 if(!ok||sc<0||sc>2||src<0||src>1){fclose(fp);return 0;}
 for(int i=0;i<4;i++)if(v[i]<0||v[i]>100){fclose(fp);return 0;}
 scene=sc;memcpy(values,v,sizeof v);read_extra(fp);fclose(fp);sample_on=src&&sample_available;ambient_source(sample_on);apply();return 1;
}
/* Portable sound recipe: deliberately excludes local WAV paths, master volume and locks.
 * Import is transactional and never writes a personal preset slot. */
static int share_io(int write){
 char dir[512],path[512];int n=snprintf(dir,sizeof dir,"%s/shared",plat_dir());
 if(n<0||(size_t)n>=sizeof dir)return 0;
 if(mkdir(dir,0755)!=0&&access(dir,F_OK)!=0)return 0;
 if(write){
  for(int i=1;i<=999;i++){
   n=snprintf(path,sizeof path,"%s/SOUND%03d.txt",dir,i);
   if(n<0||(size_t)n>=sizeof path)return 0;
   if(access(path,F_OK)==0)continue;
   FILE *fp=fopen(path,"wx");if(!fp)return 0;
   int ok=fprintf(fp,"Q2AMBIENT2 %d",scene)>0;
   for(int p=0;p<PARAMS&&ok;p++)ok=fprintf(fp," %d",p==VOLUME?0:values[p])>0;
   if(ok)ok=fputc('\n',fp)!=EOF;
   if(fclose(fp)!=0)ok=0;
   if(!ok)unlink(path);
   return ok;
  }
  return 0;
 }
 n=snprintf(path,sizeof path,"%s/import.txt",dir);
 if(n<0||(size_t)n>=sizeof path)return 0;
 FILE *fp=fopen(path,"r");if(!fp)return 0;
 char buf[1024];size_t len=fread(buf,1,sizeof buf-1,fp);
 int ok=!ferror(fp)&&fgetc(fp)==EOF&&!ferror(fp);fclose(fp);
 if(!ok||memchr(buf,0,len))return 0;
 buf[len]=0;
 const char *cur=buf;
 int legacy=!strncmp(cur,"Q2AMBIENT1 ",11);
 if(!legacy&&strncmp(cur,"Q2AMBIENT2 ",11)!=0)return 0;
 cur+=11;
 int v[PARAMS]={0},sc=0;
 for(int p=-1;p<PARAMS-legacy;p++){
  while(*cur==' '||*cur=='\t'||*cur=='\r'||*cur=='\n')cur++;
  if(*cur<'0'||*cur>'9')return 0;
  int x=0;while(*cur>='0'&&*cur<='9'){x=x*10+*cur++-'0';if(x>100)return 0;}
  if(*cur&&*cur!=' '&&*cur!='\t'&&*cur!='\r'&&*cur!='\n')return 0;
  if(p<0){if(x>2)return 0;sc=x;}else v[p]=x;
 }
 while(*cur==' '||*cur=='\t'||*cur=='\r'||*cur=='\n')cur++;
 if(*cur)return 0;
 for(int p=0;p<PARAMS;p++)if(p!=VOLUME&&!is_locked(p))values[p]=v[p];
 scene=sc;sample_on=0;ambient_source(0);auto_mode=0;auto_dj=0;dj_recycle=0;
 ambient_notes_off();touch_note=key_note=-1;tap_param=-1;apply();
 return 1;
}
static void apply_factory(void){
 const factory_preset *p=&factory_presets[factory_row];factory_apply((unsigned)factory_row,values,locked);scene=p->scene;wall_mode=0;
 int w=factory_wall(factory_row);if(w>=0)choose_wall(w);else save_wall();
 sample_on=0;ambient_source(0);auto_mode=0;auto_dj=0;dj_recycle=0;ambient_notes_off();touch_note=key_note=-1;tap_param=-1;factory_open=0;menu=0;say(p->name);
}
static void save_preset(void){say(preset_io(1)?"Preset saved":"Can't save the preset");}
static void menu_action(int row){
 message="";
 int count;const int *entries=menu_entries(&count);if(row<0||row>=count)return;
 int action=entries[row];
 if(action==SHADER_ACTION){shader_mode=(shader_mode+1)%SHADER_COUNT;wall_cached=-1;wall_fade_start=-1;save_wall();menu=0;hidden=1;return;}
 if(action==OPEN_NATURE){menu_parent_row[MENU_NATURE]=row;menu_level=MENU_NATURE;menu_row=0;quick_edit=0;return;}
 if(action>=NATURE_FIRST&&action<NATURE_FIRST+NATURE_COUNT){quick_edit=!quick_edit;return;}
 if(action==NOTE_MODE_ACTION){instrument_mode=(instrument_mode+1)%NOTE_MODE_COUNT;ambient_notes_off();return;}
 if(action==NOTE_FADE_ACTION){instrument_fade=instrument_fade>=200?20:instrument_fade+20;return;}
 if(action==SCREEN_OFF_ACTION){screen_pending=1;return;}
 if(action==EXIT_APP){exit_pending=1;return;}
 if(action==DOWNLOAD_WALLPAPERS){if(wallpapers_installed()||wallpaper_jump_supported()){wallpaper_jump_pending=1;say("Opening Wallpapers");}else say("Find it in the App Store");return;}
 if(action>=PERSONAL_1&&action<=PERSONAL_4){preset_slot=action-PERSONAL_1;menu_parent_row[MENU_PERSONAL]=row;menu_level=MENU_PERSONAL;menu_row=0;quick_edit=0;return;}
 if(action>=OPEN_PRESETS){int next=action-OPEN_PRESETS+MENU_PRESETS;menu_parent_row[next]=row;menu_level=next;menu_row=0;quick_edit=0;return;}
 row=action;
 if(row==1){visualizer=(visualizer+1)%4;save_wall();return;}
 if(row==0){if(row==0&&brightness<0){say("Brightness unavailable");return;}quick_edit=!quick_edit;return;}
 switch(row-2){
 case 0:wall_fade_start=-1;scan_wallpapers();wall_picker=1;wall_previous=wallpaper;wall_previous_mode=wall_mode;wall_previous_random=wall_random;strcpy(wall_previous_filter,wall_filter);if(!wall_matches(wallpaper)&&filtered_count()){wallpaper=filter_next(wallpaper,1,1);wall_cached=-1;}break;
 case 1:wall_mode=(wall_mode+1)%4;if(wall_mode==3)choose_wall_id(scene*2);if(wall_mode==1||wall_mode==2)wall_random=wall_mode==2;wall_changed=plat_ms();save_wall();break;
 case 2:preset_slot=(preset_slot+1)%4;break;
 case 3:if(personal_exists(preset_slot)){ask=1;ask_row=0;}else save_preset();break;
 case 4:if(preset_io(0)){say("Preset loaded");menu=0;}else say("No preset to load");break;
 case 5:if(values[TIMBRE]*13/101){values[TIMBRE]=0;sample_on=sample_available;}else if(sample_available)sample_on=!sample_on;else say("Add a WAV to samples");ambient_source(sample_on);break;
 case 6:values[TIMBRE]=0;next_sample();break;
 case 7:if(!playing||!audio_ok)say("Start playback first");else say(ambient_record_start()?"Saving the recording":"Still saving");break;
 case 8:cycle_sleep(plat_ms());break;
 case 9:auto_dj=!auto_dj;break;
 case 10:live_mode=!live_mode;if(live_mode){tape_view=0;animation_page=0;hidden=0;if(selected>3)selected=0;}ambient_notes_off();touch_note=key_note=-1;break;
 case 11:tape_view=!tape_view;if(tape_view){live_mode=0;animation_page=0;hidden=0;if(selected>3)selected=0;}ambient_notes_off();touch_note=key_note=-1;break;
 case 12:dj_recycle=!dj_recycle;break;
 case 13:if(!animation_page&&selected<4)locked^=UINT64_C(1)<<banks[page][selected];menu=0;break;
 case 14:randomize_sound();menu=0;break;
 case 15:randomize_sound();if(!is_locked(KEY))values[KEY]=rand()%101;if(!is_locked(SCALE))values[SCALE]=rand()%101;scene=(scene+1+rand()%2)%3;menu=0;break;
 case 16:quality=(quality+1)%3;say(quality==active_quality?"Quality in use":"Reopen Ambient to apply");break;
 case 18:factory_row=0;factory_prepare_thumbs();factory_open=1;break;
 case 19:environment=(environment+1)%ENV_COUNT;save_wall();break;
 case 20:help_page=0;help_open=1;break;
 case 21:say(share_io(1)?"Sound exported":"Can't export");break;
 case 22:say(share_io(0)?"Sound imported":"Check shared/import.txt");break;
 case 23:pack_row=values[TIMBRE]*13/101; if(!pack_row&&sample_on&&pack_index>=0)pack_row=BUILTIN_ROWS+pack_index;pack_open=1;break;
 }
}
static void export_record(void){
 if(dj_capture_pending){dj_capture_pending=0;say(ambient_recycle_recording()?"DJ captured a texture":"DJ skipped the capture");ambient_record_done();return;}
 const short *pcm=ambient_record_data();if(!pcm)return;
 char path[512],tmp[512],dir[512];snprintf(dir,sizeof dir,"%s/recordings",plat_dir());mkdir(dir,0755);
 int ok=0;for(int i=1;i<=999;i++){
 int n=snprintf(path,sizeof path,"%s/recordings/REC%03d.wav",plat_dir(),i);
 if(n<0||(size_t)n>=sizeof path)break;
 if(access(path,F_OK)==0)continue;
 snprintf(tmp,sizeof tmp,"%s/recordings/record.tmp",plat_dir());
 ok=wav_save_stereo(tmp,pcm,ambient_record_frames())&&rename(tmp,path)==0;
 if(!ok)unlink(tmp);
 break;
 }
 say(ok?"Recording saved":"Can't export");ambient_record_done();
}
/* Session-only extension. Keep the V8 sound recipe format compatible with
 * personal presets and earlier releases. Never persist active timers/notes. */
static int restored_source=-1;
static char restored_sample[512],restored_pack[32];
static const char *sample_key(int i){
 if(i<0||i>=sample_count)return "";
 const char *p=strrchr(sample_paths[i],'/');return p?p+1:sample_paths[i];
}
static int write_session(FILE *f){
 const char *sample=sample_key(sample_index);
 const char *pack=pack_index>=0&&pack_index<pack_count?pack_names[pack_index]:"";
 if(strpbrk(sample,"\r\n"))sample="";
 return fprintf(f,"SESSION1 %d %d %d %d %d %d %d %d %d\n%s\n%s\n",
  selected<4?selected:0,auto_mode,live_mode,tape_view,preset_slot,playing,frozen,sample_on,dj_chapter,sample,pack)>0;
}
static void read_session(FILE *f){
 char line[1024],sample[512],pack[32];int sel,aut,live,tape,slot,play,freeze,source,chapter;
 if(!fgets(line,sizeof line,f))return;
 if(!fgets(line,sizeof line,f))return;
 if(sscanf(line,"SESSION1 %d%d%d%d%d%d%d%d%d",&sel,&aut,&live,&tape,&slot,&play,&freeze,&source,&chapter)!=9)return;
 if(sel<0||sel>4||aut<0||aut>1||live<0||live>1||tape<0||tape>1||slot<0||slot>3||
    play<0||play>1||freeze<0||freeze>1||source<0||source>1||chapter<0||chapter>5)return;
 if(!fgets(sample,sizeof sample,f)||!strchr(sample,'\n')||!fgets(line,sizeof line,f)||!strchr(line,'\n'))return;
 sample[strcspn(sample,"\r\n")]=0;line[strcspn(line,"\r\n")]=0;
 if(strlen(line)>=sizeof pack)return;
 strcpy(pack,line);
 selected=sel>3?0:sel;auto_mode=aut;live_mode=live;tape_view=tape&&!live;preset_slot=slot;
 if((live_mode||tape_view)&&selected>3)selected=0;
 playing=play;frozen=freeze;dj_chapter=chapter;restored_source=source;
 strcpy(restored_sample,sample);strcpy(restored_pack,pack);
}
static void restore_source(void){
 if(restored_sample[0])for(int i=0;i<sample_count;i++)if(!strcmp(sample_key(i),restored_sample)){sample_index=i;break;}
 int loaded=0;
 if(restored_pack[0])for(int i=0;i<pack_count;i++)if(!strcmp(pack_names[i],restored_pack)){
  int timbre=values[TIMBRE];loaded=load_pack(i,0);values[TIMBRE]=timbre;break;
 }
 if(!loaded)load_sample(0);
 if(restored_source>=0){
  /* A removed file must not silently enable a different instrument. */
  int matched=restored_pack[0]?loaded:!restored_sample[0]||!strcmp(sample_key(sample_index),restored_sample);
  sample_on=restored_source&&sample_available&&matched;ambient_source(sample_on);
 }
}
static void save(void){
 char p[512],tmp[512];
 if(!wall_full_path(p,sizeof p,"state.txt")||!wall_full_path(tmp,sizeof tmp,"state.tmp"))return;
 /* Runs every 15 seconds: only a change is written, as each write waits for the card. */
 static char *saved;static size_t saved_size;
 char *text=NULL;size_t size=0;
 FILE *f=open_memstream(&text,&size);if(!f)return;
 int ok=fprintf(f,"%d %d %d %d %d\n",scene,values[0],values[1],values[2],values[3])>0;
 if(ok)ok=write_extra(f);
 if(ok)ok=write_session(f);
 if(ok){ok=fprintf(f,"NATURE1")>0;for(int i=0;i<NATURE_COUNT&&ok;i++)ok=fprintf(f," %d",nature_values[i])>0;if(ok)ok=fputc('\n',f)!=EOF;}
 if(ok)ok=fprintf(f,"NOTEMODE1 %d %d\n",instrument_mode,instrument_fade)>0;
 if(fclose(f))ok=0;
 if(!ok||(saved&&size==saved_size&&!memcmp(text,saved,size))){free(text);return;}
 f=fopen(tmp,"w");if(!f){free(text);return;}
 ok=save_file_close(f,fwrite(text,1,size,f)==size);
 if(ok&&rename(tmp,p)==0){free(saved);saved=text;saved_size=size;return;}
 unlink(tmp);free(text);
}
static void load(void){
 char p[512];if(!wall_full_path(p,sizeof p,"state.txt"))return;
 FILE *f=fopen(p,"r");if(!f)return;int s,v[4];
 if(fscanf(f,"%d%d%d%d%d",&s,&v[0],&v[1],&v[2],&v[3])==5&&s>=0&&s<3){
  int ok=1;for(int i=0;i<4;i++)if(v[i]<0||v[i]>100)ok=0;
  if(ok){scene=s;memcpy(values,v,sizeof v);read_extra(f);read_session(f);char tag[16];int vfx[NATURE_COUNT];if(fscanf(f," %15s",tag)==1&&!strcmp(tag,"NATURE1")){int valid=1;for(int i=0;i<NATURE_COUNT;i++){if(fscanf(f,"%d",&vfx[i])!=1||vfx[i]<0||vfx[i]>100){valid=0;break;}}if(valid)memcpy(nature_values,vfx,sizeof vfx);int mode,fade;if(fscanf(f," %15s%d%d",tag,&mode,&fade)==3&&!strcmp(tag,"NOTEMODE1")&&mode>=0&&mode<NOTE_MODE_COUNT&&fade>=20&&fade<=200){instrument_mode=mode;instrument_fade=fade;}}}
 }
 fclose(f);
}
int main(int argc,char **argv){
 if(!plat_open(argc,argv)){plat_close();return 1;}
 srand((unsigned)time(NULL));ui_init();page_fonts();read_look();
 gain=plat_start_gain();probe_brightness();load();scan_wallpapers();load_wall();active_quality=quality;ambient_init_quality((unsigned)time(NULL),active_quality);
 static const char *const nature_files[NATURE_COUNT]={"nature/thunder.wav","nature/rain.wav","nature/creek.wav","nature/waterfall.wav","nature/birds.wav","nature/wind.wav","nature/chimes.wav","nature/bells.wav"};
 char nature_path[512];for(int i=0;i<NATURE_COUNT;i++)if(wall_full_path(nature_path,sizeof nature_path,nature_files[i]))ambient_nature_load(i,nature_path);
 static const char *const instrument_files[]={"felt-piano","singing-bowl","glass-bell","choir","strings","soft-organ","mallet","harp","warm-drone","wind-chime","rain","ocean"};
 for(unsigned i=0;i<sizeof instrument_files/sizeof *instrument_files;i++){char path[512];int n=snprintf(path,sizeof path,"%s/instruments/builtin/%s.wav",plat_dir(),instrument_files[i]);if(n>0&&(size_t)n<sizeof path)ambient_instrument_load((int)i,path);}
 scan_samples();scan_packs();restore_source();apply();audio_ok=plat_audio_start(ambient_render);hidden=!live_mode&&!tape_view;wall_changed=env_clock_at=plat_ms();
 int home_presented=0,home_wall=-1;long long next=0,back=-1,last_input=plat_ms(),next_scene=last_input+180000,next_evolve=last_input+30000,next_chapter=last_input+180000,next_save=last_input+15000;
 wheel_t wheel;wheel_init(&wheel,plat_wheel_pct());int done=0,swipe_x=-1,swipe_y=0,swipe_from_hidden=0,swipe_moved=0;long long settings_save=0,centre_pending=-1;int centre_released=0,centre_applied=0;
 while(!done){
 event_t e;long long now=plat_ms();
 if(plat_wait(next>now?(int)(next-now):0,&e)){
 now=plat_ms();
 if(e.kind=='t'&&e.what=='u'&&touch_note>=0){ambient_note_off(touch_note);touch_note=-1;}
 if(e.kind=='k'&&e.what=='u'&&e.a==218&&key_note>=0){ambient_note_off(key_note);key_note=-1;}
 if(e.kind=='t'&&e.what=='d'){swipe_x=-1;swipe_moved=0;swipe_from_hidden=0;}
 if(e.kind=='q')done=1;
 else if(screen_pending){
  if((e.kind=='k'&&e.a==218&&e.what=='u')||(e.kind=='t'&&e.what=='u')){
   screen_pending=0;menu=0;editing=0;hidden=1;centre_pending=-1;centre_released=0;swipe_x=-1;wall_fade_start=-1;
   screen_blank();next=now+250;
  }else if(e.kind=='k'&&e.a==170&&e.what=='d')screen_pending=0;
 }
 else if(exit_pending){
  /* Exit on release so the firmware does not receive the remaining key or touch. */
  if((e.kind=='k'&&e.a==218&&e.what=='u')||(e.kind=='t'&&e.what=='u'))done=1;
  else if(e.kind=='k'&&e.a==170&&e.what=='d')exit_pending=0;
 }
 else if(wallpaper_jump_pending){
  if((e.kind=='k'&&e.a==218&&e.what=='u')||(e.kind=='t'&&e.what=='u')){
   wallpaper_jump_pending=0;
   if(wallpapers_installed()){
    save();save_wall();ambient_play(0);plat_audio_stop();audio_ok=0;
    int ok=plat_wallpapers();
    scan_wallpapers();wall_fade_start=-1;wall_cached=-1;
    apply();audio_ok=plat_audio_start(ambient_render);
    now=plat_ms();wall_changed=env_clock_at=last_input=now;home_presented=0;next=0;
    wheel_reset(&wheel);centre_pending=-1;centre_released=0;back=-1;
    say(ok?"Wallpapers refreshed":"Wallpapers closed or failed");
   }else if(wallpaper_jump_supported()){wallpaper_jump_exit=1;done=1;}
   else say("Find it in the App Store");
  }
  else if(e.kind=='k'&&e.a==170&&e.what=='d'){wallpaper_jump_pending=0;message="";}
 }
 else if(screen_off){
  if(e.kind=='s'){
#ifdef HOST
   memset(canvas,0,sizeof canvas);plat_show(canvas);
#endif
  }
  else if(e.kind=='w'||(e.kind=='k'&&e.what=='d')||(e.kind=='t'&&e.what=='d')){if(screen_wake()){home_presented=0;hidden=1;last_input=now;next=0;wheel_reset(&wheel);centre_pending=-1;centre_released=0;}}
 }
 else if(e.kind=='s'){if(centre_pending>=0&&centre_released&&now-centre_pending>=500){if(!centre_applied)centre_action();centre_pending=-1;centre_released=0;last_input=now;}draw(now);home_presented=0;}
 else if(wave_editor){
  home_presented=0;next=0;last_input=now;
  if(e.kind=='w'){int n=wheel_steps(&wheel,e.a,now);wave_set(wave_draft[2*wave_selected]+(wave_axis?0:n),wave_draft[2*wave_selected+1]+(wave_axis?n:0));}
  else if(e.kind=='k'){
   if(e.a==218&&e.what=='u'&&wave_ignore_release)wave_ignore_release=0;
   else if(e.what=='d'&&e.a==222){wave_selected=(wave_selected+3)%4;wheel_reset(&wheel);}
   else if(e.what=='d'&&e.a==223){wave_selected=(wave_selected+1)%4;wheel_reset(&wheel);}
   else if(e.what=='d'&&e.a==171){wave_axis=!wave_axis;wheel_reset(&wheel);}
   else if(e.what=='u'&&e.a==170){wave_close(0);}
   else if(e.what=='u'&&e.a==218){wave_close(1);}
  }else if(e.kind=='t'){
   if(e.what=='d'){
    if(e.b<30){wave_drag=e.a<85?2:e.a>W-85?3:0;}
    else{
     int best=22*22,nearest=-1;
     for(int i=0;i<4;i++){int dx=e.a-wave_handle_x(i),dy=e.b-wave_handle_y(i),dist=dx*dx+dy*dy;if(dist<=best){best=dist;nearest=i;}}
     if(nearest>=0){wave_selected=nearest;wave_drag=1;}
    }
   }else if(e.what=='m'&&wave_drag==1){wave_set(wave_touch_percent(e.a,W),wave_touch_percent(e.b,H));wave_drag=4;}
   else if(e.what=='m'&&wave_drag==4)wave_set(wave_touch_percent(e.a,W),wave_touch_percent(e.b,H));
   else if(e.what=='u'){int drag=wave_drag;wave_drag=0;if(drag==2&&e.b<30&&e.a<85)wave_close(0);else if(drag==3&&e.b<30&&e.a>W-85)wave_close(1);else if(drag==4)wave_set(wave_touch_percent(e.a,W),wave_touch_percent(e.b,H));}
  }
 }
 else {
 home_presented=0;next=0;
 /* Reveal controls or toggle knob editing on the first press. Keep the
  * double-press window without postponing ordinary Centre feedback.
  * Defer animation switches (a double press must not change a setting)
  * and distinguish a short Wave Area Type press from its long hold. */
 if(!menu&&!wall_picker&&!pack_open&&!factory_open&&!help_open&&!live_mode&&e.kind=='k'&&e.a==218){
  if(e.what=='u'&&centre_pending>=0){
   centre_released=1;
   if(!centre_applied&&!(animation_page&&selected>=4&&!hidden)){
    centre_action();centre_applied=1;
   }
  }
  if(e.what=='d'){
   if(centre_pending>=0&&centre_released&&now-centre_pending<=500){
    centre_pending=-1;centre_released=0;editing=0;swipe_x=-1;
    wall_fade_start=-1;screen_blank();next=now+250;
   }else{
    if(centre_pending>=0&&now-centre_pending>500&&centre_released){
     if(!centre_applied)centre_action();
     centre_pending=-1;
    }
    if(centre_pending<0){
     centre_pending=now;centre_released=0;centre_applied=0;
     if(hidden||(!(animation_page&&selected>=4)&&!(wave_available()&&selected==0))){
      centre_action();centre_applied=1;
     }
    }
   }
  }
  if(e.what=='d'||e.what=='u'){last_input=now;settings_save=now+1500;wheel_reset(&wheel);e.kind=0;}
 }else if(centre_pending>=0&&(e.kind=='w'||(e.kind=='k'&&e.what=='d')||(e.kind=='t'&&e.what=='d'))){
  if(!centre_applied)centre_action();
  centre_pending=-1;centre_released=0;
 }
 if(e.kind=='w'||(e.kind=='t'&&e.what=='d')||(e.kind=='k'&&e.what=='d')){last_input=now;settings_save=now+1500;}
 if(e.kind!='w'&&((e.kind=='t'&&e.what=='d')||(e.kind=='k'&&e.what=='d')))wheel_reset(&wheel);
 if(e.kind=='k'&&e.a==170){
   if(e.what=='d'){if(back<0)back=now;}
   else if(e.what=='u'&&back>=0){if(now-back>=600)done=1;else if(wall_picker){wallpaper=wall_previous;wall_mode=wall_previous_mode;wall_random=wall_previous_random;strcpy(wall_filter,wall_previous_filter);wall_cached=-1;wall_picker=0;}else if(pack_open)pack_open=0;else if(factory_open)factory_open=0;else if(help_open)help_open--;else if(ask)ask=0;else if(menu)menu_close_or_back();else if(hidden){menu_reset();message="";}else if(editing)editing=0;else{hidden=1;}back=-1;wheel_reset(&wheel);}
  }
  else if(e.kind=='t'&&(e.what=='m'||e.what=='u')&&swipe_x>=0){
  int dx=e.a-swipe_x,dy=e.b-swipe_y;
  if(abs(dx)>=42&&abs(dx)>2*abs(dy)){browse_wall(dx<0?1:-1);last_input=now;swipe_x=-1;}
  else{
   if(abs(dx)>12||abs(dy)>12)swipe_moved=1;
   if(e.what=='u'){
    if(swipe_from_hidden&&!swipe_moved&&hidden&&!menu&&!wall_picker&&!pack_open&&!factory_open&&!help_open&&!live_mode&&!tape_view){centre_action();last_input=now;settings_save=now+1500;}
    swipe_x=-1;
   }
  }
 }
 else if(hidden&&!menu&&!wall_picker&&!pack_open&&!factory_open&&!help_open&&!live_mode&&!tape_view){if(e.kind=='w'){int n=wheel_steps(&wheel,e.a,now);if(n){values[VOLUME]=wheel_clamp(values[VOLUME],n,100);volume_until=now+2000;}}else if(e.kind=='t'&&e.what=='d'){swipe_x=e.a;swipe_y=e.b;swipe_from_hidden=1;}else if(e.kind=='k'&&e.what=='d'&&e.a==171)playing=!playing;}
 else if(wall_picker){
  int step=0,accept=0,cancel=0;
  if(e.kind=='w')step=wheel_steps(&wheel,e.a,now);
  else if(e.kind=='k'&&e.what=='d'){if(e.a==222)step=-1;else if(e.a==223)step=1;else if(e.a==218)accept=1;else if(e.a==170)cancel=1;else if(e.a==171)cycle_filter();}
  else if(e.kind=='t'&&e.what=='d'&&e.b>=293&&e.a>=125&&e.a<=250){cycle_filter();}
  else if(e.kind=='t'&&e.what=='d'&&e.b>=266){if(e.a<125)step=-1;else if(e.a>250)step=1;else accept=1;}
  if(step){int previous=wallpaper;wallpaper=wall_step(wallpaper,step);wall_cached=-1;if(e.kind=='w'&&previous!=wallpaper)plat_wheel_click();}
  if(accept&&(!filtered_count()||!wall_matches(wallpaper)||!read_wall())){say("Can't open this wallpaper");accept=0;}
  if(accept||cancel){if(cancel){wallpaper=wall_previous;wall_mode=wall_previous_mode;wall_random=wall_previous_random;strcpy(wall_filter,wall_previous_filter);wall_cached=-1;}else save_wall();wall_picker=0;wheel_reset(&wheel);}
 }
 else if(pack_open){
  int accept=0,count=BUILTIN_ROWS+pack_count;
  if(e.kind=='w'&&count){int prev=pack_row;pack_row=wheel_clamp(pack_row,wheel_steps(&wheel,e.a,now),count-1);if(prev!=pack_row)plat_wheel_click();}
  else if(e.kind=='k'&&e.what=='d'){if(e.a==170)pack_open=0;else if(e.a==218)accept=1;else if(count&&e.a==222)pack_row=wheel_clamp(pack_row,-1,count-1);else if(count&&e.a==223)pack_row=wheel_clamp(pack_row,1,count-1);}
  else if(e.kind=='t'&&e.what=='d'){int row=page_hit(&look,0,pack_row,count,e.b);if(row>=0){pack_row=row;accept=1;}}
  if(accept){
    int ok=1;
    if(pack_row<BUILTIN_ROWS){values[TIMBRE]=timbre_value(pack_row);sample_on=0;ambient_source(0);}
    else ok=load_pack(pack_row-BUILTIN_ROWS,1);
    if(ok){
     instrument_mode=pack_row>=BUILTIN_ROWS?NOTE_ONE_SHOT:(pack_row==4||pack_row==5||pack_row==6)?NOTE_SUSTAIN:(pack_row==9||pack_row==11||pack_row==12)?NOTE_LOOP:NOTE_ONE_SHOT;
      playing=1;frozen=0;auto_mode=0;auto_dj=0;live_mode=1;tape_view=0;animation_page=0;hidden=0;editing=0;selected=0;
     ambient_notes_off();touch_note=key_note=-1;pack_open=0;menu=0;
     if(!audio_ok)audio_ok=plat_audio_start(ambient_render);
     say(audio_ok?"Instrument loaded":"Can't start audio");
    }else say("Can't load the instrument");
   }
 }
 else if(factory_open){
 if(e.kind=='w'){int n=wheel_steps(&wheel,e.a,now),previous=factory_row;factory_row=wheel_clamp(factory_row,n,FACTORY_COUNT-1);if(previous!=factory_row)plat_wheel_click();}
 else if(e.kind=='k'&&e.what=='d'){if(e.a==218)apply_factory();else if(e.a==170)factory_open=0;else if(e.a==222)factory_row=wheel_clamp(factory_row,-1,FACTORY_COUNT-1);else if(e.a==223)factory_row=wheel_clamp(factory_row,1,FACTORY_COUNT-1);}
 else if(e.kind=='t'&&e.what=='d'){int row=page_hit(&look,1,factory_row,FACTORY_COUNT,e.b);if(row>=0){factory_row=row;apply_factory();}}
 }else if(help_open){
  if(e.kind=='w'){int previous=help_page;help_page=wheel_clamp(help_page,wheel_steps(&wheel,e.a,now),HELP_PAGES-1);if(previous!=help_page)plat_wheel_click();}
  else if(e.kind=='k'&&e.what=='d'){if(e.a==218){if(help_open==1)help_open=2;else if(help_page==HELP_PAGES-1)help_open=1;else help_page++;}else if(e.a==222)help_page=wheel_clamp(help_page,-1,HELP_PAGES-1);else if(e.a==223)help_page=wheel_clamp(help_page,1,HELP_PAGES-1);}
  else if(e.kind=='t'&&e.what=='d'&&help_open==1){int row=page_hit(&look,0,help_page,HELP_PAGES,e.b);if(row>=0){help_page=row;help_open=2;}}
  }else if(ask){
  int accept=0;
  if(e.kind=='w'){int previous=ask_row;ask_row=wheel_clamp(ask_row,wheel_steps(&wheel,e.a,now),1);if(previous!=ask_row)plat_wheel_click();}
  else if(e.kind=='k'&&e.what=='d'){if(e.a==218)accept=1;else if(e.a==222)ask_row=0;else if(e.a==223)ask_row=1;}
  else if(e.kind=='t'&&e.what=='d'){int row=page_popup_hit(&look,2,e.a,e.b);if(row>=0){ask_row=row;accept=1;}}
  if(accept){ask=0;if(ask_row)save_preset();}
  }else if(menu){
 if(e.kind=='w'){int n=wheel_steps(&wheel,e.a,now),previous=menu_row;if(quick_edit){if(n){int action=menu_item(menu_row);quick_adjust((action>=NATURE_FIRST&&action<NATURE_FIRST+NATURE_COUNT?nature_values[action-NATURE_FIRST]:brightness)+n);}}else{menu_row=wheel_clamp(menu_row,n,menu_count()-1);if(previous!=menu_row)plat_wheel_click();}}
 else if(e.kind=='t'&&e.what=='d'){
  int row=page_hit(&look,0,menu_row,menu_count(),e.b);
  if(row>=0){
   if(row!=menu_row)quick_edit=0;
   menu_row=row;int action=menu_item(row);int level=((action==0&&brightness>=0)||(action>=NATURE_FIRST&&action<NATURE_FIRST+NATURE_COUNT))?page_meter_value(e.a):-1;
   if(level>=0){quick_edit=1;quick_adjust(level);}else menu_action(menu_row);
  }
 }
 else if(e.kind=='k'&&e.what=='d'){if(e.a==218)menu_action(menu_row);else if(e.a==171)playing=!playing;}
 }else if(e.kind=='w'){
 int n=wheel_steps(&wheel,e.a,now);
 if(live_mode){int previous=selected;selected=wheel_clamp(selected,n,3);if(previous!=selected)plat_wheel_click();}else if(editing){if(animation_page){animation_adjust(n);if(n)plat_wheel_click();}else{int param=banks[page][selected],previous=values[param];values[param]=wheel_clamp(values[param],n,100);if(previous!=values[param])plat_wheel_click();}}else if(n){navigate_knobs(n);plat_wheel_click();}
 }else if(e.kind=='t'&&e.what=='d'){
 swipe_x=-1;
 if(e.b>=12&&e.b<48&&e.a>=262&&e.a<325){editing=0;menu_reset();message="";}
 else if(tape_view&&e.b>=40&&e.b<268&&e.a>=30&&e.a<346){page=groups[group_of(page)][(e.b-40)/76];selected=(e.a-30)/79;tap_knob(banks[page][selected],now);editing=1;}
 else if(e.b>=12&&e.b<48&&e.a>=45&&e.a<200){change_page(1);}
 else if(wave_available()&&e.b>=203&&e.b<222){wave_open();}
 else if(animation_page&&!live_mode&&!tape_view&&e.b>=222){if(e.b>=290){if(e.a>=38&&e.a<337){selected=e.a<W/2?4:5;centre_action();}}else if(e.a>=30&&e.a<346){selected=(e.a-30)/79;editing=1;}}
 else if(live_mode&&e.b>=222&&e.b<282&&e.a>=34&&e.a<342){selected=(e.a-34)/79;if(touch_note>=0)ambient_note_off(touch_note);touch_note=selected;ambient_note_on(selected);}
 else if(!live_mode&&e.b>=222&&e.b<295&&e.a>=30&&e.a<346){selected=(e.a-30)/79;tap_knob(banks[page][selected],now);editing=1;}
 else if(e.b>=295&&e.b<315&&e.a>=75&&e.a<300){if(e.a<150)frozen=!frozen;else if(e.a<225){auto_mode=!auto_mode;next_scene=now+180000;}else playing=!playing;}
 else if(!tape_view&&e.b>=48&&e.b<203){if(e.a<44){browse_wall(-1);editing=0;}else if(e.a>=W-44){browse_wall(1);editing=0;}else if(!live_mode){swipe_x=e.a;swipe_y=e.b;hidden=1;}}
 }else if(e.kind=='k'){
 if(e.what=='d'){switch(e.a){case 218:if(live_mode){key_note=selected;ambient_note_on(selected);}else editing=!editing;break;case 171:playing=!playing;if(!playing)ambient_notes_off();break;case 222:if(live_mode&&(values[TIMBRE]*13/101||sample_on)){instrument_mode=(instrument_mode+NOTE_MODE_COUNT-1)%NOTE_MODE_COUNT;ambient_notes_off();}else if(live_mode)values[STYLE]=((values[STYLE]*6/101+5)%6)*17;else {change_page(-1);}break;case 223:if(live_mode&&(values[TIMBRE]*13/101||sample_on)){instrument_mode=(instrument_mode+1)%NOTE_MODE_COUNT;ambient_notes_off();}else if(live_mode)values[STYLE]=((values[STYLE]*6/101+1)%6)*17;else {change_page(1);}break;case 170:break;}}
 }
 apply();
 }}
 now=plat_ms();
 if(centre_pending>=0&&now-centre_pending>=500){
  if(!centre_applied&&wave_available()&&selected==0&&!centre_released){if(now-centre_pending>=650){wave_open();wave_ignore_release=1;centre_pending=-1;centre_released=0;last_input=now;next=0;}}
  else{if(!centre_applied){centre_action();last_input=now;next=0;}centre_pending=-1;centre_released=0;}
 }
 if(back>=0&&now-back>=800)done=1;
 if(sleep_end){long long left=sleep_end-now;
  if(left<=0){sleep_end=0;sleep_index=0;playing=0;hidden=0;ambient_sleep_gain(0);apply();}
  else if(left<60000)ambient_sleep_gain((int)(left*1000/60000));
 }else if(playing)ambient_sleep_gain(1000);
 if(!wave_editor&&!editing&&!menu&&!help_open&&!factory_open&&!pack_open&&!wall_picker&&!tape_view&&!live_mode&&audio_ok&&playing&&now-last_input>=20000)hidden=1;
 if(ambient_record_status()==3)export_record();
 if(auto_mode&&playing&&!frozen&&now>=next_scene){scene=(scene+1)%3;next_scene=now+180000;apply();}
 else if(!playing||frozen)next_scene=now+180000;
 if(auto_dj&&playing&&!frozen&&now>=next_evolve){
  static const int evolve[]={DENSITY,DECAY,SHIMMER,RATE,ENSEMBLE,ROAM};
  static const int targets[6][6]={{18,55,10,15,12,10},{38,65,22,42,20,30},{50,95,45,25,35,25},{65,80,60,60,25,55},{22,85,12,12,40,18},{62,70,28,50,45,45}};
  if(now>=next_chapter){dj_chapter=(dj_chapter+1)%6;next_chapter=now+180000;
   if(dj_recycle&&audio_ok&&values[DJ_DEPTH]>0&&ambient_record_start())dj_capture_pending=1;
  }
  int depth=values[DJ_DEPTH];for(int k=0;k<6;k++){int p=evolve[k];if(is_locked(p))continue;int delta=targets[dj_chapter][k]-values[p];int maxstep=(depth+9)/10;if(delta>maxstep)delta=maxstep;if(delta< -maxstep)delta=-maxstep;values[p]+=delta;}

  next_evolve=now+25000+(rand()%20001);apply();
 }
 if(settings_save&&now>=settings_save){settings_save=0;save();next_save=now+15000;}
 else if(now>=next_save){next_save=now+15000;save();}
 if(now>env_clock_at){if(!screen_off)env_clock+=(uint32_t)((now-env_clock_at)*(25+env_speed*3/2)/100);env_clock_at=now;}
 if(!wave_editor&&!wall_picker&&wall_mode&&wall_seconds[wall_interval]&&now-wall_changed>=1000LL*wall_seconds[wall_interval]){wall_changed=now;if(wall_mode==3)choose_wall_id(scene*2);else if(filtered_count()>0){int next=filter_next(wallpaper,1,1);if(wall_random){int choices=filtered_count()-(wall_matches(wallpaper)?1:0);if(choices>0){int skip=rand()%choices;for(int j=0;j<skip;j++)next=filter_next(next,1,1);}}choose_wall(next);}}
 if(screen_off){home_presented=0;next=now+250;}else if(now>=next){
  int still=!wave_editor&&hidden&&!menu&&!wall_picker&&!pack_open&&!factory_open&&!help_open&&environment==ENV_OFF&&wall_fade_start<0&&now>=wall_title_until&&now>=volume_until&&(!visualizer||!playing||!audio_ok)&&read_wall();
  if(!still||!home_presented||home_wall!=wallpaper){draw(now);home_presented=still;home_wall=wallpaper;}
  next=now+(wall_fade_start>=0||now<wall_title_until?80:still?500:hidden?(environment==ENV_OFF?(visualizer&&playing&&audio_ok?100:500):80):(environment==ENV_OFF?100:80));
   if(hidden&&volume_until>now&&volume_until<next)next=volume_until;
 }
 if(centre_pending>=0){long long deadline=centre_pending+((!centre_applied&&wave_available()&&selected==0&&!centre_released)?650:500);if(deadline<next)next=deadline;}
 if(back>=0&&back+800<next)next=back+800;
 }
 (void)screen_wake();ambient_play(0);plat_audio_stop();if(ambient_record_status()==3)export_record();save();if(wall_picker){wallpaper=wall_previous;wall_mode=wall_previous_mode;wall_random=wall_previous_random;strcpy(wall_filter,wall_previous_filter);}save_wall();plat_close();return wallpaper_jump_exit?42:0;
}
