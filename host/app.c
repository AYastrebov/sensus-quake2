/* SPDX-License-Identifier: GPL-2.0-or-later
 * Quake II in a tile: the engine runs one frame each time Qt has drawn the page, draws it into a framebuffer of ours, and this puts it on the page.
 * The engine has an OpenGL ES 3 context of its own on Qt's window. Qt's says it is ES 2, and so neither meets what the other has set. */
#include "tile.h"
#include "log.h"
#include "ihupad.h"
#include "../engine/plat.h"
#include <ihu/gles2.h>

#define GL(X) \
  X(void, glDisable, (unsigned)) X(void, glGetIntegerv, (unsigned, int *)) X(void, glGenFramebuffers, (int, unsigned *)) X(void, glBindFramebuffer, (unsigned, unsigned)) \
  X(void, glGenRenderbuffers, (int, unsigned *)) X(void, glBindRenderbuffer, (unsigned, unsigned)) X(void, glRenderbufferStorage, (unsigned, unsigned, int, int)) \
  X(void, glFramebufferRenderbuffer, (unsigned, unsigned, unsigned, unsigned)) X(unsigned, glCheckFramebufferStatus, (unsigned)) \
  X(void, glBlitFramebuffer, (int, int, int, int, int, int, int, int, unsigned, unsigned)) X(unsigned, glGetError, (void)) X(const char *, glGetString, (unsigned))
#define EGL(X) \
  X(void *, eglGetCurrentDisplay, (void)) X(void *, eglGetCurrentContext, (void)) X(void *, eglGetCurrentSurface, (int)) X(int, eglQueryContext, (void *, void *, int, int *)) \
  X(int, eglChooseConfig, (void *, const int *, void **, int, int *)) X(void *, eglCreateContext, (void *, void *, void *, const int *)) \
  X(int, eglMakeCurrent, (void *, void *, void *, void *)) X(int, eglQuerySurface, (void *, void *, int, int *)) X(int, eglGetError, (void))
#define X(r, n, a) static r (*p_##n) a;
GL(X)
EGL(X)
#undef X
static HANDLE gles, egl;
void *pf_gl(const char *name)
{
  wchar_t w[80]; int i = 0;
  for (; name[i] && i < 79; i++) w[i] = (BYTE)name[i];
  w[i] = 0;
  return gles ? (void *)GetProcAddressW(gles, w) : 0;
}

/* The unit's library takes floats in the whole-number registers, our compiler gives them in the others */
static unsigned bits(float f) { union { float f; unsigned u; } x = { f }; return x.u; }
static void (*raw[5])();
static void f_clear(float a, float b, float c, float d) { ((void (*)(unsigned, unsigned, unsigned, unsigned))raw[0])(bits(a), bits(b), bits(c), bits(d)); }
static void f_offset(float a, float b) { ((void (*)(unsigned, unsigned))raw[1])(bits(a), bits(b)); }
static void f_uniform1(int at, float a) { ((void (*)(int, unsigned))raw[2])(at, bits(a)); }
static void f_uniform4(int at, float a, float b, float c, float d) { ((void (*)(int, unsigned, unsigned, unsigned, unsigned))raw[3])(at, bits(a), bits(b), bits(c), bits(d)); }
static void f_range(float a, float b) { ((void (*)(unsigned, unsigned))raw[4])(bits(a), bits(b)); }
void pf_gl_float(const char *name, void **function)
{
  void *const mine[5] = { f_clear, f_offset, f_uniform1, f_uniform4, f_range };
  int i = name[2] == 'D' ? 4 : name[2] == 'C' ? 0 : name[2] == 'P' ? 1 : name[9] == '1' ? 2 : 3;
  *(void **)&raw[i] = pf_gl(name);
  *function = mine[i];
}

/* ---- the engine's context ---- */
static void *display, *surface, *qt_context, *own_context;
static int window_high;
static int make_context(void)
{
  int id = 0, n = 0;
  void *config;
  if (!p_eglQueryContext(display, qt_context, 0x3028 /* CONFIG_ID */, &id)) return 0;
  const int want[] = { 0x3028, id, 0x3038 }, version[] = { 0x3098 /* CLIENT_VERSION */, 3, 0x3038 };
  if (!p_eglChooseConfig(display, want, &config, 1, &n) || n < 1) return 0;
  own_context = p_eglCreateContext(display, config, 0, version);
  return own_context != 0;
}
static int enter(void)
{
  display = p_eglGetCurrentDisplay(); surface = p_eglGetCurrentSurface(0x3059 /* DRAW */); qt_context = p_eglGetCurrentContext();
  if (!own_context && !make_context()) { ihu_log(L"[q2] no context of our own: EGL error %x", p_eglGetError()); return 0; }
  p_eglQuerySurface(display, surface, 0x3056 /* HEIGHT */, &window_high);
  if (p_eglMakeCurrent(display, surface, surface, own_context)) return 1;
  ihu_log(L"[q2] our context is refused: EGL error %x", p_eglGetError());
  return 0;
}
static void leave(void) { if (!p_eglMakeCurrent(display, surface, surface, qt_context)) ihu_log(L"[q2] Qt's context is refused: EGL error %x", p_eglGetError()); }

/* ---- the engine's screen ---- */
static unsigned picture, parts[2];
/* 4:3 above the touch controls and in a tile; with a pad the whole full screen, which stands upright */
static int wide = 768, high = 576, want_wide = 768, want_high = 576;
static TilePlace place;
static int px, py, pw, ph;                                /* the picture on the screen */
static int pad_there;
static void lay_out(void)
{
  if (place.w <= 0 || place.h <= 0) return;
  int all = pad_there && place.state == TILE_FULL;
  if (place.state == TILE_FULL) { want_wide = place.w; want_high = all ? place.h : place.w * 3 / 4; }
  pw = place.w; ph = pw * high / wide;
  if (ph > place.h) { ph = place.h; pw = ph * wide / high; }
  px = place.x + (place.w - pw) / 2; py = place.y;
  tile_set("pictureHeight", all ? place.h : ph);
}
unsigned pf_picture(void) { return picture; }
void pf_picture_size(int *w, int *h) { *w = wide; *h = high; }
static int make_picture(void)
{
  static const struct { unsigned what; const wchar_t *name; } say[] = { { 0x1F01, L"renderer" }, { 0x1F02, L"version" } };
  for (int i = 0; i < 2; i++) { const char *t = p_glGetString(say[i].what); wchar_t w[100]; int n = 0; for (; t && t[n] && n < 99; n++) w[n] = (BYTE)t[n]; w[n] = 0; ihu_log(L"[q2] %s: %s", say[i].name, w); }
  if (!picture) { p_glGenFramebuffers(1, &picture); p_glGenRenderbuffers(2, parts); }
  p_glBindFramebuffer(0x8D40, picture);
  p_glBindRenderbuffer(0x8D41, parts[0]); p_glRenderbufferStorage(0x8D41, 0x8058 /* RGBA8 */, wide, high); p_glFramebufferRenderbuffer(0x8D40, 0x8CE0, 0x8D41, parts[0]);
  p_glBindRenderbuffer(0x8D41, parts[1]); p_glRenderbufferStorage(0x8D41, 0x88F0 /* DEPTH24_STENCIL8 */, wide, high); p_glFramebufferRenderbuffer(0x8D40, 0x821A, 0x8D41, parts[1]);
  unsigned s = p_glCheckFramebufferStatus(0x8D40);
  if (s != 0x8CD5) ihu_log(L"[q2] no framebuffer: %x", s);
  return s == 0x8CD5;
}

/* ---- where the data is: in the package (only for the trial), in our own folder, on a stick ---- */
static char data[300];
static int find_data(void)
{
  const char *tries[] = { pf_app(), pf_base() };
  char p[330], name[100];
  for (int i = 0; i < 2; i++) {
    int n = (int)strlen(tries[i]);
    memcpy(p, tries[i], n);
    memcpy(p + n, i ? "/baseq2/pak0.pak" : "baseq2/pak0.pak", i ? 17 : 16);
    if (pf_kind(p) == 1) { memcpy(data, tries[i], n + 1); return 1; }
  }
  if (!pf_find("/UH*", name, sizeof name)) { pf_find_end(); return 0; }
  do {
    int n = (int)strlen(name);
    p[0] = '/'; memcpy(p + 1, name, n); memcpy(p + 1 + n, "/baseq2/pak0.pak", 17);
    if (pf_kind(p) == 1) { memcpy(data, p, n + 1); data[n + 1] = 0; pf_find_end(); return 1; }
  } while (pf_find_next(name, sizeof name));
  pf_find_end();
  return 0;
}

/* ---- the page's controls and the pad ---- */
static float stick_x, stick_y, turned, looked;
static unsigned page_held;
void page_stick(int x, int y) { stick_x = (float)x / 100.f; stick_y = (float)y / 100.f; }
void page_look(int dx, int dy) { turned += (float)dx * .3f; looked += (float)dy * .22f; }
void page_keys(int k) { page_held = (unsigned)k; }
static float axis(short v) { float f = (float)v / 32768.f; return f > .18f ? (f - .18f) / .82f : f < -.18f ? (f + .18f) / .82f : 0; }
void pf_input(PfInput *in)
{
  static const struct { DWORD pad; int key; } map[] = {
    { PAD_A, PK_JUMP }, { PAD_B, PK_DUCK }, { PAD_X, PK_USE }, { PAD_Y, PK_NEXT }, { PAD_RB, PK_NEXT }, { PAD_LB, PK_INVENTORY }, { PAD_MENU, PK_MENU },
    { PAD_UP, PK_UP }, { PAD_DOWN, PK_DOWN }, { PAD_LEFT, PK_LEFT }, { PAD_RIGHT, PK_RIGHT } };
  PadState s;
  in->walk = stick_y; in->side = stick_x; in->turn = in->look = 0;
  in->turned = turned; in->looked = looked; turned = looked = 0;
  in->keys = page_held;
  int there = pad_read(&s);
  if (there != pad_there) { pad_there = there; ihu_log(there ? L"[pad] a pad is there" : L"[pad] the pad is gone"); tile_set("padThere", there); lay_out(); }
  if (!there) return;
  if (axis(s.ly) || axis(s.lx)) { in->walk = axis(s.ly); in->side = axis(s.lx); }
  in->turn = axis(s.rx); in->look = axis(s.ry);
  if (s.rt > 300) in->keys |= 1u << PK_FIRE;
  if (s.lt > 300) in->keys |= 1u << PK_JUMP;
  for (unsigned i = 0; i < sizeof map / sizeof *map; i++) if (s.buttons & map[i].pad) in->keys |= 1u << map[i].key;
}

/* ---- may it play? In full screen, on the screen, and while the car stands. Where the car says nothing within a second, a person is asked, each time ---- */
void ask_restart(void); void drive_listen(void); void drive_unlisten(void); int drive_told(void);
void pf_sound_hold(int on);
enum { PLAYS, ASKING, QUESTION, DRIVING, WAITS, NO_DATA, TILE };          /* main.qml's `gate` */
static int gate = -1, trusted;                            /* trusted: somebody has said that the car is parked */
static DWORD asked_at;
static long long last;
static int frames, slowest, busy, late;                   /* late: frames that came 34 ms or more after the one before */
static DWORD counted;
static int state;                                        /* 0 to be started, 1 runs, -1 has ended */
static void ended(const char *s)
{
  wchar_t w[300]; char p[330]; int i = 0, n = (int)strlen(data);
  memcpy(p, data, n); memcpy(p + n, "/baseq2/pak0.pak", 17);
  if (n && pf_kind(p) != 1) s = "The USB stick with the game is gone";
  for (; s[i] && i < 299; i++) w[i] = (BYTE)s[i];
  w[i] = 0; state = -1;
  ihu_log(L"[q2] ended: %s", w);
  tile_set_text("message", w, i); tile_set("running", 0);
}

static int on_top(void) { return tile_shown() && place.state == TILE_FULL; }
static void turn(int g)
{
  static const wchar_t *const says[] = { L"plays", L"asks the car whether it is parked", L"the car says nothing: is it parked?", L"stops: the car drives", L"waits", L"no game data yet", L"is a tile" };
  if (g == gate) return;
  gate = g;
  ihu_log(L"[gate] %s", says[g]);
  pf_sound_hold(g != PLAYS);
  tile_set("gate", g);
  last = pf_us(); counted = GetTickCount(); frames = busy = slowest = late = 0;
  tile_redraw();
}
static int look_for_data(void)
{
  static DWORD at;
  if (state || *data) return 1;
  if (at && GetTickCount() - at < 1000) return 0;
  at = GetTickCount() | 1;
  if (!find_data()) return 0;
  ihu_log(L"[q2] the game data is %s", data[0] == '/' && data[1] == 'U' && data[2] == 'H' ? L"on a stick" : L"with the app");
  return 1;
}
/* ask again: the page is full now, or somebody wants to go on */
static void want(void) { asked_at = GetTickCount() | 1; trusted = 0; drive_listen(); turn(ASKING); }
void page_act(int what)                                   /* 1 it is parked, 2 it is not, 3 go on, 4 start again */
{
  if (what == 4 && state < 0) { ask_restart(); }
  if (what == 1 && gate == QUESTION && drive_told() < 0) { ihu_log(L"[car] somebody says that it is parked"); trusted = 1; }
  if (what == 2) turn(WAITS);
  if (what == 3 && gate == WAITS) want();
}
void on_beat(void)
{
  int d = drive_told();
  if (state < 0) return;
  if (!on_top()) { turn(TILE); return; }
  if (gate < 0 || gate == TILE) want();
  if (d > 0) { trusted = 0; turn(DRIVING); return; }
  if (gate == DRIVING) turn(WAITS);                       /* it stands again: goes on when somebody says so */
  if (gate == WAITS || gate == PLAYS) return;
  if (d < 0 && !trusted) { turn(GetTickCount() - asked_at < 1000 ? ASKING : QUESTION); return; }
  turn(look_for_data() ? PLAYS : NO_DATA);
}

/* more words for the engine, for trials: app\q2args.txt, one line */
static int arguments(char **v)
{
  static char size_w[8] = "768", size_h[8] = "576";
  static char *fixed[] = { "quake2", "-datadir", data, "+set", "vid_renderer", "gles3", "+set", "r_mode", "-1", "+set", "r_customwidth", size_w, "+set", "r_customheight", size_h,
    "+set", "vid_fullscreen", "0", "+set", "logfile", "0", "+set", "busywait", "0", "+set", "s_openal", "0", "+set", "vid_gamma", "1.6", "+bind", ",", "weapprev" };
  int n = sizeof fixed / sizeof *fixed - 3;
  for (int i = 0; i < n; i++) v[i] = fixed[i];
  wchar_t w[300]; DWORD size = 0;
  wsprintfW(w, L"%sq2args.txt", tile_dir());
  char *more = ihu_read_file(w, &size);
  for (char *p = more; p && *p && n < 60;) {
    while (*p && *p <= ' ') *p++ = 0;
    if (*p) v[n++] = p;
    while (*p > ' ') p++;
  }
  v[n] = 0;
  return n;
}
void on_start(void)
{
  gles = LoadLibraryW(L"libGLESv2.dll"); egl = LoadLibraryW(L"libEGL.dll");
#define X(r, n, a) if (!(*(void **)&p_##n = pf_gl(#n))) { ihu_log(L"[q2] libGLESv2.dll has no " L## #n); state = -1; }
  GL(X)
#undef X
#define X(r, n, a) if (!(*(void **)&p_##n = egl ? (void *)GetProcAddressW(egl, L## #n) : 0)) { ihu_log(L"[q2] libEGL.dll has no " L## #n); state = -1; }
  EGL(X)
#undef X
  if (state) ended("This unit has no OpenGL ES 3.");
  ihu_log(L"[pad] set up: %d, error %u", pad_open(tile_base()), pad_error());
}
void on_placed(const TilePlace *p) { place = *p; lay_out(); }
void on_draw(void)
{
  static int said;
  if (state < 0 || pw <= 0) return;
  if (gate != PLAYS && !(state && gate == TILE)) return;  /* the page says why; a tile shows the last picture */
  if (!state && said++ < 3) { tile_redraw(); return; }    /* first the page says that it is starting: that takes a while */
  if (!enter()) { ended("No OpenGL ES 3 context."); return; }
  if (!state) {
    static char *v[64];
    if (!make_picture()) { leave(); ended("No framebuffer."); return; }
    DWORD t = GetTickCount();
    int n = arguments(v);
    if (!q2_start(n, v)) { leave(); ended(q2_why()); return; }
    ihu_log(L"[q2] started in %u ms", GetTickCount() - t);
    state = 1; last = pf_us(); counted = GetTickCount();
    tile_set("running", 1);
  } else if (gate == PLAYS) {
    if (wide != want_wide || high != want_high) {
      wide = want_wide; high = want_high;
      ihu_log(L"[q2] the picture is %d x %d now", wide, high);
      if (!make_picture()) { leave(); ended("No framebuffer."); return; }
      q2_resize(high > wide ? 100 : 90);
      lay_out();
    }
    long long now = pf_us();
    int us = (int)(now - last);
    last = now;
    if (us >= 34000) late++;
    if (us > 200000) us = 200000;                         /* it was hidden, or a level has been loaded */
    p_glBindFramebuffer(0x8D40, picture);
    int went = q2_frame(us), took = (int)(pf_us() - now);
    if (took > slowest) slowest = took;
    busy += took;
    if (!went) { leave(); ended(q2_why()); return; }
  }
  static int told;
  unsigned e = p_glGetError();
  if (e && told++ < 5) ihu_log(L"[q2] OpenGL error %x in the engine", e);
  int bottom = window_high - py - ph;
  p_glDisable(0x0C11);
  p_glBindFramebuffer(0x8CA8, picture); p_glBindFramebuffer(0x8CA9, 0);
  p_glBlitFramebuffer(0, 0, wide, high, px, bottom, px + pw, bottom + ph, 0x4000, 0x2601 /* linear */);
  if ((e = p_glGetError()) && told++ < 5) ihu_log(L"[q2] OpenGL error %x in the copy", e);
  leave();
  if (gate != PLAYS) return;
  frames++;
  DWORD t = GetTickCount();
  if (t - counted >= 5000) {
    static void (*memory)(DWORD *);
    DWORD m[8] = { sizeof m };                            /* MEMORYSTATUS */
    if (!memory) *(void **)&memory = GetProcAddressW(LoadLibraryW(L"coredll.dll"), L"GlobalMemoryStatus");
    if (memory) memory(m);
    ihu_log(L"[speed] %u frames a second, %d x %d, the engine %u us of each, the slowest %u, %u late of %u; memory: %u%% in use, %u MB free, of our own space %u MB",
            frames * 1000 / (t - counted), wide, high, busy / frames, slowest, late, frames, m[1], m[3] >> 20, m[7] >> 20);
    tile_set("fps", (int)(frames * 1000 / (t - counted)));
    frames = slowest = busy = late = 0; counted = t;
  }
  tile_set("playing", q2_playing());
}
void on_frame(void) { if (state >= 0 && gate == PLAYS) tile_redraw(); }
void on_shown(int s) { if (s) tile_redraw(); else if (state >= 0) turn(TILE); }
void on_end(void) { drive_unlisten(); }
