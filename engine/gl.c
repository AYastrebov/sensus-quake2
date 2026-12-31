/* SPDX-License-Identifier: GPL-2.0-or-later
 * The renderer's window and OpenGL ES 3: instead of src/client/refresh/gl3/gl3_sdl.c. The context is Qt's; the engine's screen is a framebuffer of ours. */
#include "../third_party/yquake2/src/client/refresh/gl3/header/local.h"
#include "plat.h"
qboolean IsHighDPIaware = false;
static PFNGLBINDFRAMEBUFFERPROC bind;
static void bind_picture(GLenum where, GLuint id) { bind(where, id ? id : pf_picture()); }
/* the engine drops the window's depth at the end of a frame, by names that a framebuffer of ours does not know */
static void APIENTRY keep(GLenum t, GLsizei n, const GLenum *what) {}
void GL3_SwapWindow(void) {}
qboolean GL3_IsVsyncActive(void) { return true; }
void GL3_SetVsync(void) {}
int GL3_PrepareForWindow(void) { gl3config.stencil = true; return 0; }
int GL3_InitContext(void *win)
{
	/* a restart: elsewhere the renderer is then loaded anew, with all its variables empty; here they stay, with what the old objects were called */
	int mode = gl3state.prev_mode;
	memset(&gl3state, 0, sizeof gl3state);
	gl3state.prev_mode = mode;
	if (!gladLoadGLES2Loader((GLADloadproc)pf_gl) || GLVersion.major < 3) { Com_Printf("OpenGL ES 3 is not here: %d.%d\n", GLVersion.major, GLVersion.minor); return false; }
	pf_gl_float("glClearColor", (void **)&glad_glClearColor);
	pf_gl_float("glPolygonOffset", (void **)&glad_glPolygonOffset);
	pf_gl_float("glUniform1f", (void **)&glad_glUniform1f);
	pf_gl_float("glUniform4f", (void **)&glad_glUniform4f);
	pf_gl_float("glDepthRangef", (void **)&glad_glDepthRangef);
	bind = glad_glBindFramebuffer;
	glad_glBindFramebuffer = bind_picture;
	glad_glInvalidateFramebuffer = keep;
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	gl3config.debug_output = false;
	gl3config.anisotropic = GLAD_GL_EXT_texture_filter_anisotropic != 0;
	gl3config.major_version = GLVersion.major;
	gl3config.minor_version = GLVersion.minor;
	return true;
}
void GL3_GetDrawableSize(int *w, int *h) { pf_picture_size(w, h); }
void GL3_ShutdownContext(void) {}
int GL3_GetSDLVersion(void) { return 2; }
/* another size without a restart: each frame asks for vid anew */
void ref_resize(int w, int h) { vid.width = w; vid.height = h; }
