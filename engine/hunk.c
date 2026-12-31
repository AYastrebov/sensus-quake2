/* SPDX-License-Identifier: GPL-2.0-or-later
 * One piece of memory for a model. The engine asks for as much as it has counted. */
#include "../third_party/yquake2/src/common/header/common.h"
#include <stdlib.h>
static byte *base;
static int used, most;
void *Hunk_Begin(int n) { most = n + 32; used = 0; base = calloc(1, most); if (!base) Sys_Error("no memory for a model of %d bytes", n); return base; }
void *Hunk_Alloc(int n) { byte *p = base + used; n = (n + 31) & ~31; if (used + n > most) Sys_Error("a model is larger than counted: %d of %d", used + n, most); used += n; return p; }
int Hunk_End(void) { return used; }
void Hunk_Free(void *p) { free(p); }
