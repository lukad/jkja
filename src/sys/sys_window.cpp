// The window and its OpenGL context, for a renderer that draws with OpenGL.

#include "sys_gl.h"
#include "sys_local.h"

#include <SDL3/SDL.h>

#include <cmath>

namespace {

SDL_Window *window;
SDL_GLContext context;

int Attribute(SDL_GLAttr attribute) {
	int value = 0;
	SDL_GL_GetAttribute(attribute, &value);
	return value;
}

// Where the window was on the desktop, its frame included: the top left corner, in the
// desktop's coordinates.
cvar_t *vid_xpos;
cvar_t *vid_ypos;

// Wayland does not let a program place its window, nor tell it where the window is; the
// positions SDL reports there stand for something else.
bool WindowSystemPlacesWindows() {
	const char *driver = SDL_GetCurrentVideoDriver();
	return !driver || SDL_strcmp(driver, "wayland") != 0;
}

/*
===============
PlaceWindow

Puts a window that is not full screen where vid_xpos and vid_ypos say, moved as far as
needed for it to be on the display, as the release did. The frame is counted where the
window system reports it.
===============
*/
void PlaceWindow() {
	if (!WindowSystemPlacesWindows()) {
		return;
	}

	int top = 0;
	int left = 0;
	int bottom = 0;
	int right = 0;
	SDL_GetWindowBordersSize(window, &top, &left, &bottom, &right);
	int width = 0;
	int height = 0;
	SDL_GetWindowSize(window, &width, &height);
	width += left + right;
	height += top + bottom;

	SDL_Point corner = {vid_xpos->integer, vid_ypos->integer};
	SDL_DisplayID display = SDL_GetDisplayForPoint(&corner);
	SDL_Rect bounds;
	if (!SDL_GetDisplayBounds(display ? display : SDL_GetPrimaryDisplay(), &bounds)) {
		return;
	}

	corner.x = SDL_max(corner.x, bounds.x);
	corner.y = SDL_max(corner.y, bounds.y);
	if (width < bounds.w && height < bounds.h) {
		corner.x = SDL_min(corner.x, bounds.x + bounds.w - width);
		corner.y = SDL_min(corner.y, bounds.y + bounds.h - height);
	}

	SDL_SetWindowPosition(window, corner.x + left, corner.y + top);
}

void DestroyWindow() {
	if (context) {
		SDL_GL_DestroyContext(context);
		context = nullptr;
	}
	if (window) {
		SDL_DestroyWindow(window);
		window = nullptr;
	}
}

} // namespace

SDL_Window *Sys_Window(void) {
	return window;
}

/*
===============
Sys_WindowMoved

The window system reports where the window is now, without its frame.
===============
*/
void Sys_WindowMoved(int x, int y) {
	if (!window || (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) ||
	    !WindowSystemPlacesWindows()) {
		return;
	}

	int top = 0;
	int left = 0;
	SDL_GetWindowBordersSize(window, &top, &left, NULL, NULL);
	Cvar_SetValue("vid_xpos", static_cast<float>(x - left));
	Cvar_SetValue("vid_ypos", static_cast<float>(y - top));
}

/*
===============
Sys_GL_OpenWindow

A window that is not full screen is placed where vid_xpos and vid_ypos say.
===============
*/
sysGLWindow_t Sys_GL_OpenWindow(const sysGLWindowRequest_t &request) {
	Com_Printf("Initializing OpenGL subsystem\n");

	vid_xpos = Cvar_Get("vid_xpos", "3", CVAR_ARCHIVE);
	vid_ypos = Cvar_Get("vid_ypos", "22", CVAR_ARCHIVE);

	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		Com_Error(ERR_FATAL,
		          "GLimp_Init() - no video system: %s\n"
		          "(+set sys_headless 1 runs without a window)\n",
		          SDL_GetError());
	}

	SDL_GL_ResetAttributes();
	SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
	SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, request.depthBits ? request.depthBits : 24);
	SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, request.stencilBits);
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY;
	if (request.fullscreen) {
		flags |= SDL_WINDOW_FULLSCREEN;
	}

	window = SDL_CreateWindow(sysWindowTitle, request.width, request.height, flags);
	if (!window) {
		Com_Error(ERR_FATAL, "GLimp_Init() - could not open a window: %s\n", SDL_GetError());
	}

	// The project's icon (docs/decisions/0026-project-icon.md). Where the window system
	// takes no icon from the window, nothing changes.
	if (SDL_Surface *icon =
	        SDL_CreateSurfaceFrom(sysIconSize, sysIconSize, SDL_PIXELFORMAT_RGBA32,
	                              const_cast<unsigned char *>(sysIconPixels), sysIconSize * 4)) {
		SDL_SetWindowIcon(window, icon);
		SDL_DestroySurface(icon);
	}

	context = SDL_GL_CreateContext(window);
	if (!context) {
		const char *reason = SDL_GetError();
		DestroyWindow();
		Com_Error(ERR_FATAL, "GLimp_Init() - could not create an OpenGL context: %s\n", reason);
	}

	// Some window systems apply the full-screen state only a moment after the window
	// exists, and until then the window still has the size it was asked for: wait for
	// them.
	if (!request.fullscreen) {
		PlaceWindow();
	}
	SDL_SyncWindow(window);

	sysGLWindow_t opened = {};
	SDL_GetWindowSizeInPixels(window, &opened.width, &opened.height);
	opened.colorBits = Attribute(SDL_GL_RED_SIZE) + Attribute(SDL_GL_GREEN_SIZE) +
	                   Attribute(SDL_GL_BLUE_SIZE) + Attribute(SDL_GL_ALPHA_SIZE);
	opened.depthBits = Attribute(SDL_GL_DEPTH_SIZE);
	opened.stencilBits = Attribute(SDL_GL_STENCIL_SIZE);

	const SDL_DisplayMode *displayMode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
	opened.displayFrequency =
	    displayMode ? static_cast<int>(std::lround(displayMode->refresh_rate)) : 0;

	// Typed characters are wanted from the start, by the console and the menus.
	SDL_StartTextInput(window);

	return opened;
}

/*
===============
Sys_GL_CloseWindow
===============
*/
void Sys_GL_CloseWindow(void) {
	if (window) {
		Com_Printf("Shutting down OpenGL subsystem\n");
		DestroyWindow();
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
	}
}

/*
===============
Sys_GL_SwapBuffers
===============
*/
void Sys_GL_SwapBuffers(void) {
	if (window) {
		SDL_GL_SwapWindow(window);
	}
}

/*
===============
Sys_GL_SetSwapInterval
===============
*/
void Sys_GL_SetSwapInterval(int interval) {
	if (window) {
		SDL_GL_SetSwapInterval(interval);
	}
}

/*
===============
Sys_GL_GetProcAddress
===============
*/
sysGLFunction_t Sys_GL_GetProcAddress(const char *name) {
	return window ? SDL_GL_GetProcAddress(name) : nullptr;
}
