// What the platform layer offers a renderer that draws with OpenGL: the OpenGL
// declarations, and a window with an OpenGL context. The renderer says what it wants;
// the platform layer reads none of the renderer's cvars or state
// (docs/decisions/0027-renderer-boundary.md).
//
// Where the OpenGL headers are, and what has to be included before them, differs from
// platform to platform. SDL3 ships a header that settles this, and SDL headers are
// included from this directory only (docs/decisions/0005-platform-layer-sdl3.md).

#ifndef SYS_GL_H
#define SYS_GL_H

#include <SDL3/SDL_opengl.h>

// The window a renderer asks for.
struct sysGLWindowRequest_t {
	// The size of a window on the desktop. A full-screen window takes the size of the
	// desktop instead of changing the mode of the display.
	int width;
	int height;
	bool fullscreen;

	// The depth buffer's bits, 24 if 0, and the stencil buffer's.
	int depthBits;
	int stencilBits;
};

// The window that was opened.
struct sysGLWindow_t {
	// The size in pixels, which is what is drawn to. It differs from the size asked for
	// on a full-screen window and on a display with a scale factor.
	int width;
	int height;

	int colorBits;
	int depthBits;
	int stencilBits;

	// The display's refresh rate in Hz, 0 if it is not known.
	int displayFrequency;
};

// Opens the window and creates an OpenGL context for it, which is current afterwards.
// No version and no profile are asked for, which gets the context that still has the
// fixed-function pipeline. Ends the engine with ERR_FATAL if there is no video system or
// the window or the context cannot be made.
sysGLWindow_t Sys_GL_OpenWindow(const sysGLWindowRequest_t &request);

// Destroys the context and closes the window, if there is one.
void Sys_GL_CloseWindow(void);

// Shows what has been drawn. Does nothing without a window.
void Sys_GL_SwapBuffers(void);

// Waits for that many vertical blanks at each swap; 0 does not wait. Does nothing without
// a window.
void Sys_GL_SetSwapInterval(int interval);

// A function of the current OpenGL context by name, or NULL if it has none or there is
// no window. The caller converts it to the function's real type.
typedef void (*sysGLFunction_t)(void);
sysGLFunction_t Sys_GL_GetProcAddress(const char *name);

#endif // SYS_GL_H
