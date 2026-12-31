/* SPDX-License-Identifier: GPL-2.0-or-later
 * The touch controls of the page and the pad: instead of src/client/input/sdl*.c */
#include "../third_party/yquake2/src/client/header/client.h"
#include "../third_party/yquake2/src/client/header/keyboard.h"
#include "../third_party/yquake2/src/client/input/header/input.h"
#include "plat.h"
qboolean joy_altselector_pressed = false, japanese_confirm = false, show_gyro = false, show_haptic = false;
cvar_t *freelook, *joy_layout, *sensitivity, *exponential_speedup, *m_filter;
cvar_t *lookstrafe, *gyro_mode, *m_pitch;
qboolean show_gamepad = false;
gamepad_labels_t joy_current_lbls = LBL_XBOX;
int sys_frame_time;
void StartCalibration(void) {}
qboolean IsCalibrationZero(void) { return true; }
void Haptic_Feedback(const char *n, int a, int b, int c, int d, int e, int f, int g, int h, float i) {}
void Controller_Rumble(const char *n, vec3_t s, qboolean p, unsigned d, unsigned short v) {}
static cvar_t *turn_speed, *look_speed, *windowed_mouse;
static PfInput in;
static unsigned before;
/* in the game the bindings of default.cfg, in a menu its keys */
static const short game_key[PK_COUNT] = { [PK_FIRE] = K_MOUSE1, [PK_JUMP] = K_SPACE, [PK_DUCK] = 'c', [PK_USE] = K_ENTER, [PK_NEXT] = '/', [PK_PREV] = 0, [PK_MENU] = K_ESCAPE,
	[PK_UP] = '[', [PK_DOWN] = ']', [PK_LEFT] = '[', [PK_RIGHT] = ']', [PK_OK] = K_SPACE, [PK_BACK] = 'c', [PK_INVENTORY] = K_TAB };
static const short menu_key[PK_COUNT] = { [PK_FIRE] = K_ENTER, [PK_JUMP] = K_ENTER, [PK_DUCK] = K_ESCAPE, [PK_USE] = K_ENTER, [PK_MENU] = K_ESCAPE,
	[PK_UP] = K_UPARROW, [PK_DOWN] = K_DOWNARROW, [PK_LEFT] = K_LEFTARROW, [PK_RIGHT] = K_RIGHTARROW, [PK_OK] = K_ENTER, [PK_BACK] = K_ESCAPE };
static short down_as[PK_COUNT];

void IN_Update(void)
{
	PfInput now;
	pf_input(&now);
	sys_frame_time = Sys_Milliseconds();
	in.walk = now.walk; in.side = now.side; in.turn = now.turn; in.look = now.look;
	in.turned += now.turned; in.looked += now.looked;
	/* a stick moves in a menu too */
	if (cls.key_dest == key_menu) {
		if (now.walk > .6f) now.keys |= 1u << PK_UP;
		if (now.walk < -.6f) now.keys |= 1u << PK_DOWN;
		if (now.side < -.6f) now.keys |= 1u << PK_LEFT;
		if (now.side > .6f) now.keys |= 1u << PK_RIGHT;
	}
	unsigned changed = now.keys ^ before;
	before = now.keys;
	for (int i = 0; i < PK_COUNT; i++) {
		if (!(changed >> i & 1)) continue;
		if (now.keys >> i & 1) {
			down_as[i] = cls.key_dest == key_game && !cl.attractloop ? game_key[i] : menu_key[i];
			if (cls.key_dest == key_game && cl.attractloop) down_as[i] = K_ESCAPE;      /* a demo runs: any key opens the menu */
			if (down_as[i]) Key_Event(down_as[i], true, true);
		} else if (down_as[i]) { Key_Event(down_as[i], false, true); down_as[i] = 0; }
	}
}
void IN_Move(usercmd_t *cmd)
{
	cmd->forwardmove += in.walk * cl_forwardspeed->value * 2;
	cmd->sidemove += in.side * cl_sidespeed->value * 2;
	cl.viewangles[YAW] -= in.turned + in.turn * turn_speed->value * cls.rframetime;
	cl.viewangles[PITCH] += in.looked - in.look * look_speed->value * cls.rframetime;
	in.turned = in.looked = 0;
}
void IN_Init(void)
{
	freelook = Cvar_Get("freelook", "1", CVAR_ARCHIVE);
	joy_layout = Cvar_Get("joy_layout", "0", CVAR_ARCHIVE);
	sensitivity = Cvar_Get("sensitivity", "3", CVAR_ARCHIVE);
	exponential_speedup = Cvar_Get("exponential_speedup", "0", CVAR_ARCHIVE);
	m_filter = Cvar_Get("m_filter", "0", CVAR_ARCHIVE);
	windowed_mouse = Cvar_Get("windowed_mouse", "1", CVAR_USERINFO | CVAR_ARCHIVE);
	lookstrafe = Cvar_Get("lookstrafe", "0", CVAR_ARCHIVE);
	gyro_mode = Cvar_Get("gyro_mode", "0", CVAR_ARCHIVE);
	m_pitch = Cvar_Get("m_pitch", "0.022", CVAR_ARCHIVE);
	turn_speed = Cvar_Get("ihu_turn", "180", CVAR_ARCHIVE);
	look_speed = Cvar_Get("ihu_look", "110", CVAR_ARCHIVE);
}
void IN_Shutdown(void) {}
void In_FlushQueue(void) { Key_MarkAllUp(); before = 0; memset(down_as, 0, sizeof down_as); }
void IN_GetClipboardText(char *o, size_t n) { if (n) *o = 0; }
int IN_SetClipboardText(const char *s) { return -1; }
qboolean IN_NumpadIsOn(void) { return false; }
void IN_ApplyJoyPreset(void) {}
qboolean IN_MatchJoyPreset(void) { return true; }
