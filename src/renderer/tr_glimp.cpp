// The legacy renderer's part of bringing OpenGL up and down: it asks the platform layer
// for a window with an OpenGL context in the mode its cvars say, binds the qgl functions
// to the context and fills in glConfig (docs/decisions/0027-renderer-boundary.md).
// Without a window, the qgl functions do nothing (docs/design.md, section 4.5).

#include "tr_local.h"

#include "../qcommon/qcommon.h"
#include "../sys/sys_gl.h"
#include "../sys/sys_public.h"

#include <cstring>

namespace {

// The mode that is used when r_mode does not name one: 640 by 480.
constexpr int fallbackMode = 3;

/*
===============
NullWindow_Init

Describes an OpenGL 1.1 without extensions and with a 640 by 480 window, so the
renderer takes its simplest paths.
===============
*/
void NullWindow_Init() {
	QGL_BindNothing();

	glConfig.renderer_string = "none";
	glConfig.vendor_string = "none";
	glConfig.version_string = "1.1";
	glConfig.extensions_string = "";

	glConfig.maxTextureSize = 2048;
	glConfig.maxActiveTextures = 1;
	glConfig.maxTextureFilterAnisotropy = 0;

	glConfig.colorBits = 32;
	glConfig.depthBits = 24;
	glConfig.stencilBits = 8;

	glConfig.deviceSupportsGamma = qfalse;
	glConfig.textureCompression = TC_NONE;
	glConfig.textureEnvAddAvailable = qfalse;
	glConfig.textureFilterAnisotropicAvailable = qfalse;
	glConfig.clampToEdgeAvailable = qfalse;

	glConfig.vidWidth = 640;
	glConfig.vidHeight = 480;
	glConfig.displayFrequency = 60;
	glConfig.isFullscreen = qfalse;
	glConfig.stereoEnabled = qfalse;
}

} // namespace

/*
===============
GLimp_Init

Opens the window in the mode the r_ cvars ask for, binds the qgl functions to its
context and lets the renderer look at the driver.
===============
*/
void GLimp_Init(void) {
	if (Sys_Headless()) {
		NullWindow_Init();
		return;
	}

	sysGLWindowRequest_t request = {};
	if (!R_GetModeInfo(&request.width, &request.height, r_mode->integer)) {
		Com_Printf("...r_mode %d is not a mode, using %d\n", r_mode->integer, fallbackMode);
		R_GetModeInfo(&request.width, &request.height, fallbackMode);
	}
	request.fullscreen = r_fullscreen->integer != 0;
	request.depthBits = r_depthbits->integer;
	request.stencilBits = r_stencilbits->integer;

	const sysGLWindow_t window = Sys_GL_OpenWindow(request);

	if (!QGL_Bind()) {
		Sys_GL_CloseWindow();
		Com_Error(ERR_FATAL, "GLimp_Init() - the OpenGL context lacks functions of OpenGL 1.1\n");
	}

	glConfig.vidWidth = window.width;
	glConfig.vidHeight = window.height;
	glConfig.isFullscreen = request.fullscreen ? qtrue : qfalse;
	glConfig.stereoEnabled = qfalse;
	glConfig.colorBits = window.colorBits;
	glConfig.depthBits = window.depthBits;
	glConfig.stencilBits = window.stencilBits;
	glConfig.displayFrequency = window.displayFrequency;

	Com_Printf("...%d by %d pixels, %s, %d colour, %d depth and %d stencil bits\n",
	           glConfig.vidWidth, glConfig.vidHeight,
	           request.fullscreen ? "full screen" : "in a window", glConfig.colorBits,
	           glConfig.depthBits, glConfig.stencilBits);

	R_InitGLConfig();

	// GLimp_EndFrame sets the swap interval when the cvar has changed.
	r_swapInterval->modified = qtrue;
}

/*
===============
GLimp_Shutdown
===============
*/
void GLimp_Shutdown(void) {
	Sys_GL_CloseWindow();

	// Nothing may call into a context that is gone.
	QGL_BindNothing();

	memset(&glConfig, 0, sizeof(glConfig));
	memset(&glState, 0, sizeof(glState));
}

/*
===============
GLimp_EndFrame
===============
*/
void GLimp_EndFrame(void) {
	if (r_swapInterval->modified) {
		r_swapInterval->modified = qfalse;
		Sys_GL_SetSwapInterval(r_swapInterval->integer);
	}

	Sys_GL_SwapBuffers();
}

/*
===============
GLimp_GetProcAddress
===============
*/
glFunction_t GLimp_GetProcAddress(const char *name) {
	return Sys_GL_GetProcAddress(name);
}

/*
===============
GLimp_LogComment

The log of OpenGL calls that r_logFile turned on was part of the Windows binding of the
qgl functions; there is none.
===============
*/
void GLimp_LogComment(char *) {}
