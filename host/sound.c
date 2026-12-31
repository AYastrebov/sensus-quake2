/* SPDX-License-Identifier: GPL-2.0-or-later
 * The game's sound: a thread asks the engine's mixer for the next piece and gives it to the car's music output (kit: host/car.h). */
#include "car.h"
#include "../engine/plat.h"
enum { AHEAD = 3 };                                       /* buffers of 46 ms that wait: less is sooner heard, more is safer */
static void (*fill)(void *, unsigned char *, int);
static HANDLE lock;
static int rate;
static volatile int running, held;
static DWORD sound_thread(void *u)
{
  static short piece[SOUND_FRAMES * 2];
  int open = 0, playing;
  (void)u;
  for (;;) {
    if (!running || held || !tile_shown()) { if (open) { sound_idle(); open = 0; } Sleep(50); continue; }
    if (!open && (open = sound_open(rate) == 1) == 0) { Sleep(1000); sound_ask(); continue; }
    if (sound_waiting(&playing) >= AHEAD) { Sleep(5); continue; }
    pf_lock(); fill(0, (unsigned char *)piece, sizeof piece); pf_unlock();
    if (!sound_put(piece, 0)) { sound_close(); open = 0; Sleep(500); }
  }
  return 0;
}
int pf_sound(int hz, void (*f)(void *, unsigned char *, int))
{
  rate = hz; fill = f;
  if (lock) return 1;
  lock = CreateMutexW(0, FALSE, 0);
  return host_thread(sound_thread, 0);
}
void pf_sound_run(int on) { running = on; }
void pf_sound_hold(int on) { held = on; }               /* the game waits: the car gets its output back */
void pf_lock(void) { if (lock) WaitForSingleObject(lock, 0xFFFFFFFFu); }
void pf_unlock(void) { if (lock) ReleaseMutex(lock); }
