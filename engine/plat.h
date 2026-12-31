/* SPDX-License-Identifier: GPL-2.0-or-later
 * What the engine's side may ask of the unit's side (host/). Plain types only: the two sides see different headers (musl's here, OpenIHU's there). */
#pragma once
enum { PF_READ, PF_WRITE, PF_APPEND, PF_UPDATE };
void *pf_open(const char *path, int how);              /* paths with / or \ ; 0: not there */
int pf_read(void *file, void *to, int n);              /* bytes, or -1 */
int pf_write(void *file, const void *from, int n);
long long pf_seek(void *file, long long at, int from); /* the new place, or -1 */
void pf_close(void *file);
int pf_kind(const char *path);                         /* 0 nothing, 1 a file, 2 a folder */
int pf_mkdir(const char *path);
int pf_remove(const char *path);
int pf_rename(const char *from, const char *to);
int pf_find(const char *pattern, char *name, int n);   /* the first file of a pattern: 1, or 0 */
int pf_find_next(char *name, int n);
void pf_find_end(void);
void *pf_alloc(unsigned n);                            /* cleared, aligned to 8 */
void pf_free(void *p);
long long pf_us(void);
long long pf_date(void);                               /* seconds since 1970 */
void pf_sleep(int ms);
void pf_say(const char *line);                         /* to the log */
void *pf_gl(const char *name);
void pf_gl_float(const char *name, void **function);   /* the same, taking its floats as our compiler gives them */
unsigned pf_picture(void);                             /* the framebuffer that is the engine's screen */
void pf_picture_size(int *w, int *h);
const char *pf_app(void);                              /* the package's folder, with / at the end */
const char *pf_base(void);                             /* the folder of our own files */
int pf_sound(int rate, void (*fill)(void *, unsigned char *, int));
void pf_sound_run(int on);
void pf_lock(void);
void pf_unlock(void);
typedef struct { float walk, side, turn, look, turned, looked; unsigned keys; } PfInput;
/* keys, one bit each. turned and looked are degrees since the last call, turn and look a stick's place */
enum { PK_FIRE, PK_JUMP, PK_DUCK, PK_USE, PK_NEXT, PK_PREV, PK_MENU, PK_UP, PK_DOWN, PK_LEFT, PK_RIGHT, PK_OK, PK_BACK, PK_INVENTORY, PK_COUNT };
void pf_input(PfInput *in);

/* the other way: what host/ calls */
int q2_start(int argc, char **argv);                   /* 0: it failed, q2_why says why */
int q2_frame(int us);
void q2_resize(int fov);                               /* pf_picture_size says something new */
const char *q2_why(void);
int q2_playing(void);                                  /* 1 in a game, 0 in a menu or the console */
