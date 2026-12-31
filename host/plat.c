/* SPDX-License-Identifier: GPL-2.0-or-later
 * The unit's side of engine/plat.h: files, memory, time, the log. */
#include "tile.h"
#include "log.h"
#include "../engine/plat.h"

static HANDLE core(void) { static HANDLE d; if (!d) d = LoadLibraryW(L"coredll.dll"); return d; }
static void wide(const char *s, wchar_t *w) { int i = 0; for (; s[i] && i < 298; i++) w[i] = s[i] == '/' ? L'\\' : (BYTE)s[i]; while (i > 1 && w[i - 1] == L'\\') i--; w[i] = 0; }
static void narrow(const wchar_t *w, char *s, int n) { int i = 0; for (; w[i] && i < n - 1; i++) s[i] = w[i] == L'\\' ? '/' : w[i] < 128 ? (char)w[i] : '?'; s[i] = 0; }

void *pf_open(const char *path, int how)
{
  wchar_t w[300];
  wide(path, w);
  HANDLE h = CreateFileW(w, how == PF_READ ? GENERIC_READ : how == PF_UPDATE ? GENERIC_READ | GENERIC_WRITE : GENERIC_WRITE, FILE_SHARE_READ, 0,
                         how == PF_WRITE ? CREATE_ALWAYS : how == PF_APPEND ? OPEN_ALWAYS : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
  if (h == INVALID_HANDLE_VALUE) { if (how != PF_READ) ihu_log(L"[q2] cannot write: error %u", GetLastError()); return 0; }
  if (how == PF_APPEND) SetFilePointer(h, 0, 0, FILE_END);
  return h;
}
int pf_read(void *f, void *to, int n) { DWORD got = 0; return ReadFile(f, to, (DWORD)n, &got, 0) ? (int)got : -1; }
int pf_write(void *f, const void *from, int n) { DWORD put = 0; return WriteFile(f, from, (DWORD)n, &put, 0) ? (int)put : -1; }
long long pf_seek(void *f, long long at, int from) { LONG hi = (LONG)(at >> 32); DWORD lo; SetLastError(0); lo = SetFilePointer(f, (LONG)at, &hi, (DWORD)from); return lo == 0xFFFFFFFFu && GetLastError() ? -1 : (long long)hi << 32 | lo; }
void pf_close(void *f) { CloseHandle(f); }
int pf_kind(const char *p) { wchar_t w[300]; wide(p, w); DWORD a = GetFileAttributesW(w); return a == INVALID_FILE_ATTRIBUTES ? 0 : a & 16 ? 2 : 1; }
int pf_mkdir(const char *p) { wchar_t w[300]; wide(p, w); return CreateDirectoryW(w, 0); }
int pf_remove(const char *p) { wchar_t w[300]; wide(p, w); return DeleteFileW(w); }
int pf_rename(const char *a, const char *b)
{
  static BOOL (*move)(const wchar_t *, const wchar_t *);
  wchar_t v[300], w[300];
  if (!move) *(void **)&move = GetProcAddressW(core(), L"MoveFileW");
  wide(a, v); wide(b, w);
  DeleteFileW(w);
  return move && move(v, w);
}
static HANDLE finding = INVALID_HANDLE_VALUE;
int pf_find(const char *pattern, char *name, int n)
{
  wchar_t w[300]; WIN32_FIND_DATAW fd;
  pf_find_end();
  wide(pattern, w);
  if ((finding = FindFirstFileW(w, &fd)) == INVALID_HANDLE_VALUE) return 0;
  narrow(fd.cFileName, name, n);
  return 1;
}
int pf_find_next(char *name, int n) { WIN32_FIND_DATAW fd; if (finding == INVALID_HANDLE_VALUE || !FindNextFileW(finding, &fd)) return 0; narrow(fd.cFileName, name, n); return 1; }
void pf_find_end(void) { if (finding != INVALID_HANDLE_VALUE) FindClose(finding); finding = INVALID_HANDLE_VALUE; }

void *pf_alloc(unsigned n) { return ihu_alloc(n); }
void pf_free(void *p) { ihu_free(p); }

long long pf_us(void)
{
  static BOOL (*count)(long long *);
  static long long rate;
  long long t;
  if (!rate) {
    BOOL (*frequency)(long long *);
    *(void **)&frequency = GetProcAddressW(core(), L"QueryPerformanceFrequency");
    *(void **)&count = GetProcAddressW(core(), L"QueryPerformanceCounter");
    if (!frequency || !count || !frequency(&rate) || rate <= 0) { rate = -1; }
    ihu_log(L"[q2] clock: %d a second", (int)rate);
  }
  if (rate < 0) return (long long)GetTickCount() * 1000;
  count(&t);
  return t / rate * 1000000 + t % rate * 1000000 / rate;
}
long long pf_date(void)
{
  static void (*now)(WORD *); static BOOL (*file_time)(const WORD *, unsigned long long *);
  WORD st[8]; unsigned long long ft = 0;
  if (!now) { *(void **)&now = GetProcAddressW(core(), L"GetSystemTime"); *(void **)&file_time = GetProcAddressW(core(), L"SystemTimeToFileTime"); }
  if (!now || !file_time) return 0;
  now(st); file_time(st, &ft);
  return (long long)(ft / 10000000) - 11644473600ll;
}
void pf_sleep(int ms) { Sleep((DWORD)ms); }
void pf_say(const char *s) { static wchar_t w[402]; int i = 0; for (; s[i] && i < 400; i++) w[i] = (BYTE)s[i]; w[i] = 0; ihu_log(L"[q2] %s", w); }

static char app[300], own[300];
const char *pf_app(void) { if (!*app) narrow(tile_dir(), app, sizeof app); return app; }
const char *pf_base(void) { if (!*own) { narrow(tile_base(), own, sizeof own); int n = (int)strlen(own); memcpy(own + n, "data", 5); } return own; }
