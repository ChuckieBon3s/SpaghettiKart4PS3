#ifndef HOST
#include <io/pad.h>
#include <lv2/systime.h>
#include <malloc.h>
#include <rsx/rsx.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <unistd.h>
static int quit, overlay;
static void cb(u64 status, u64 param, void *ud) {
  if (status == SYSUTIL_MENU_OPEN) {
    overlay = 1;
  }
  if (status == SYSUTIL_MENU_CLOSE)
    overlay = 0;
  if (status == SYSUTIL_EXIT_GAME)
    quit = 1;
}
static void logit(const char *msg) {
  FILE *f = fopen(ROOT "boot.log", "a");
  if (f) {
    fprintf(f, "%s\n", msg);
    fclose(f);
  }
}
int main(void) {
  logit("SpaghettiKart track probe 0.2");
  scan();
  gcmContextData *ctx;
  void *host = memalign(1024 * 1024, 32 * 1024 * 1024);
  if (!host || rsxInit(&ctx, 1024 * 1024, 32 * 1024 * 1024, host))
    return 2;
  videoState state;
  videoResolution res;
  videoConfiguration cfg = {0};
  if (videoGetState(VIDEO_PRIMARY, 0, &state) ||
      videoGetResolution(state.displayMode.resolution, &res))
    return 3;
  unsigned w = res.width, h = res.height;
  if (!w || !h || w > 1920 || h > 1080)
    return 4;
  cfg.resolution = state.displayMode.resolution;
  cfg.format = VIDEO_BUFFER_FORMAT_XRGB;
  cfg.pitch = w * 4;
  cfg.aspect = VIDEO_ASPECT_AUTO;
  if (videoConfigure(VIDEO_PRIMARY, &cfg, NULL, 1))
    return 5;
  gcmSetFlipMode(GCM_FLIP_VSYNC);
  U *buf[2];
  unsigned col[1920];
  for (int i = 0; i < 2; i++) {
    u32 off;
    buf[i] = rsxMemalign(64, 4 * w * h);
    if (!buf[i])
      return 6;
    rsxAddressToOffset(buf[i], &off);
    if (gcmSetDisplayBuffer(i, off, w * 4, w, h))
      return 7;
  }
  for (int i = 0; i < w; i++)
    col[i] = i * W / w;

  ioPadInit(7);
  sysUtilRegisterCallback(0, cb, NULL);
  gcmResetFlipStatus();
  logit("video and input ready");
  int idx = 0, last = 0, held = 0, first = 1;
  int64_t then = sysGetSystemTime();
  while (!quit) {
    sysUtilCheckCallback();
    padData pad = {0};
    if (ioPadGetData(0, &pad) == 0 && pad.len)
      held = (pad.BTN_LEFT ? LEFT : 0) | (pad.BTN_RIGHT ? RIGHT : 0) |
             (pad.BTN_UP ? UP : 0) | (pad.BTN_DOWN ? DOWN : 0) |
             (pad.BTN_CROSS ? CROSS : 0) | (pad.BTN_CIRCLE ? CIRCLE : 0) |
             (pad.BTN_START ? START : 0) | (pad.BTN_TRIANGLE ? TRI : 0) |
             (pad.BTN_SQUARE ? SQUARE : 0);
    int64_t now = sysGetSystemTime();
    float dt = fminf(.08f, (now - then) * 1e-6f);
    then = now;
    if (overlay)
      held = 0;
    if (step(held, held & ~last, dt))
      break;
    last = held;

    draw();
    if (!first) {
      int tries = 0;
      while (gcmGetFlipStatus() && !quit) {
        usleep(1000);
        sysUtilCheckCallback();
        if (++tries > 3000) {
          logit("flip timeout");
          return 8;
        }
      }
    }
    if (quit)
      break;
    gcmResetFlipStatus();
    U *dst = buf[idx];
    for (unsigned j = 0; j < h; j++) {
      U *src = frame[j * H / h];
      for (unsigned i = 0; i < w; i++)
        *dst++ = src[col[i]];
    }
    __asm__ volatile("sync" ::: "memory");
    if (gcmSetFlip(ctx, idx) < 0)
      break;
    rsxFlushBuffer(ctx);
    gcmSetWaitFlip(ctx);
    idx ^= 1;
    if (first) {
      logit("first flip submitted");
      first = 0;
    }
  }
  ioPadEnd();
  sysUtilUnregisterCallback(0);
  logit("exit");
  return 0;
}

#endif
