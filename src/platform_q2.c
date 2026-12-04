/* Adapted for Q2 Ambient, 2026-11-30. */
/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Diamond Bond
 * The device: the framebuffer and the firmware's input socket, after Buddy's (q2-fidget, MIT),
 * and the firmware's argv: the ALSA device, then on Bluetooth or USB its volume (NN to apply here,
 * hNN applied by the DAC itself: unity here). */
#include <fcntl.h>
#include <pthread.h>
#include <stdatomic.h>
#include "keytone.h"
#include <linux/fb.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include "engine.h"
#include "platform.h"
#include "orientation.h"
#include "wheel.h"

#define INPUT_SOCK "/tmp/q2-ambient.input.sock"
const char *audio_device = "plughw:0,0";
static int start_gain = 65536;
static int fb = -1, sock = -1;
static struct fb_var_screeninfo var;
static unsigned *mem, line, y0, back, mem_len, visible;
static int can_pan;
static char dir[256];
static volatile sig_atomic_t quit;
static atomic_int click_busy;
static long long last_click=-1000;
/* One detached worker at most. No subprocess, waiting or audio-thread I/O. */
static void *click_worker(void *unused){
 (void)unused;
 FILE *f=fopen("/mnt/data/config.ini","r");int enabled=keytone_allowed(f);if(f)fclose(f);
 if(enabled){const struct {const char *data;int len,timeout;} msg={"buzzer",7,300000};int fd=open("/dev/mcu",O_RDWR|O_CLOEXEC);if(fd>=0){(void)ioctl(fd,0x80044d76u,&msg);close(fd);}}
 atomic_store(&click_busy,0);return NULL;
}
void plat_wheel_click(void){long long now=plat_ms();if(now-last_click<45||atomic_exchange(&click_busy,1))return;last_click=now;pthread_t tid;if(pthread_create(&tid,NULL,click_worker,NULL))atomic_store(&click_busy,0);else pthread_detach(tid);}

static void on_term(int sig) { (void)sig; quit = 1; }

long long plat_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}
const char *plat_dir(void) { return dir; }
const char *plat_media(void) { return "/mnt/mmc"; }
int plat_start_gain(void) { return start_gain; }
int plat_wheel_pct(void) { FILE *f=fopen("/mnt/data/config.ini","r");int pct=wheel_read_pct(f);if(f)fclose(f);return pct; }

int plat_open(int argc, char **argv) {
    if (argc > 1 && argv[1][0]) audio_device = argv[1];
    if (argc > 2 && argv[2][0] && argv[2][0] != 'h') start_gain = bt_gain(atoi(argv[2]));
    snprintf(dir, sizeof dir, "%s", argc > 0 ? argv[0] : "");
    char *slash = strrchr(dir, '/');
    if (slash) *slash = 0;
    else strcpy(dir, ".");

    fb = open("/dev/fb0", O_RDWR | O_CLOEXEC);
    struct fb_fix_screeninfo fix;
    if (fb < 0 || ioctl(fb, FBIOGET_VSCREENINFO, &var) || ioctl(fb, FBIOGET_FSCREENINFO, &fix)) return 0;
    /* Logical upright view is 375x320; the panel buffer is 320x375. */
    if (var.xres != H || var.yres != W || var.bits_per_pixel != 32 ||
        var.red.offset != 16 || var.xoffset || fix.line_length % 4 ||
        fix.line_length / 4 < H) return 0;
    line = fix.line_length / 4;
    unsigned rows = fix.smem_len / fix.line_length;
    if (rows > var.yres_virtual) rows = var.yres_virtual;
    y0 = visible = var.yoffset;
    if (rows < W || y0 > rows - W) return 0;
    can_pan = rows >= 2 * W && (y0 == 0 || y0 == W);
    back = can_pan ? (visible ? 0 : W) : visible;
    mem_len = fix.smem_len;
    mem = mmap(0, mem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);
    if (mem == MAP_FAILED) return mem = 0, 0;

    struct sockaddr_un addr = { .sun_family = AF_UNIX, .sun_path = INPUT_SOCK };
    sock = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    unlink(INPUT_SOCK);
    if (sock >= 0 && bind(sock, (struct sockaddr *)&addr, sizeof addr)) close(sock), sock = -1;
    signal(SIGTERM, on_term);
    signal(SIGINT, on_term);
    signal(SIGPIPE, SIG_IGN);
    if (sock < 0) return 0;
    return 1;
}

static int num(const char **s) {
    int n = 0, neg = 0;
    while (**s == ' ') ++*s;
    if (**s == '-') neg = 1, ++*s;
    while (**s >= '0' && **s <= '9') n = n * 10 + *(*s)++ - '0';
    return neg ? -n : n;
}
int plat_wait(int ms, event_t *e) {
    memset(e, 0, sizeof *e);
    if (quit) return e->kind = 'q', 1;
    struct pollfd p = { sock, POLLIN, 0 };
    if (poll(&p, sock >= 0, ms) <= 0) return quit ? (e->kind = 'q', 1) : 0; /* no socket: just the wait */
    char msg[64];
    long n = recv(sock, msg, sizeof msg - 1, MSG_DONTWAIT);
    if (n <= 0) return 0;
    msg[n] = 0;
    e->kind = msg[0];
    e->what = msg[0] && msg[1] == ' ' ? msg[2] : 0;
    const char *r = e->kind == 'w' || !e->what || !msg[3] ? msg + 1 : msg + 3;
    e->a = num(&r);
    e->b = num(&r);
    if (e->kind != 'k' && e->kind != 'w' && e->kind != 't') e->kind = 0;
    /* Firmware already sends upright 375x320 landscape coordinates. */
    if (e->kind == 't' && (e->a < 0 || e->a >= W || e->b < 0 || e->b >= H)) return 0;
    return e->kind != 0;
}

void plat_show(const pix *canvas) {
    ambient_blit(mem + back * line, line, canvas);
    if (can_pan) {
        var.yoffset = back;
        if (ioctl(fb, FBIOPAN_DISPLAY, &var) == 0) {
            visible = back;
            back = visible ? 0 : W;
        } else {
            can_pan = 0;
            back = visible;
            var.yoffset = visible;
            ambient_blit(mem + visible * line, line, canvas);
        }
    }
}

static int panel_blanked, panel_dimmed;
int plat_screen_power(int on){
 if(fb<0)return 0;
 if(ioctl(fb,FBIOBLANK,on?FB_BLANK_UNBLANK:FB_BLANK_POWERDOWN)<0)return 0;
 panel_blanked=!on;return 1;
}
int plat_screen_dim(int on){
 const char *path="/tmp/q2-ambient.dim";
 if(!on){
  if(unlink(path)&&access(path,F_OK)==0)return 0;
  panel_dimmed=0;return 1;
 }
 FILE *caps=fopen("/tmp/q2-addon.caps","r");if(!caps)return 0;
 char word[64];int supported=0;
 while(fscanf(caps,"%63s",word)==1)if(!strcmp(word,"dim")){supported=1;break;}
 fclose(caps);if(!supported)return 0;
 int fd=open(path,O_WRONLY|O_CREAT|O_CLOEXEC,0600);if(fd<0)return 0;
 close(fd);panel_dimmed=1;return 1;
}
void plat_close(void) {
    if(panel_blanked)(void)plat_screen_power(1);
    if(panel_dimmed)(void)plat_screen_dim(0);
    if (mem && var.yoffset != y0) var.yoffset = y0, ioctl(fb, FBIOPAN_DISPLAY, &var);
    if (mem) munmap(mem, mem_len);
    if (fb >= 0) close(fb);
    if (sock >= 0) close(sock), unlink(INPUT_SOCK);
}
