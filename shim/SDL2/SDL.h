/* SPDX-License-Identifier: GPL-2.0-or-later
 * Not SDL: the few names of it that src/client/sound/sdl.c uses, over host/sound. */
#pragma once
#include <stdint.h>
#include "../../engine/plat.h"
typedef uint8_t Uint8;
typedef struct { int freq; unsigned short format; Uint8 channels; unsigned short samples; void (*callback)(void *, Uint8 *, int); void *userdata; } SDL_AudioSpec;
enum { SDL_INIT_AUDIO = 16, AUDIO_S16SYS = 0x8010, AUDIO_U8 = 8 };
#define SDL_WasInit(x) 0
#define SDL_Init(x) 0
#define SDL_QuitSubSystem(x) ((void)0)
#define SDL_GetError() "no sound"
#define SDL_GetCurrentAudioDriver() "the unit"
#define SDL_OpenAudio(want, got) (pf_sound((want)->freq, (want)->callback) ? 0 : -1)
#define SDL_PauseAudio(p) pf_sound_run(!(p))
#define SDL_CloseAudio() pf_sound_run(0)
#define SDL_LockAudio() pf_lock()
#define SDL_UnlockAudio() pf_unlock()
