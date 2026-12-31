/* SPDX-License-Identifier: GPL-2.0-or-later
 * Does the car drive? The way of our NES Player and Slint Showcase. A listener is a pointer to a table of functions, a destructor first. The calls may
 * come on any thread. What the other entries bring is not logged: some of it may be private. */
#include "tile.h"
#include "log.h"
#include "car.h"

static volatile int told = -1;
static void other(void *self) { (void)self; }
static void drive(void *self, int level, int restricted) { (void)self; (void)level; __atomic_store_n(&told, (restricted & 0xff) != 0, __ATOMIC_SEQ_CST); }
#define O (void *)other
static void *const table[24] = { O, O, (void *)drive, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O, O };
static const struct { void *const *table; } listener = { table };
static void *(*instance)(void);
static int (*on)(void *, const void *), (*off)(void *, const void *);
static int state;                                        /* 0 not asked, 1 listens, 2 cannot */

void drive_listen(void)
{
  if (state) return;
  state = 2;
  if (!unit_car_calls()) { ihu_log(L"[car] not a unit of the 3.2's kind: it is not asked whether it drives"); return; }
  if (!may_ask(L"asking-driving")) return;
  HANDLE m = LoadLibraryW(L"QtVictoriaIF.dll");
  if (!m) ihu_log(L"[car] QtVictoriaIF.dll: error %u", GetLastError());
  else {
    *(void **)&instance = (void *)GetProcAddressW(m, L"?GetInstance@QVICIFHUInfo@@SAPAV1@XZ");
    *(void **)&on = (void *)GetProcAddressW(m, L"?AddEventCallback@QVICIFHUInfo@@QAA_NPBVAbstractQVICIFHUInfoCallBack@@@Z");
    *(void **)&off = (void *)GetProcAddressW(m, L"?DeleteEventCallback@QVICIFHUInfo@@QAA_NPBVAbstractQVICIFHUInfoCallBack@@@Z");
    void *o = instance && on && off ? instance() : 0;
    int ok = o ? on(o, &listener) & 0xff : 0;            /* a C++ bool is the low byte only */
    if (ok) state = 1;
    ihu_log(L"[car] listens for driving: %d", ok);
  }
  asked_well(L"asking-driving");
}
void drive_unlisten(void)
{
  void *o = state == 1 ? instance() : 0;
  if (o) ihu_log(L"[car] listens no more: %d", off(o, &listener) & 0xff);
  state = 2;
}
int drive_told(void) { return __atomic_load_n(&told, __ATOMIC_SEQ_CST); }   /* -1 nothing yet, 0 stands, 1 drives */
/* The unit ends the app in good order and opens it again (RequestQtAppRestartEvent). Only when a person asks for it. Ending the
 * program ourselves leaves its last picture on the screen (seen in an emulation of the unit) */
void ask_restart(void)
{
  HANDLE m = LoadLibraryW(L"QtVictoriaIF.dll");
  void *(*get)(void) = 0; int (*again)(void *) = 0;
  if (m) {
    *(void **)&get = (void *)GetProcAddressW(m, L"?GetInstance@QVICIFHUInfo@@SAPAV1@XZ");
    *(void **)&again = (void *)GetProcAddressW(m, L"?RequestRestartQtApplication@QVICIFHUInfo@@QBA_NXZ");
  }
  if (!get || !again || !unit_car_calls() || !may_ask(L"asking-restart")) { ihu_log(L"[car] cannot be asked to open the app again"); return; }
  void *o = get();
  int r = o ? again(o) & 0xff : 0;
  asked_well(L"asking-restart");
  ihu_log(L"[car] asked to open the app again: %d", r);
}
