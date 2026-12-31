/* SPDX-License-Identifier: GPL-2.0-or-later
 * The engine's system: instead of src/backends and src/client/vid/glimp_sdl*.c. The renderer and the game are in the same program. */
#include <setjmp.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "../third_party/yquake2/src/common/header/common.h"
#include "../third_party/yquake2/src/common/header/glob.h"
#include "../third_party/yquake2/src/client/header/client.h"
#include "../third_party/yquake2/src/client/header/keyboard.h"
#include "../third_party/yquake2/src/client/vid/header/ref.h"
#include "plat.h"

extern char datadir[];
void Qcommon_Init(int, char **);
void Qcommon_Step(int us);
static jmp_buf out;
static char why[300];
static int running;

/* ---- the end: nothing here can leave the program, the page says what happened ---- */
YQ2_ATTR_NORETURN void Sys_Error(const char *f, ...)
{
	va_list a;
	va_start(a, f); vsnprintf(why, sizeof why, f, a); va_end(a);
	pf_say("ENDED:"); pf_say(why);
	pf_sound_run(0);
	longjmp(out, 1);
}
YQ2_ATTR_NORETURN void Sys_Quit(void)
{
	Q_strlcpy(why, "Quake II has ended.", sizeof why);
	pf_say(why); pf_sound_run(0);
	longjmp(out, 1);
}
const char *q2_why(void) { return why; }
int q2_start(int argc, char **argv)
{
	if (setjmp(out)) return running = 0;
	is_portable = false;
	for (int i = 1; i + 1 < argc; i++) if (!strcmp(argv[i], "-datadir")) Q_strlcpy(datadir, argv[i + 1], MAX_OSPATH);
	Qcommon_Init(argc, argv);
	return running = 1;
}
int q2_frame(int us)
{
	if (!running) return 0;
	if (setjmp(out)) return running = 0;
	Qcommon_Step(us);
	return 1;
}
void q2_resize(int fov) 
{
	extern void ref_resize(int, int);
	if (!running) return;
	pf_picture_size(&viddef.width, &viddef.height);
	ref_resize(viddef.width, viddef.height);
	Cvar_SetValue("fov", fov);
}
int q2_playing(void) { return running && cls.state == ca_active && cls.key_dest == key_game && !cl.attractloop; }

void Sys_Init(void) {}
char *Sys_ConsoleInput(void) { return NULL; }
void print_bytes(const char *, size_t);
void Sys_ConsoleOutput(char *s) { print_bytes(s, strlen(s)); }
void Sys_RedirectStdout(void) {}
void Sys_SetHighDPIMode(void) {}
void Sys_SetupFPU(void) {}
long long Sys_Microseconds(void) { static long long base; if (!base) base = pf_us() - 1001; return pf_us() - base; }
int Sys_Milliseconds(void) { return (int)(Sys_Microseconds() / 1000); }
void Sys_Nanosleep(int ns) { if (ns >= 1000000) pf_sleep(ns / 1000000); }

/* ---- files ---- */
static char find_dir[MAX_OSPATH], find_path[MAX_OSPATH], find_glob[MAX_OSPATH];
static char *found(int more, char *name, size_t n)
{
	for (; more; more = pf_find_next(name, n))
		if (strcmp(name, ".") && strcmp(name, "..") && (!*find_glob || glob_match(find_glob, name))) {
			Com_sprintf(find_path, sizeof find_path, "%s/%s", find_dir, name);
			return find_path;
		}
	return NULL;
}
char *Sys_FindFirst(const char *path, unsigned must, unsigned can)
{
	char all[MAX_OSPATH], name[MAX_OSPATH], *p;
	Q_strlcpy(find_dir, path, sizeof find_dir);
	strcpy(find_glob, "*");
	if ((p = strrchr(find_dir, '/'))) { *p = 0; Q_strlcpy(find_glob, p + 1, sizeof find_glob); }
	if (!strcmp(find_glob, "*.*")) strcpy(find_glob, "*");
	Com_sprintf(all, sizeof all, "%s/*", find_dir);
	return found(pf_find(all, name, sizeof name), name, sizeof name);
}
char *Sys_FindNext(unsigned must, unsigned can) { char name[MAX_OSPATH]; return found(pf_find_next(name, sizeof name), name, sizeof name); }
void Sys_FindClose(void) { pf_find_end(); }
void Sys_Mkdir(const char *p) { if (pf_kind(p) != 2 && !pf_mkdir(p)) Com_Printf("no folder %s\n", p); }
qboolean Sys_IsDir(const char *p) { return pf_kind(p) == 2; }
static int is_renderer(const char *p) { return strstr(p, "ref_gles3.") != NULL; }
qboolean Sys_IsFile(const char *p) { return is_renderer(p) || pf_kind(p) == 1; }
char *Sys_GetHomeDir(void) { return (char *)pf_base(); }
const char *Sys_GetBinaryDir(void) { return pf_app(); }
void Sys_Remove(const char *p) { pf_remove(p); }
int Sys_Rename(const char *a, const char *b) { return pf_rename(a, b) ? 0 : -1; }
void Sys_RemoveDir(const char *p) { (void)p; }
void Sys_GetWorkDir(char *b, size_t n) { Q_strlcpy(b, pf_base(), n); }
qboolean Sys_SetWorkDir(char *p) { (void)p; return true; }
qboolean Sys_Realpath(const char *in, char *o, size_t n) { if (pf_kind(in) != 2) { Com_Printf("no folder %s\n", in); return false; } Q_strlcpy(o, in, n); return true; }

/* ---- the two libraries that are none ---- */
extern refexport_t ref_GetRefAPI(refimport_t);
void *Sys_LoadLibrary(const char *path, const char *sym, void **h) { *h = is_renderer(path) ? why : NULL; return is_renderer(path) ? (void *)ref_GetRefAPI : NULL; }
void *Sys_GetProcAddress(void *h, const char *sym) { return NULL; }
void Sys_FreeLibrary(void *h) {}
extern void *game_GetGameAPI(void *);
void *Sys_GetGameAPI(void *parms) { return game_GetGameAPI(parms); }
void Sys_UnloadGame(void) {}

/* ---- the window: the picture that host/ gives ---- */
qboolean GLimp_Init(void) { return true; }
void GLimp_Shutdown(void) {}
qboolean GLimp_InitGraphics(int full, int *w, int *h)
{
	pf_picture_size(w, h);
	re.PrepareForWindow();
	if (!re.InitContext(why)) return false;
	viddef.width = *w; viddef.height = *h;
	return true;
}
void GLimp_ShutdownGraphics(void) {}
void GLimp_GrabInput(qboolean g) {}
float GLimp_GetRefreshRate(void) { return 60; }
qboolean GLimp_GetDesktopMode(int *w, int *h) { pf_picture_size(w, h); return true; }
static const char *screens[] = { "the unit", NULL };
const char **GLimp_GetDisplayIndices(void) { return screens; }
int GLimp_GetNumVideoDisplays(void) { return 1; }
int GLimp_GetWindowDisplayIndex(void) { return 0; }
int GLimp_GetFrameworkVersion(void) { return 2; }

/* ---- the network: only the game's own talk with itself ---- */
#define LOOPS 4
typedef struct { struct { byte data[MAX_MSGLEN]; int n; } msg[LOOPS]; int get, send; } loop_t;
static loop_t loops[2];
netadr_t net_local_adr;
void NET_Init(void) {}
void NET_Shutdown(void) {}
void NET_Config(qboolean multi) {}
void NET_Sleep(int ms) {}
qboolean NET_CompareAdr(netadr_t a, netadr_t b) { return a.type == b.type; }
qboolean NET_CompareBaseAdr(netadr_t a, netadr_t b) { return a.type == b.type; }
qboolean NET_IsLocalAddress(netadr_t a) { return a.type == NA_LOOPBACK; }
char *NET_AdrToString(netadr_t a) { return "loopback"; }
qboolean NET_StringToAdr(const char *s, netadr_t *a) { memset(a, 0, sizeof *a); a->type = NA_LOOPBACK; return !strcmp(s, "localhost"); }
qboolean NET_GetPacket(netsrc_t sock, netadr_t *from, sizebuf_t *m)
{
	loop_t *l = &loops[sock];
	if (l->send - l->get > LOOPS) l->get = l->send - LOOPS;
	if (l->get >= l->send) return false;
	int i = l->get++ & (LOOPS - 1);
	memcpy(m->data, l->msg[i].data, l->msg[i].n);
	m->cursize = l->msg[i].n;
	*from = net_local_adr;
	return true;
}
void NET_SendPacket(netsrc_t sock, int n, void *data, netadr_t to)
{
	if (to.type != NA_LOOPBACK) return;
	loop_t *l = &loops[sock ^ 1];
	int i = l->send++ & (LOOPS - 1);
	memcpy(l->msg[i].data, data, n);
	l->msg[i].n = n;
}
