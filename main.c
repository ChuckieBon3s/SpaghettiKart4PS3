#include "view.h"
#ifdef HOST
// Stable libzip 1.x API for host fixture tests.
struct zip;
struct zip_file;
extern struct zip *zip_open(const char *, int, int *);
extern int zip_close(struct zip *), zip_get_num_files(struct zip *);
extern const char *zip_get_name(struct zip *, uint64_t, uint32_t);
extern struct zip_file *zip_fopen_index(struct zip *, uint64_t, uint32_t);
extern int64_t zip_fread(struct zip_file *, void *, uint64_t);
extern int zip_fclose(struct zip_file *);
#undef ROOT
#define ROOT "build/"
static void logit(const char *s) { puts(s); }
#else
#include <zip.h>
static void logit(const char *);
#endif
typedef int16_t s16;
typedef uint16_t u16;
typedef int32_t s32;
typedef struct {
  s16 x, y, z;
  u16 trackSectionId;
} TrackPathPoint;
static int gIsMirrorMode;
#include "path.inc"
#define MAXPTS 2000
#define LIMIT 256
typedef struct {
  int n;
  char name[96];
  TrackPathPoint pts[MAXPTS];
} Route;
static Route routes[LIMIT];
static int total, cur, game, engine, bad, vertices, sections, paused;
static float cursor;
static char origin[96];
static U read16(const unsigned char *b, int be) {
  return be ? b[0] * 256u + b[1] : b[1] * 256u + b[0];
}
static U read32(const unsigned char *b, int be) {
  return (read16(b + (be ? 0 : 2), be) << 16) | read16(b + (be ? 2 : 0), be);
}
static int readall(struct zip_file *f, unsigned char *b, int len) {
  while (len) {
    int n = zip_fread(f, b, len);
    if (n <= 0)
      return 0;
    b += n;
    len -= n;
  }
  return 1;
}
static int loadEntry(struct zip_file *f, const char *name) {
  unsigned char header[68];
  if (!readall(f, header, sizeof header))
    return 0;
  int be = 0;
  U tag = read32(header + 4, 0);
  if (tag != 0x50415453 && tag != 0x43565458 && tag != 0x5343544e) {
    be = 1;
    tag = read32(header + 4, 1);
  }
  if (tag != 0x50415453 && tag != 0x43565458 && tag != 0x5343544e)
    return 0;
  if (read32(header + 8, be) != 0)
    return -1;
  U n = read32(header + 64, be);
  if (!n || n > 1000000)
    return -1;
  if (tag == 0x43565458) {
    vertices++;
    return 0;
  }
  if (tag == 0x5343544e) {
    sections++;
    return 0;
  }
  if (n > MAXPTS || total >= LIMIT)
    return -1;
  static unsigned char raw[MAXPTS * 8];
  static TrackPathPoint temp[MAXPTS + 1];
  if (!readall(f, raw, n * 8))
    return -1;
  for (U i = 0; i < n; i++) {
    unsigned char *p = raw + 8 * i;
    temp[i] = (TrackPathPoint){read16(p, be), read16(p + 2, be),
                               read16(p + 4, be), read16(p + 6, be)};
  }
  temp[n] = (TrackPathPoint){-32768, -32768, -32768, 0};
  Route *r = routes + total;
  r->n = process_path_data(r->pts, temp);
  if (r->n < 2)
    return -1;
  const char *base = strrchr(name, '/');
  snprintf(r->name, sizeof r->name, "%.90s", base ? base + 1 : name);
  return 1;
}
/* Only the fixed Harbour XML format from the pinned engine assets. */
static int harbour(struct zip_file *f) {
  static char xml[65536];
  int off = 0;
  while (off < 65535) {
    int n = zip_fread(f, xml + off, 65535 - off);
    if (n < 0)
      return -1;
    if (!n)
      break;
    off += n;
  }
  xml[off] = 0;
  static TrackPathPoint src[MAXPTS + 1];
  char *start = strstr(xml, "<TrackWaypoint>");
  if (!start)
    return -1;
  int count = 0;
  while ((start = strstr(start, "<Point "))) {
    int x, y, z, id;
    if (count == MAXPTS ||
        sscanf(start, "<Point X=\"%6d\" Y=\"%6d\" Z=\"%6d\" ID=\"%5d\"", &x, &y,
               &z, &id) != 4)
      return -1;
    src[count++] = (TrackPathPoint){x, y, z, id};
    start += 7;
  }
  src[count] = (TrackPathPoint){-32768, -32768, -32768, 0};
  Route *r = &routes[0];
  r->n = process_path_data(r->pts, src);
  strcpy(r->name, "HARBOUR   /   Engine course");
  return r->n >= 2 ? 1 : -1;
}
static int inspect(const char *path, int kart) {
  int err = 0;
  struct zip *z = zip_open(path, 0, &err);
  if (!z)
    return -1;
  int num = zip_get_num_files(z);
  if (!kart && num > 0) {
    for (int i = 0; i < num; i++) {
      const char *name = zip_get_name(z, i, 0);
      if (!name || strcmp(name, "tracks/harbour/data_paths"))
        continue;
      struct zip_file *f = zip_fopen_index(z, i, 0);
      if (f) {
        int rc = harbour(f);
        if (zip_fclose(f) || rc != 1)
          bad++;
        else
          total = 1;
      }
      break;
    }
  }
  if (kart && num > 0) {
    snprintf(origin, sizeof origin, "%s", path);
    for (int i = 0; i < num; i++) {
      const char *name = zip_get_name(z, i, 0);
      if (!name)
        continue;
      if (!strstr(name, "track") && !strstr(name, "path") &&
          !strstr(name, "course") && !strstr(name, "waypoint"))
        continue;
      struct zip_file *f = zip_fopen_index(z, i, 0);
      if (!f) {
        bad++;
        continue;
      }
      int rc = loadEntry(f, name);
      if (zip_fclose(f) || rc < 0)
        bad++;
      else
        total += rc;
    }
  }
  zip_close(z);
  return num;
}
static void scan(void) {
  total = cur = bad = vertices = sections = 0;
  cursor = 0;
  origin[0] = 0;
  engine = inspect(ROOT "spaghetti.o2r", 0);
#ifdef HOST
  game = inspect(ROOT "fixture.o2r", 1);
#else
  game = inspect(ROOT "mk64.o2r", 1);
#endif
#ifndef HOST
  for (int i = 0; i < 8 && game <= 0; i++) {
    char path[64];
    snprintf(path, sizeof path, "/dev_usb%03d/mk64.o2r", i);
    game = inspect(path, 1);
  }
#endif
  char buf[256];
  snprintf(
      buf, sizeof buf,
      "engine=%d game=%d paths=%d cvtx=%d sections=%d skipped=%d mirror=%d %s",
      engine, game, total, vertices, sections, bad, gIsMirrorMode, origin);
  logit(buf);
}
static void line(int x, int y, int X, int Y, U color) {
  int n = abs(X - x) + abs(Y - y);
  if (!n)
    n = 1;
  for (int i = 0; i <= n; i++)
    box(x + (X - x) * i / n, y + (Y - y) * i / n, 3, 3, color);
}
static void draw(void) {
  char buf[100];
  box(0, 0, W, H, BG);
  box(0, 0, W, 5, AMBER);
  label(48, 28, "SPAGHETTI KART", 2, PAPER);
  label(663, 37, "PS3  /  TRACK PROBE  0.1", 1, TEAL);
  if (game <= 0)
    snprintf(buf, sizeof buf,
             "Harbour preview    /    Add mk64.o2r to a FAT32 USB drive for "
             "more paths.");
  else
    snprintf(buf, sizeof buf,
             "Engine files %d     Game files %d     Paths %d     Skipped %d",
             engine, game, total, bad);
  label(48, 76, buf, 1, SOFT);
  box(46, 110, 868, 310, NAVY);
  if (total) {
    Route *r = &routes[cur];
    int minx = 32767, maxx = -32768, minz = 32767, maxz = -32768;
    for (int i = 0; i < r->n; i++) {
      TrackPathPoint p = r->pts[i];
      if (p.x < minx)
        minx = p.x;
      if (p.x > maxx)
        maxx = p.x;
      if (p.z < minz)
        minz = p.z;
      if (p.z > maxz)
        maxz = p.z;
    }
    float s = fminf(785.f / (maxx - minx + 1), 260.f / (maxz - minz + 1));
    int px = 0, py = 0, mx = 0, my = 0, k = (int)cursor % r->n;
    for (int i = 0; i < r->n; i++) {
      int x = 480 + (r->pts[i].x - (minx + maxx) * .5f) * s,
          y = 265 + (r->pts[i].z - (minz + maxz) * .5f) * s;
      if (i)
        line(px, py, x, y,
             is_path_point_in_range(i, k, 1, 1, r->n) > 0 ? AMBER : TEAL);
      if (i == k) {
        mx = x;
        my = y;
      }
      px = x;
      py = y;
    }
    box(mx - 5, my - 5, 12, 12, PAPER);
    box(mx - 3, my - 3, 8, 8, AMBER);
    snprintf(buf, sizeof buf, "%d/%d  %.48s   %d points  %s", cur + 1, total,
             r->name, r->n, gIsMirrorMode ? "MIRROR" : "");
    label(48, 435, buf, 1, PAPER);
  } else {
    center(183, game <= 0 ? "Game archive needed" : "No readable V0 paths", 2,
           AMBER);
    center(246, "Place mk64.o2r at the root of a FAT32 USB drive.", 1, PAPER);
    center(278, "Press X to scan again. This build does not run races.", 1,
           SOFT);
    center(322,
           "Engine and game counts of -1 mean the file could not be opened.", 1,
           SOFT);
  }
  label(48, 482,
        "LEFT / RIGHT  Path    X  Rescan    TRIANGLE  Mirror    START  Pause   "
        " O  Exit",
        1, TEAL);
}
enum {
  LEFT = 1,
  RIGHT = 2,
  UP = 4,
  DOWN = 8,
  CROSS = 16,
  CIRCLE = 32,
  START = 64,
  TRI = 128,
  SQUARE = 256
};
static int step(int held, int press, float dt) {
  if (press & CIRCLE)
    return 1;
  if (press & START)
    paused = !paused;
  if (press & TRI)
    gIsMirrorMode ^= 1;
  if (press & (TRI | CROSS))
    scan();
  if (total) {
    if (press & (LEFT | RIGHT)) {
      cur = (cur + ((press & RIGHT) ? 1 : total - 1)) % total;
      cursor = 0;
    }
    if (!paused)
      cursor = fmodf(cursor + dt * routes[cur].n / 15.f, routes[cur].n);
  }
  return 0;
}
#include "platform.inc"
#ifdef HOST
#include <assert.h>
int main(void) {
  scan();
  draw();
  assert(engine > 0 && total == 3 && bad == 1 && routes[1].n == 4 &&
         routes[2].n == 4);
  assert(routes[0].n > 400 && routes[0].pts[0].x == 15 &&
         routes[1].pts[0].x == -50 && routes[2].pts[2].trackSectionId == 300);
  printf("Harbour: %d points\n", routes[0].n);
  game = -1;
  total = 1;
  draw();
  FILE *f = fopen("build/preview.ppm", "wb");
  assert(f);
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int j = 0; j < H; j++)
    for (int i = 0; i < W; i++) {
      U p = frame[j][i];
      fputc(p >> 16, f);
      fputc(p >> 8, f);
      fputc(p, f);
    }
  fclose(f);
  step(0, TRI, .02f);
  assert(routes[0].pts[0].x == -15 && routes[1].pts[0].x == 50);
  step(0, RIGHT, .02f);
  assert(cur == 1);
  draw();
  puts("Paths, truncation, endian conversion, mirror and selection passed");
}
#endif
