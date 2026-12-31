/* SPDX-License-Identifier: GPL-2.0-or-later
 * What the files of third_party/musl need of a system, and what the engine needs beside them. */
#include "stdio_impl.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <wchar.h>
#include <locale.h>
#include "plat.h"

static int the_errno;
int *__errno_location(void) { return &the_errno; }
int *___errno_location(void) { return &the_errno; }
char *strerror(int e) { (void)e; return "error"; }
void abort(void) { extern _Noreturn void Sys_Error(const char *, ...); Sys_Error("abort"); }
_Noreturn void exit(int code) { extern _Noreturn void Sys_Error(const char *, ...); Sys_Error("exit %d", code); }
_Noreturn void __assert_fail(const char *what, const char *file, int line, const char *func)
{ extern _Noreturn void Sys_Error(const char *, ...); Sys_Error("%s:%d %s: %s", file, line, func, what); }
char *getenv(const char *n) { (void)n; return 0; }
int putenv(char *s) { (void)s; return 0; }

/* memory: the size is kept in front, for realloc */
void *malloc(size_t n)
{
  size_t *p = n < 0x7FFFFFE0u ? pf_alloc(n + 16) : 0;
  if (!p) { the_errno = ENOMEM; return 0; }
  *p = n;
  return p + 4;
}
void free(void *p) { if (p) pf_free((size_t *)p - 4); }
void *calloc(size_t a, size_t b) { return b && a > 0x7FFFFFE0u / b ? 0 : malloc(a * b); }
void *realloc(void *p, size_t n)
{
  void *q;
  if (!p) return malloc(n);
  if (!n) { free(p); return 0; }
  if (((size_t *)p)[-4] >= n && ((size_t *)p)[-4] < n * 2) return p;
  if ((q = malloc(n))) { size_t m = ((size_t *)p)[-4]; memcpy(q, p, m < n ? m : n); free(p); }
  return q;
}

/* time */
time_t time(time_t *t) { time_t s = pf_date(); if (t) *t = s; return s; }
int gettimeofday(struct timeval *restrict t, void *restrict z) { long long us = pf_us(); (void)z; t->tv_sec = pf_date(); t->tv_usec = us % 1000000; return 0; }
clock_t clock(void) { return (clock_t)pf_us(); }
struct tm *localtime(const time_t *t)
{
  static struct tm r;
  long long d = *t / 86400, s = *t % 86400, z = d + 719468, era = z / 146097, doe = z - era * 146097;
  long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  memset(&r, 0, sizeof r);
  r.tm_mday = doy - (153 * mp + 2) / 5 + 1; r.tm_mon = mp < 10 ? mp + 2 : mp - 10; r.tm_year = yoe + era * 400 + (r.tm_mon < 2) - 1900;
  r.tm_hour = s / 3600; r.tm_min = s / 60 % 60; r.tm_sec = s % 60;
  return &r;
}
struct tm *gmtime(const time_t *t) { return localtime(t); }
size_t strftime(char *restrict s, size_t n, const char *restrict f, const struct tm *restrict t)
{ (void)f; int k = snprintf(s, n, "%04d-%02d-%02d %02d:%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min); return k > 0 && (size_t)k < n ? k : 0; }

/* musl's printf and scanf know wide letters; nothing here has any */
int wctomb(char *s, wchar_t c) { if (!s) return 0; *s = c; return 1; }
size_t mbrtowc(wchar_t *restrict w, const char *restrict s, size_t n, mbstate_t *restrict st) { (void)st; if (!s || !n) return 0; if (w) *w = (unsigned char)*s; return *s != 0; }
int mbsinit(const mbstate_t *st) { (void)st; return 1; }

/* ---- files: musl's FILE over the unit's ---- */
int __lockfile(FILE *f) { (void)f; return 0; }
void __unlockfile(FILE *f) { (void)f; }
FILE *volatile __stdin_used, *volatile __stdout_used, *volatile __stderr_used;
static FILE *no_list;
FILE **__ofl_lock(void) { return &no_list; }
void __ofl_unlock(void) {}
void __stdio_exit_needed(void) {}

static size_t read_some(FILE *f, unsigned char *to, size_t n)
{
  size_t first = n - !!f->buf_size;
  int got = 0;
  if (first) { got = pf_read(f->cookie, to, (int)first); if (got < 0) { f->flags |= F_ERR; return 0; } if ((size_t)got < first) { if (!got) f->flags |= F_EOF; return got; } }
  if (!f->buf_size) return got;
  int more = pf_read(f->cookie, f->buf, (int)f->buf_size);
  if (more <= 0) { if (!got) f->flags |= more ? F_ERR : F_EOF; return got; }
  f->rpos = f->buf; f->rend = f->buf + more;
  to[n - 1] = *f->rpos++;
  return n;
}
static size_t write_some(FILE *f, const unsigned char *from, size_t n)
{
  size_t before = f->wpos - f->wbase;
  if ((before && pf_write(f->cookie, f->wbase, (int)before) != (int)before) || (n && pf_write(f->cookie, from, (int)n) != (int)n)) {
    f->wpos = f->wbase = f->wend = 0; f->flags |= F_ERR; return 0;
  }
  f->wend = f->buf + f->buf_size; f->wpos = f->wbase = f->buf;
  return n;
}
static off_t seek_to(FILE *f, off_t at, int from) { return pf_seek(f->cookie, at, from); }
static int close_it(FILE *f) { pf_close(f->cookie); return 0; }
enum { BUFFER = 4096 };
FILE *fopen(const char *restrict name, const char *restrict mode)
{
  int plus = strchr(mode, '+') != 0, how = *mode == 'r' ? (plus ? PF_UPDATE : PF_READ) : *mode == 'a' ? PF_APPEND : PF_WRITE;
  void *h = pf_open(name, how);
  FILE *f;
  if (!h) { the_errno = ENOENT; return 0; }
  if (!(f = calloc(1, sizeof *f + UNGET + BUFFER))) { pf_close(h); return 0; }
  if (!plus) f->flags = *mode == 'r' ? F_NOWR : F_NORD;
  f->cookie = h; f->buf = (unsigned char *)(f + 1) + UNGET; f->buf_size = BUFFER; f->lbf = EOF; f->lock = -1;
  f->read = read_some; f->write = write_some; f->seek = seek_to; f->close = close_it;
  return f;
}
int fclose(FILE *f) { int r = fflush(f); f->close(f); free(f); return r; }
int remove(const char *p) { return pf_remove(p) ? 0 : -1; }
int rename(const char *a, const char *b) { return pf_rename(a, b) ? 0 : -1; }

/* what the engine prints goes to the log, line by line */
static char line[400];
static int in_line;
void print_bytes(const char *s, size_t n)
{
  for (; n; n--, s++) {
    if (*s == '\n' || in_line == sizeof line - 1) { line[in_line] = 0; if (in_line) pf_say(line); in_line = 0; if (*s == '\n') continue; }
    if ((unsigned char)*s >= 32) line[in_line++] = *s;
  }
}
static size_t print_some(FILE *f, const unsigned char *from, size_t n)
{
  print_bytes((char *)f->wbase, f->wpos - f->wbase); print_bytes((char *)from, n);
  f->wend = f->buf + f->buf_size; f->wpos = f->wbase = f->buf;
  return n;
}
static off_t no_seek(FILE *f, off_t a, int b) { (void)f; (void)a; (void)b; return -1; }
static int no_close(FILE *f) { (void)f; return 0; }
static unsigned char out_buf[UNGET + 256], err_buf[UNGET + 8];
FILE __stdout_FILE = { .buf = out_buf + UNGET, .buf_size = 256, .flags = F_PERM | F_NORD, .lbf = '\n', .write = print_some, .seek = no_seek, .close = no_close, .lock = -1 };
FILE __stderr_FILE = { .buf = err_buf + UNGET, .buf_size = 0, .flags = F_PERM | F_NORD, .lbf = -1, .write = print_some, .seek = no_seek, .close = no_close, .lock = -1 };
#undef stdin
#undef stdout
#undef stderr
FILE *const stdout = &__stdout_FILE, *const stderr = &__stderr_FILE;
FILE *const stdin = 0;
#include <sys/stat.h>
int stat(const char *restrict p, struct stat *restrict s) { int k = pf_kind(p); memset(s, 0, sizeof *s); s->st_mode = k == 2 ? S_IFDIR : S_IFREG; if (!k) the_errno = ENOENT; return k ? 0 : -1; }
int feclearexcept(int e) { (void)e; return 0; }
int fetestexcept(int e) { (void)e; return 0; }
void perror(const char *s) { printf("%s\n", s); }

/* setjmp: r4 to r11, sp, lr and the callee's half of the VFP registers */
__attribute__((naked)) int q2_setjmp(void *b) { __asm__("mov r12, r0\n stm r12!, {r4-r11}\n mov r2, sp\n str r2, [r12], #4\n str lr, [r12], #4\n vstm r12, {d8-d15}\n movs r0, #0\n bx lr\n"); }
__attribute__((naked, noreturn)) void q2_longjmp(void *b, int v)
{ __asm__("mov r12, r0\n movs r0, r1\n bne 1f\n movs r0, #1\n1: ldm r12!, {r4-r11}\n ldr r2, [r12], #4\n mov sp, r2\n ldr lr, [r12], #4\n vldm r12, {d8-d15}\n bx lr\n"); }
