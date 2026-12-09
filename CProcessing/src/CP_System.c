//---------------------------------------------------------
// file:	CProcessing.c
// author:	Justin Chambers
// brief:	Primary implementation of the CProcessing interface
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2019-2026 DigiPen Institute of Technology and CProcessing contributors
//---------------------------------------------------------

// nanosleep is POSIX, which a strict -std=c11 hides. (Only then: defining a
// feature macro on its own would turn off the other defaults.)
#if defined(__STRICT_ANSI__) && !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
	#define _POSIX_C_SOURCE 200809L
#endif

#include "cprocessing.h"
#include "Internal_System.h"
#include "Internal_Monitor.h"
#include "Internal_File.h"
#include "stb_image.h" // reading the icon (declarations only: nanovg.c has the code)
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#if !defined(_WIN32)
	#include <sched.h>  // sched_yield
	#include <time.h>   // nanosleep
	#include <unistd.h> // isatty
#endif

// Native window access (used only by CP_System_GetWindowHandle)
#if defined(_WIN32)
	#define GLFW_EXPOSE_NATIVE_WIN32
	#include "glfw3native.h"
#elif defined(__APPLE__)
	#define GLFW_EXPOSE_NATIVE_COCOA
	#include "glfw3native.h"
	#include <objc/message.h> // the Dock icon (see CP_SetDockIcon)
	#include <objc/runtime.h>
#elif defined(CP_HAS_X11)
	#define GLFW_EXPOSE_NATIVE_X11
	#include "glfw3native.h"
#endif

#define isRunning !glfwWindowShouldClose(_CORE.window)

// Internal information (everything not listed starts as zero/NULL)
static CP_Core _CORE = {
	.pixel_ratio = 1.0f,
	.window_posX = -1,
	.window_posY = -1
};
static bool _isInitialized = false;

static bool _deferredSizeChange = false;
static int _deferredWidth = 0;
static int _deferredHeight = 0;
static bool _deferredFullscreen = false;
// The size asked for with CP_System_FullscreenAdvanced (0 if none)
static int _deferredVirtualWidth = 0;
static int _deferredVirtualHeight = 0;

// Fullscreen at a chosen size: the window is fullscreen at the monitor's own
// size, but everything is drawn on a canvas of this many pixels (and
// CP_System_GetWindowWidth and the mouse use them too), and the canvas is
// stretched over the monitor, with black bars where its shape doesn't fit.
// 0 when the canvas is the size of the window (the usual case).
static int _virtualWidth = 0;
static int _virtualHeight = 0;

// Window settings that may be requested before the window exists; they are
// stored here and applied when CP_Initialize creates the window
static CP_CURSOR_MODE _cursorMode = CP_CURSOR_NORMAL;
static char _windowTitle[256] = "CProcessing Application";

static CP_FunctionPtr _preUpdateFunction = NULL;
static CP_FunctionPtr _postUpdateFunction = NULL;

//------------------------------------------------------------------------------
// Private Variables:
//------------------------------------------------------------------------------

// FrameRate Control
static double _frametimeTarget = 1.0 / 60.0; // seconds per frame, 0 for no limit
static double _frametime = 1.0 / 60.0;       // dt: the last frame's length, at most CP_MAX_DT
static double _frameStartScheduled = 0.0;    // when this frame was due to start (glfwGetTime)
static double _previousFrameEnd = 0.0;       // when the last frame ended, after its wait
static double _frameRateShown = 0.0;         // CP_System_GetFrameRate: frames per second, averaged
static double _frameRateSeconds = 0.0;       // the frames counted so far for the next average
static int _frameRateFrames = 0;

// The longest dt can be. A frame after a breakpoint, a window drag (Windows
// stops the program while a window is dragged) or a long load would
// otherwise be seconds long, and everything moved by speed * dt would jump
// through walls. Below 10 frames per second the game slows down instead.
#define CP_MAX_DT 0.1

// How the frame rate shown is averaged: over at least this many seconds, so a
// number drawn on the screen can be read
#define CP_FRAME_RATE_AVERAGE_SECONDS 0.5

// The limiter sleeps until this long before the frame is due, then waits out
// the rest without sleeping: a sleep can wake up late by about this much
#define CP_FRAME_SPIN_SECONDS 0.001

#if defined(_WIN32)
	#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
		#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
	#endif
// A high-resolution waitable timer (Windows 10 version 1803 and later) wakes
// within about half a millisecond. Sleep(1) usually sleeps a whole tick of
// the system timer, about 15.6 ms, unless the program changes the timer for
// everything with timeBeginPeriod. NULL if it couldn't be made.
static HANDLE _frameTimer = NULL;
#endif

// Window and display options that can be chosen before CP_Engine_Run, and
// are used when the window opens
static bool _vsync = false;
static bool _windowResizable = false;

// Frames since the start of the program
static unsigned int _frameCount;

// Once for each kind of error: GLFW's error codes are 0x00010001 and up
static void error_callback_glfw(int error, const char* desc)
{
	static uint32_t reported = 0;
	const uint32_t bit = 1u << ((unsigned)error & 31u);
	if (!(reported & bit))
	{
		reported |= bit;
		CP_Warn("the window system (GLFW) reported error 0x%X: %s", (unsigned)error, desc);
	}
}

// The program can't open its window, so it ends with nothing on the screen:
// from Visual Studio's debugger, a message box says why
static void CP_TellStartupFailed(const char* reason)
{
	CP_Warn("%s", reason);
	char text[512];
	snprintf(text, sizeof(text), "CProcessing: %s", reason);
	CP_Message_ShowIfDebugging("CProcessing couldn't start", text);
}

// Wayland does not let applications position their own windows (the
// compositor decides), and GLFW reports an error if asked to
static void CP_SetWindowPosIfSupported(GLFWwindow* window, int x, int y)
{
	if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND)
	{
		return;
	}
	glfwSetWindowPos(window, x, y);
}

// A monitor's rectangle in screen coordinates: its position and the size of
// its current video mode
static CP_ScreenRect CP_MonitorRect(GLFWmonitor* monitor)
{
	CP_ScreenRect rect = { 0, 0, 0, 0 };
	const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : NULL;
	if (mode)
	{
		glfwGetMonitorPos(monitor, &rect.x, &rect.y);
		rect.width = mode->width;
		rect.height = mode->height;
	}
	return rect;
}

// The monitor the window is on: the one it's fullscreen on, or else the one
// with the largest part of the window on it. Fullscreen, the display size and
// centering all use it. The primary monitor before the window exists, on
// Wayland (where a window can't find out its position), and when the window
// isn't on any monitor.
static GLFWmonitor* CP_WindowMonitor(void)
{
	GLFWmonitor* primary = glfwGetPrimaryMonitor();
	if (!_CORE.window)
	{
		return primary;
	}
	GLFWmonitor* fullscreenMonitor = glfwGetWindowMonitor(_CORE.window);
	if (fullscreenMonitor)
	{
		return fullscreenMonitor;
	}
	if (glfwGetPlatform() == GLFW_PLATFORM_WAYLAND)
	{
		return primary;
	}

	CP_ScreenRect window = { 0, 0, 0, 0 };
	glfwGetWindowPos(_CORE.window, &window.x, &window.y);
	glfwGetWindowSize(_CORE.window, &window.width, &window.height);

	int count = 0;
	GLFWmonitor** monitors = glfwGetMonitors(&count);
	CP_ScreenRect rects[16];
	count = count < 16 ? count : 16;
	for (int i = 0; i < count; ++i)
	{
		rects[i] = CP_MonitorRect(monitors[i]);
	}
	const int most = CP_Monitor_MostOfWindow(window, rects, count);
	return most >= 0 ? monitors[most] : primary;
}

// Store the size of a monitor's current video mode as the display size
static void CP_UpdateDisplaySize(GLFWmonitor* monitor)
{
	const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : NULL;
	if (mode)
	{
		_CORE.native_width = mode->width;
		_CORE.native_height = mode->height;
	}
}

// The position that centers the window, title bar and borders included, in
// the part of a monitor windows can use: on macOS below the menu bar and
// above the Dock, on Windows above the taskbar
static void CP_CenterWindowOn(GLFWmonitor* monitor, int width, int height, int* x, int* y)
{
	const CP_ScreenRect monitorRect = CP_MonitorRect(monitor);
	CP_ScreenRect workarea = { 0, 0, 0, 0 };
	if (monitor)
	{
		glfwGetMonitorWorkarea(monitor, &workarea.x, &workarea.y, &workarea.width, &workarea.height);
	}
	// Right after a video mode change, macOS can still report the work area
	// for the old mode, so only the part on the monitor counts
	CP_ScreenRect area = CP_Monitor_Overlap(workarea, monitorRect);
	if (area.width <= 0 || area.height <= 0)
	{
		area = monitorRect;
	}

	CP_ScreenFrame frame = { 0, 0, 0, 0 };
	if (_CORE.window)
	{
		glfwGetWindowFrameSize(_CORE.window, &frame.left, &frame.top, &frame.right, &frame.bottom);
	}
	CP_Monitor_Center(area, width, height, frame, x, y);
}

static void CP_UpdatePixelRatio(void)
{
	if (_CORE.window_width > 0 && _CORE.canvas_width > 0)
	{
		// Calculate pixel ratio for hi-dpi devices.
		_CORE.pixel_ratio = (float)_CORE.canvas_width / (float)_CORE.window_width;
	}
}

// Window and framebuffer sizes are tracked through callbacks because on X11,
// Wayland and macOS a resize/fullscreen request is applied asynchronously by
// the window system: reading the size straight after requesting it can still
// return the old values. Zero sizes (minimized windows) are ignored so the
// last real size and pixel ratio are kept.
static void CP_WindowSizeCallback(GLFWwindow* window, int width, int height)
{
	UNREFERENCED_PARAMETER(window);
	if (width <= 0 || height <= 0 || _virtualWidth > 0)
	{
		return;
	}
	_CORE.window_width = width;
	_CORE.window_height = height;
	CP_UpdatePixelRatio();
}

static void CP_FramebufferSizeCallback(GLFWwindow* window, int width, int height)
{
	UNREFERENCED_PARAMETER(window);
	if (width <= 0 || height <= 0 || _virtualWidth > 0)
	{
		return;
	}
	_CORE.canvas_width = width;
	_CORE.canvas_height = height;
	CP_UpdatePixelRatio();
	glViewport(0, 0, width, height);
}


//---------------------------------------------------------
// CANVAS:
//		CProcessing, like Processing, does not clear the screen between frames:
//		whatever was drawn stays until it is drawn over. Drawing goes into a
//		persistent offscreen framebuffer (the canvas) that is copied to a
//		normal double-buffered window at the end of the frame. Screenshots
//		read back from it.
//
//		(CProcessing used to draw straight into a single-buffered window on
//		Windows instead. Single-buffered windows are not available everywhere -
//		Wayland/EGL has none, and macOS core profile contexts are unreliable
//		with them - so a canvas is used on every platform for consistency.)
//
//		After the copy, the window's own framebuffer (0) stays bound through
//		the swap, and the canvas is bound again at the start of the next
//		frame: on macOS, a frame swapped while another framebuffer is bound is
//		never displayed, and the window stays black (SDL documents the same
//		for SDL_GL_SwapWindow).

typedef struct CP_Canvas
{
	GLuint framebuffer;  // 0 until the first CP_Canvas_Resize
	GLuint color;        // texture
	GLuint depthStencil; // NanoVG needs stencil while it draws
	int width;
	int height;
} CP_Canvas;

static CP_Canvas _canvas;
static bool _nvgFrameOpen = false; // between the frame's nvgBeginFrame and nvgEndFrame

static void CP_Canvas_DestroyGL(CP_Canvas* canvas)
{
	if (canvas->framebuffer)
	{
		glDeleteFramebuffers(1, &canvas->framebuffer);
		glDeleteTextures(1, &canvas->color);
	}
	if (canvas->depthStencil)
	{
		glDeleteRenderbuffers(1, &canvas->depthStencil);
	}
	canvas->framebuffer = canvas->color = canvas->depthStencil = 0;
	canvas->width = canvas->height = 0;
}

// A new canvas of this size, transparent
static bool CP_Canvas_CreateGL(CP_Canvas* canvas, int width, int height)
{
	GLuint color = 0, framebuffer = 0, depthStencil = 0;
	glGenRenderbuffers(1, &depthStencil);
	glBindRenderbuffer(GL_RENDERBUFFER, depthStencil);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
	glBindRenderbuffer(GL_RENDERBUFFER, 0);

	glGenTextures(1, &color);
	glBindTexture(GL_TEXTURE_2D, color);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);

	glGenFramebuffers(1, &framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthStencil);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
	{
		CP_WARN_ONCE("couldn't make a %d x %d drawing canvas: the graphics driver refused it.", width, height);
		glDeleteFramebuffers(1, &framebuffer);
		glDeleteTextures(1, &color);
		glDeleteRenderbuffers(1, &depthStencil);
		return false;
	}

	glDisable(GL_SCISSOR_TEST);
	glViewport(0, 0, width, height);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

	canvas->framebuffer = framebuffer;
	canvas->color = color;
	canvas->depthStencil = depthStencil;
	canvas->width = width;
	canvas->height = height;
	return true;
}

// Make drawing go to the canvas
static void CP_Canvas_Bind(void)
{
	if (_canvas.framebuffer)
	{
		glBindFramebuffer(GL_FRAMEBUFFER, _canvas.framebuffer);
		glViewport(0, 0, _canvas.width, _canvas.height);
	}
}

static void CP_Canvas_Destroy(void)
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	CP_Canvas_DestroyGL(&_canvas);
}

// Make the canvas the given size, keeping whatever was already drawn on it
// (anchored to the top-left corner, matching CProcessing's coordinate
// origin). The first call makes the first canvas.
static bool CP_Canvas_Resize(int width, int height)
{
	if (width <= 0 || height <= 0)
	{
		return false;
	}
	if (_canvas.framebuffer && width == _canvas.width && height == _canvas.height)
	{
		return true;
	}

	CP_Canvas fresh = { 0 };
	if (!CP_Canvas_CreateGL(&fresh, width, height))
	{
		return false; // the canvas it has stays in use
	}
	if (_canvas.framebuffer)
	{
		// carry the old drawing over to the new canvas
		const int copyWidth = width < _canvas.width ? width : _canvas.width;
		const int copyHeight = height < _canvas.height ? height : _canvas.height;
		glBindFramebuffer(GL_READ_FRAMEBUFFER, _canvas.framebuffer);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fresh.framebuffer);
		glDisable(GL_SCISSOR_TEST);
		glBlitFramebuffer(0, _canvas.height - copyHeight, copyWidth, _canvas.height,
			0, height - copyHeight, copyWidth, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		CP_Canvas_DestroyGL(&_canvas);
	}
	else
	{
		// The very first canvas: black, until something is drawn
		glBindFramebuffer(GL_FRAMEBUFFER, fresh.framebuffer);
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	}
	_canvas = fresh;
	CP_Canvas_Bind();
	return true;
}

// Copy the canvas to the window's back buffer (call before swapping), as a
// straight copy anchored to the top left. This leaves the window's
// framebuffer bound for the swap; CP_Canvas_Bind goes back to the canvas.
static void CP_Canvas_Present(void)
{
	int windowFbWidth = 0, windowFbHeight = 0;
	glfwGetFramebufferSize(_CORE.window, &windowFbWidth, &windowFbHeight);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, windowFbWidth, windowFbHeight);
	glDisable(GL_SCISSOR_TEST);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
	if (_canvas.framebuffer && _virtualWidth > 0)
	{
		// Fullscreen at a chosen size: stretch the canvas over the window as
		// far as it fits, black bars around it. At a whole number of times
		// its size, nearest keeps every pixel crisp; at any other size
		// linear blends them, so no row or column is thicker than the others.
		const CP_Letterbox box = CP_Monitor_Letterbox(windowFbWidth, windowFbHeight, _canvas.width, _canvas.height);
		const bool wholeNumber = CP_Monitor_LetterboxIsWholeNumber(box);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, _canvas.framebuffer);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		glBlitFramebuffer(0, 0, _canvas.width, _canvas.height,
			box.x, box.y, box.x + box.width, box.y + box.height,
			GL_COLOR_BUFFER_BIT, wholeNumber ? GL_NEAREST : GL_LINEAR);
	}
	else if (_canvas.framebuffer)
	{
		glBindFramebuffer(GL_READ_FRAMEBUFFER, _canvas.framebuffer);
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		glBlitFramebuffer(0, 0, _canvas.width, _canvas.height,
			0, windowFbHeight - _canvas.height, _canvas.width, windowFbHeight,
			GL_COLOR_BUFFER_BIT, GL_NEAREST);
	}
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

// For reading pixels (CP_Image_Screenshot): bind the canvas
void CP_Canvas_BindForReading(void)
{
	glBindFramebuffer(GL_FRAMEBUFFER, _canvas.framebuffer);
}

static bool _drawingIntoImage = false;
static GLuint _imageFramebuffer = 0;
static int _imageWidth = 0;
static int _imageHeight = 0;

void CP_Canvas_EndReading(void)
{
	if (_drawingIntoImage)
	{
		glBindFramebuffer(GL_FRAMEBUFFER, _imageFramebuffer);
		glViewport(0, 0, _imageWidth, _imageHeight);
		return;
	}
	CP_Canvas_Bind();
}

void CP_Canvas_ResumeFrame(void)
{
	if (_drawingIntoImage)
	{
		nvgBeginFrame(_CORE.nvg, (float)_imageWidth, (float)_imageHeight, 1.0f);
	}
	else
	{
		nvgBeginFrame(_CORE.nvg, (float)_CORE.window_width, (float)_CORE.window_height, _CORE.pixel_ratio);
	}
}

// Drawing into an image: finish what was drawn so far, and draw into the
// image's framebuffer, one image pixel to one unit, until CP_Canvas_EndImage
void CP_Canvas_BeginImage(unsigned framebuffer, int width, int height)
{
	if (_nvgFrameOpen)
	{
		nvgEndFrame(_CORE.nvg);
	}
	_drawingIntoImage = true;
	_imageFramebuffer = framebuffer;
	_imageWidth = width;
	_imageHeight = height;
	glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
	glViewport(0, 0, width, height);
	nvgBeginFrame(_CORE.nvg, (float)width, (float)height, 1.0f);
}

void CP_Canvas_EndImage(void)
{
	if (!_drawingIntoImage)
	{
		return;
	}
	nvgEndFrame(_CORE.nvg);
	_drawingIntoImage = false;
	CP_Canvas_Bind();
	if (_nvgFrameOpen)
	{
		nvgBeginFrame(_CORE.nvg, (float)_CORE.window_width, (float)_CORE.window_height, _CORE.pixel_ratio);
	}
}

bool CP_Canvas_IsDrawingIntoImage(void)
{
	return _drawingIntoImage;
}

bool CP_Canvas_IsPremultiplied(void)
{
	return _drawingIntoImage; // NanoVG draws premultiplied alpha into an image
}

bool CP_Engine_IsStarted(void)
{
	return _isInitialized;
}

bool CP_Engine_CanDraw(const char* function)
{
	if (_CORE.nvg)
	{
		return true;
	}
	if (CP_Message_FirstTimeFor("before CP_Engine_Run", function))
	{
		CP_Warn("%s was called before CP_Engine_Run, so it did nothing: nothing can be drawn until the window opens. Call it in a game state's init or update function.", function);
	}
	return false;
}

CP_CorePtr GetCPCore(void)
{
	return &_CORE;
}

CP_DrawInfoPtr GetDrawInfo(void)
{
	// The first draw state gets its defaults the first time it's needed,
	// which can be a CP_Settings_ call before CP_Engine_Run
	if (_CORE.nstates == 0)
	{
		_CORE.nstates = 1;
		CP_Settings_InitDefaults(&_CORE.states[0]);
	}
	return &_CORE.states[_CORE.nstates - 1];
}


//---------------------------------------------------------
// GAME STATES:
//		One state runs at a time. A request to change is kept until the start
//		of the next frame; asking again before then replaces it (the last one
//		wins).

typedef struct GameState
{
	CP_FunctionPtr init;
	CP_FunctionPtr update;
	CP_FunctionPtr exit;
} GameState;

static GameState _currState;
static GameState _nextState;
static bool _stateIsRunning = false;  // false until the first state starts, and after the last one ends
static bool _stateIsChanging = false; // a request is waiting for the next frame
static bool _stateChangeIsForced = false;

static void CP_GameStates_Request(CP_FunctionPtr init, CP_FunctionPtr update, CP_FunctionPtr exit, bool forced)
{
	if (update == NULL)
	{
		CP_WARN_ONCE("a game state needs an update function; this one was ignored.");
		return;
	}
	_nextState = (GameState){ init, update, exit };
	_stateChangeIsForced = forced;
	_stateIsChanging = true;
}

// Apply the change asked for since the last frame: the state that is running
// ends, then the new one starts
static void CP_GameStates_ApplyRequest(void)
{
	if (!_stateIsChanging)
	{
		return;
	}
	// take the request first, so one made by an init or an exit waits for the next frame
	const GameState next = _nextState;
	const bool forced = _stateChangeIsForced;
	_stateIsChanging = false;

	if (!forced && _stateIsRunning && next.init == _currState.init && next.update == _currState.update && next.exit == _currState.exit)
	{
		CP_WARN_ONCE("CP_Engine_SetNextGameState was given the state that is already running, so nothing happened. "
					 "To start it over (to restart a level), use CP_Engine_SetNextGameStateForced.");
		return;
	}

	if (_stateIsRunning && _currState.exit)
	{
		_currState.exit();
	}
	_currState = next;
	_stateIsRunning = true;
	if (_currState.init)
	{
		_currState.init();
	}
	CP_ApplyWindowSizeChosenInInit();
}

//---------------------------------------------------------
// ENGINE:
//		Functions managing code flow

// Run begins the CProcessing engine and starts calling init, update and exit functions.
// This is the start and core of any C Processing program.
CP_API void CP_Engine_Run(void)
{
	if (_isInitialized)
	{
		// don't allow multiple Run loops
		return;
	}

	// initialize the CProcessing Engine
	CP_Initialize();
	if (!_isInitialized)
	{
		// window/context creation failed - the reason has already been printed
		return;
	}
	// main loop
	while (isRunning)
	{
		CP_FrameStart();
		CP_Update();

		if (_preUpdateFunction) _preUpdateFunction();

		// change state, and call the exit and init functions
		CP_GameStates_ApplyRequest();

		if (_stateIsRunning)
		{
			_currState.update();
		}

		if (_postUpdateFunction) _postUpdateFunction();

		CP_FrameEnd();
	}

	// End the state when the program is terminating (anything it draws or
	// screenshots uses the canvas, as during a frame)
	CP_Canvas_Bind();
	nvgBeginFrame(_CORE.nvg, (float)_CORE.window_width, (float)_CORE.window_height, _CORE.pixel_ratio);
	_nvgFrameOpen = true;
	if (_stateIsRunning && _currState.exit)
	{
		_currState.exit();
	}
	_stateIsRunning = false;
	nvgEndFrame(_CORE.nvg);
	_nvgFrameOpen = false;

	CP_Shutdown();
}

CP_API void CP_Engine_Terminate(void)
{
	// mark the program for termination
	if (_CORE.window)
	{
		glfwSetWindowShouldClose(_CORE.window, GL_TRUE);
	}
}

// Go to a state: at the start of the next frame, the state that is running
// ends and this one starts. Nothing happens if it is already running. update must have a valid input function, init and exit may be NULL.
CP_API void CP_Engine_SetNextGameState(CP_FunctionPtr init, CP_FunctionPtr update, CP_FunctionPtr exit)
{
	CP_GameStates_Request(init, update, exit, false);
}

// The same, but it also restarts the state it's already in: its exit runs,
// then its init.
CP_API void CP_Engine_SetNextGameStateForced(CP_FunctionPtr init, CP_FunctionPtr update, CP_FunctionPtr exit)
{
	CP_GameStates_Request(init, update, exit, true);
}

CP_API void CP_Engine_SetPreUpdateFunction(CP_FunctionPtr preUpdateFunction)
{
	_preUpdateFunction = preUpdateFunction;
}

CP_API void CP_Engine_SetPostUpdateFunction(CP_FunctionPtr postUpdateFunction)
{
	_postUpdateFunction = postUpdateFunction;
}


//---------------------------------------------------------
// SYSTEM:
//		OS functions supporting window management and timing

CP_API void CP_System_SetWindowSize(int width, int height)
{
	CP_SetWindowSizeInternal(width, height, false);
}

CP_API void CP_System_SetWindowPosition(int x, int y)
{
	_CORE.window_posX = x;
	_CORE.window_posY = y;
	if (_CORE.nvg)
	{
		CP_SetWindowPosIfSupported(_CORE.window, x, y);
	}
}

CP_API void CP_System_Fullscreen(void)
{
	CP_SetWindowSizeInternal(0, 0, true);
}

CP_API void CP_System_FullscreenAdvanced(int width, int height)
{
	CP_SetWindowSizeInternal(0, 0, true);
	if (width > 0 && height > 0)
	{
		_deferredVirtualWidth = width;
		_deferredVirtualHeight = height;
	}
}

// Takes a mouse position in the window's own coordinates and puts it in the
// canvas's, when the canvas is a chosen size stretched over the monitor
void CP_System_WindowToCanvas(double* x, double* y)
{
	int windowWidth = 0, windowHeight = 0, framebufferWidth = 0, framebufferHeight = 0;
	if (_virtualWidth <= 0 || !_CORE.window)
	{
		return;
	}
	glfwGetWindowSize(_CORE.window, &windowWidth, &windowHeight);
	glfwGetFramebufferSize(_CORE.window, &framebufferWidth, &framebufferHeight);
	if (windowWidth <= 0 || windowHeight <= 0)
	{
		return;
	}
	const CP_Letterbox box = CP_Monitor_Letterbox(framebufferWidth, framebufferHeight, _virtualWidth, _virtualHeight);
	const double pixelX = *x * (double)framebufferWidth / (double)windowWidth;
	const double pixelY = *y * (double)framebufferHeight / (double)windowHeight;
	CP_Monitor_BoxToCanvas(box, pixelX, pixelY, x, y);
}

CP_API bool CP_System_IsFullscreen(void)
{
	if (_CORE.window && _CORE.nvg)
	{
		// a window on a monitor is fullscreen
		return glfwGetWindowMonitor(_CORE.window) != NULL;
	}
	// no window yet: what was asked for before CP_Engine_Run
	return (_deferredSizeChange ? _deferredFullscreen : (bool)_CORE.isFullscreen);
}

CP_API void CP_System_SetWindowResizable(bool resizable)
{
	_windowResizable = resizable;
	if (_CORE.window && _CORE.nvg)
	{
		glfwSetWindowAttrib(_CORE.window, GLFW_RESIZABLE, _windowResizable);
	}
}

CP_API bool CP_System_GetWindowResizable(void)
{
	return _windowResizable;
}

CP_API void CP_System_SetVSync(bool vsync)
{
	_vsync = vsync;
	if (_CORE.window && _CORE.nvg)
	{
		glfwSwapInterval(_vsync ? 1 : 0);
	}
}

CP_API bool CP_System_GetVSync(void)
{
	return _vsync;
}

// The window size in the coordinates everything is drawn in, which is also
// what the mouse position uses. On hi-dpi displays (e.g. 2x on a Retina Mac)
// the window has more pixels than that; the canvas is that many pixels.
CP_API int CP_System_GetWindowWidth(void)
{
	return _CORE.window_width;
}

CP_API int CP_System_GetWindowHeight(void)
{
	return _CORE.window_height;
}

// The size of the monitor the window is on (see CP_WindowMonitor)
CP_API int CP_System_GetDisplayWidth(void)
{
	if (_CORE.window)
	{
		CP_UpdateDisplaySize(CP_WindowMonitor());
	}
	return _CORE.native_width;
}

CP_API int CP_System_GetDisplayHeight(void)
{
	if (_CORE.window)
	{
		CP_UpdateDisplaySize(CP_WindowMonitor());
	}
	return _CORE.native_height;
}

CP_API int CP_System_GetDisplayRefreshRate(void)
{
	// 0 means unknown, as before CP_Engine_Run there is no display information yet
	if (!_CORE.window)
	{
		return 0;
	}
	GLFWmonitor* monitor = CP_WindowMonitor();
	const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : NULL;
	return mode ? mode->refreshRate : 0;
}

CP_API CP_WindowHandle CP_System_GetWindowHandle(void)
{
	return _CORE.hwnd;
}

// Query the OS-level handle for the GLFW window (see CP_WindowHandle)
static CP_WindowHandle CP_GetNativeWindowHandle(GLFWwindow* window)
{
	if (!window)
	{
		return NULL;
	}
#if defined(_WIN32)
	return (CP_WindowHandle)glfwGetWin32Window(window);
#elif defined(__APPLE__)
	return (CP_WindowHandle)glfwGetCocoaWindow(window);
#elif defined(CP_HAS_X11)
	if (glfwGetPlatform() == GLFW_PLATFORM_X11)
	{
		return (CP_WindowHandle)(uintptr_t)glfwGetX11Window(window);
	}
	return NULL;
#else
	return NULL;
#endif
}

CP_API void CP_System_SetWindowTitle(const char* title)
{
	CP_StringCopy(_windowTitle, sizeof(_windowTitle), title);
	if (_CORE.window)
	{
		glfwSetWindowTitle(_CORE.window, _windowTitle);
	}
}

// The icon asked for with CP_System_SetWindowIcon. It is kept, so a call made
// before CP_Engine_Run (when there is no window yet) takes effect when the
// window opens.
static char _windowIconPath[CP_PATH_MAX] = "";

#if defined(__APPLE__)
// macOS windows have no icon of their own: the program has one, shown in the
// Dock and in the app switcher. A program started from the terminal has none
// unless it's set from code, so this does what [NSApp setApplicationIconImage:]
// does, through the Objective-C runtime (this file is C).
static void CP_SetDockIcon(const char* path)
{
	id string = ((id (*)(id, SEL, const char*))objc_msgSend)((id)objc_getClass("NSString"), sel_registerName("stringWithUTF8String:"), path);
	id image = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("NSImage"), sel_registerName("alloc"));
	image = ((id (*)(id, SEL, id))objc_msgSend)(image, sel_registerName("initWithContentsOfFile:"), string);
	if (image)
	{
		id app = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("NSApplication"), sel_registerName("sharedApplication"));
		((void (*)(id, SEL, id))objc_msgSend)(app, sel_registerName("setApplicationIconImage:"), image);
		((void (*)(id, SEL))objc_msgSend)(image, sel_registerName("release"));
	}
}
#endif

static void CP_ApplyWindowIcon(void)
{
	if (!_CORE.window)
	{
		return;
	}

	if (_windowIconPath[0] == '\0')
	{
#if !defined(__APPLE__)
		// Back to the default icon (on Windows, the one in the program's
		// resources, if it has one)
		if (glfwGetPlatform() != GLFW_PLATFORM_WAYLAND)
		{
			glfwSetWindowIcon(_CORE.window, 0, NULL);
		}
#endif
		return;
	}

	char resolved[CP_PATH_MAX];
	const char* path = file_resolveAssetPath(_windowIconPath, resolved, sizeof(resolved));
	int width = 0;
	int height = 0;
	int channels = 0;
	unsigned char* pixels = stbi_load(path, &width, &height, &channels, 4);
	if (!pixels)
	{
		file_warnLoadFailed("CP_System_SetWindowIcon", _windowIconPath, "an image", "PNG, JPEG, BMP and TGA files");
		return;
	}

#if defined(__APPLE__)
	CP_SetDockIcon(path);
#else
	// Wayland has no way to set a window's icon from the program: it takes
	// it from the program's .desktop file, so there is nothing to do there
	if (glfwGetPlatform() != GLFW_PLATFORM_WAYLAND)
	{
		GLFWimage image;
		image.width = width;
		image.height = height;
		image.pixels = pixels;
		glfwSetWindowIcon(_CORE.window, 1, &image);
	}
#endif
	stbi_image_free(pixels);
}

CP_API void CP_System_SetWindowIcon(const char* filepath)
{
	CP_StringCopy(_windowIconPath, sizeof(_windowIconPath), filepath ? filepath : "");
	CP_ApplyWindowIcon();
}

CP_API bool CP_System_IsWindowFocused(void)
{
	return _CORE.window && glfwGetWindowAttrib(_CORE.window, GLFW_FOCUSED);
}

static void CP_ApplyCursorMode(void)
{
	int mode = GLFW_CURSOR_NORMAL;
	switch (_cursorMode)
	{
	case CP_CURSOR_HIDDEN:
		mode = GLFW_CURSOR_HIDDEN;
		break;
	case CP_CURSOR_CAPTURED:
		// GLFW can't keep the cursor in the window on macOS yet, and reports
		// an error when asked to, so the cursor is just left free there
		mode = glfwGetPlatform() == GLFW_PLATFORM_COCOA ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_CAPTURED;
		break;
	case CP_CURSOR_DISABLED:
		mode = GLFW_CURSOR_DISABLED;
		break;
	default:
		break;
	}
	glfwSetInputMode(_CORE.window, GLFW_CURSOR, mode);

	// Mouse movement without the operating system's acceleration, for mouse
	// look. GLFW only uses it while the cursor is disabled.
	if (glfwRawMouseMotionSupported())
	{
		glfwSetInputMode(_CORE.window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
	}
}

CP_API void CP_System_ShowCursor(bool show)
{
	CP_System_SetCursorMode(show ? CP_CURSOR_NORMAL : CP_CURSOR_HIDDEN);
}

CP_API bool CP_System_GetCursorVisible(void)
{
	return _cursorMode == CP_CURSOR_NORMAL || _cursorMode == CP_CURSOR_CAPTURED;
}

CP_API void CP_System_SetCursorMode(CP_CURSOR_MODE mode)
{
	if ((unsigned)mode > (unsigned)CP_CURSOR_DISABLED)
	{
		return;
	}
	_cursorMode = mode;
	if (_CORE.window)
	{
		CP_ApplyCursorMode();
	}
}

CP_API CP_CURSOR_MODE CP_System_GetCursorMode(void)
{
	return _cursorMode;
}


//---------------------------------------------------------
// CONSOLE:
//		A text console, so printf debugging works.
//
//		Windows: programs built as GUI apps (the CProcessing template)
//		start without a console. The first CP_System_ShowConsole(true)
//		attaches to the terminal the program was started from, or else opens a
//		new console window, and points stdout, stderr and stdin at it.
//		A console window the program has to itself is then only ever hidden
//		and shown, never freed, so the streams stay valid. Its close button is
//		removed, because closing a console window ends the whole program.
//		A console shared with other programs (such as the terminal the program
//		was started from) is never hidden.
//
//		Linux/macOS: output goes to the terminal the program was started from,
//		if there is one. There is no portable way to open a console window, so
//		showing and hiding change nothing visible; run the program from a
//		terminal to see its output.
//
//		On every platform, showing the console turns off stdout/stderr
//		buffering, so output appears immediately, even when the program
//		crashes right after printing.

static bool _consoleStreamsReady = false;
#if defined(_WIN32)
static HWND _consoleWindow = NULL; // a console window the program has to itself, which may be hidden
static bool _consoleHidden = false;

// Point a standard stream at the console, unless it already goes somewhere
// (for example redirected to a file or a pipe)
static void CP_Console_ConnectStream(FILE* stream, const char* device, const char* mode)
{
	if (_fileno(stream) < 0)
	{
		FILE* reopened = NULL;
		freopen_s(&reopened, device, mode, stream);
	}
}
#endif

static void CP_Console_PrepareStreams(void)
{
	if (_consoleStreamsReady)
	{
		return;
	}
	_consoleStreamsReady = true;
#if defined(_WIN32)
	CP_Console_ConnectStream(stdout, "CONOUT$", "w");
	CP_Console_ConnectStream(stderr, "CONOUT$", "w");
	CP_Console_ConnectStream(stdin, "CONIN$", "r");
#endif
	fflush(stdout);
	fflush(stderr);
	setvbuf(stdout, NULL, _IONBF, 0);
	setvbuf(stderr, NULL, _IONBF, 0);
}

CP_API void CP_System_ShowConsole(bool show)
{
#if defined(_WIN32)
	if (show && GetConsoleWindow() == NULL)
	{
		// no console yet: use the terminal the program was started from,
		// or else open a new console window
		if (!AttachConsole(ATTACH_PARENT_PROCESS) && !AllocConsole())
		{
			return;
		}
		if (_CORE.window)
		{
			// a new console window takes the focus; give it back to the game
			glfwFocusWindow(_CORE.window);
		}
	}

	HWND console = GetConsoleWindow();
	if (console == NULL)
	{
		return;
	}
	if (!_consoleStreamsReady)
	{
		CP_Console_PrepareStreams();

		// Only a console the program has to itself may be hidden
		DWORD processes[2];
		if (GetConsoleProcessList(processes, 2) == 1)
		{
			_consoleWindow = console;
			HMENU menu = GetSystemMenu(console, false);
			if (menu)
			{
				DeleteMenu(menu, SC_CLOSE, MF_BYCOMMAND);
			}
		}
	}
	if (_consoleWindow)
	{
		// showing must not take the keyboard focus away from the game
		ShowWindow(_consoleWindow, show ? SW_SHOWNOACTIVATE : SW_HIDE);
		_consoleHidden = !show;
	}
#else
	if (show)
	{
		CP_Console_PrepareStreams();
	}
#endif
}

CP_API bool CP_System_GetConsoleVisible(void)
{
#if defined(_WIN32)
	return GetConsoleWindow() != NULL && !_consoleHidden;
#else
	return isatty(STDOUT_FILENO);
#endif
}

CP_API unsigned CP_System_GetFrameCount(void)
{
	return _frameCount;
}

CP_API float CP_System_GetFrameRate(void)
{
	// Averaged over half a second; in the first half second, the last frame's
	if (_frameRateShown > 0.0)
	{
		return (float)_frameRateShown;
	}
	return _frametime > 0.0 ? (float)(1.0 / _frametime) : 0.0f;
}

CP_API void CP_System_SetFrameRate(float fps)
{
	// 0 or less means no limit: run as fast as possible. (1 / 0 used to make
	// the frame limiter wait forever.)
	_frametimeTarget = fps > 0.0f ? 1.0 / fps : 0.0; // seconds per frame
}

CP_API float CP_System_GetTargetFrameRate(void)
{
	// 0 for no limit, as for SetFrameRate
	return _frametimeTarget > 0.0 ? (float)(1.0 / _frametimeTarget) : 0.0f;
}

CP_API float CP_System_GetDt(void)
{
	return (float)_frametime;
}

CP_API float CP_System_GetMillis(void)
{
	return (float)(glfwGetTime() * 1000.0);
}

CP_API float CP_System_GetSeconds(void)
{
	return (float)glfwGetTime();
}


//---------------------------------------------------------
// INTERNAL Engine and System:
//		Support functions not exposed to the user

// Undo a partially completed CP_Initialize so nothing is left pointing at a
// destroyed window or GL context (CP_Engine_Run then returns immediately)
static void CP_InitializeFailed(void)
{
	if (_CORE.nvg)
	{
		nvgDeleteGL3(_CORE.nvg);
		_CORE.nvg = NULL;
	}
	glfwTerminate();
	_CORE.window = NULL;
	_CORE.hwnd = NULL;
}

void CP_Initialize(void)
{
	if (_isInitialized)
		return;

	// Initialize CP_Core to default
	_CORE.nvg = NULL;
	_CORE.window = NULL;

	// Set the error callback first so initialization problems are reported too
	glfwSetErrorCallback(error_callback_glfw);

	// Initialize GLFW
	if (!glfwInit())
	{
		CP_TellStartupFailed("couldn't start: no display was found to open a window on.");
		return;
	}

	// we need GLFW to query the monitor, then set the correct resolution for the window
	const GLFWvidmode* structure = glfwGetVideoMode(glfwGetPrimaryMonitor());
	if (!structure)
	{
		CP_TellStartupFailed("couldn't start: no monitor was found to open a window on.");
		CP_InitializeFailed();
		return;
	}
	_CORE.native_width = structure->width;
	_CORE.native_height = structure->height;
	if (_CORE.isFullscreen && _CORE.canvas_width == 0 && _CORE.canvas_height == 0)
	{
		// force full screen values
		_CORE.window_width = _CORE.native_width;
		_CORE.window_height = _CORE.native_height;
	}
	else
	{
		// constrain input to valid values
		_CORE.window_width = CP_Math_ClampInt(_CORE.canvas_width > 0 ? _CORE.canvas_width : 400, 0, _CORE.native_width);
		_CORE.window_height = CP_Math_ClampInt(_CORE.canvas_height > 0 ? _CORE.canvas_height : 400, 0, _CORE.native_height);
	}

	// Create the window
	glfwDefaultWindowHints();
	// No OpenGL debug context, in Debug builds either. Nothing here installs
	// a glDebugMessageCallback, so it reported nothing (Debug builds catch
	// OpenGL errors with NVG_DEBUG's glGetError checks below, which work in
	// any context). It also made a switch of the monitor's size fail far more
	// often on Intel Iris Xe: Windows switched the monitor back by itself.
	glfwWindowHint(GLFW_DOUBLEBUFFER, 1); // persistence comes from the canvas framebuffer
	glfwWindowHint(GLFW_RESIZABLE, _windowResizable);
	glfwWindowHint(GLFW_VISIBLE, 0);
#if defined(__APPLE__)
	// macOS only provides OpenGL 3.2+ as a forward-compatible core profile,
	// and NanoVG's GL3 backend needs 3.2
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif
	_CORE.window = glfwCreateWindow(_CORE.window_width, _CORE.window_height, _windowTitle, _CORE.isFullscreen ? glfwGetPrimaryMonitor() : NULL, NULL);

	if (!_CORE.window)
	{
		CP_TellStartupFailed("couldn't open the window. Updating the graphics driver usually fixes this.");
		CP_InitializeFailed();
		return;
	}

	_CORE.hwnd = CP_GetNativeWindowHandle(_CORE.window);
	CP_ApplyWindowIcon();

	glfwMakeContextCurrent(_CORE.window);
	// Load GL through GLFW so the right loader is used for whichever context
	// API GLFW picked (WGL, GLX, EGL/Wayland, NSGL)
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		CP_TellStartupFailed("couldn't load OpenGL. Updating the graphics driver usually fixes this.");
		CP_InitializeFailed();
		return;
	}
	// NVG_DEBUG checks for an OpenGL error after each NanoVG draw step, which
	// can stall the GPU, so only Debug builds turn it on
#ifndef NDEBUG
	_CORE.nvg = nvgCreateGL3(NVG_ANTIALIAS | NVG_STENCIL_STROKES | NVG_DEBUG);
#else
	_CORE.nvg = nvgCreateGL3(NVG_ANTIALIAS | NVG_STENCIL_STROKES);
#endif
	if (_CORE.nvg == NULL)
	{
		CP_TellStartupFailed("couldn't start drawing: CProcessing needs OpenGL 3.2 or newer. Updating the graphics driver usually fixes this.");
		CP_InitializeFailed();
		return;
	}

	// Give NanoVG the draw settings: the defaults (CP_Settings_InitDefaults),
	// with any CP_Settings_ calls made before CP_Engine_Run
	CP_Settings_ApplyAll();

	glfwSwapInterval(_vsync ? 1 : 0);
	glfwSetTime(0);

	// Initialize random number generators
	// (Random first so Noise can use the better RNG)
	CP_Random_Init();
	CP_NoiseInit();

	// Initialize mouse position and keyboard state
	CP_Input_Init();

	// "Swap" buffers once so it properlly sets the background color
	glfwSwapBuffers(_CORE.window);

	glfwGetFramebufferSize(_CORE.window, &_CORE.canvas_width, &_CORE.canvas_height);
	glfwGetWindowSize(_CORE.window, &_CORE.window_width, &_CORE.window_height);
	CP_UpdatePixelRatio();

	int windowPosX = 0;
	int windowPosY = 0;
	if (_CORE.window_posX >= 0 || _CORE.window_posY >= 0)
	{
		// custom position has been set prior to initialization
		windowPosX = _CORE.window_posX;
		windowPosY = _CORE.window_posY;
	}
	else
	{
		// set the window to the middle of the primary monitor
		CP_CenterWindowOn(glfwGetPrimaryMonitor(), _CORE.window_width, _CORE.window_height, &windowPosX, &windowPosY);
	}
	CP_SetWindowPosIfSupported(_CORE.window, windowPosX, windowPosY);

	// Update and render
	glViewport(0, 0, _CORE.canvas_width, _CORE.canvas_height);

	// Create the persistent drawing canvas (also binds it and sets the viewport)
	if (!CP_Canvas_Resize(_CORE.canvas_width, _CORE.canvas_height))
	{
		CP_InitializeFailed();
		return;
	}

	// Set the background color
	CP_Graphics_ClearBackground(CP_Color_Create(150, 150, 150, 255));

	// Set input callback
	glfwSetInputMode(_CORE.window, GLFW_STICKY_KEYS, 1);
	glfwSetKeyCallback(_CORE.window, CP_Input_KeyboardCallback);
	glfwSetMouseButtonCallback(_CORE.window, CP_Input_MouseCallback);
	glfwSetScrollCallback(_CORE.window, CP_Input_MouseWheelCallback);
	glfwSetCharCallback(_CORE.window, CP_Input_CharCallback);

	// Apply a cursor setting requested before the window existed
	CP_ApplyCursorMode();

	// Track size changes the window system applies after the fact
	glfwSetWindowSizeCallback(_CORE.window, CP_WindowSizeCallback);
	glfwSetFramebufferSizeCallback(_CORE.window, CP_FramebufferSizeCallback);

	// Init frame rate control
	CP_FrameRate_Init();

	// Text Init
	CP_Text_Init();

	// Camera Init
	GetDrawInfo()->camera = CP_Matrix_Identity();

	// Sound Init
	CP_Sound_Init();

	// Image Init
	CP_Image_Init();

	// once everything is setup, show the window
	glfwShowWindow(_CORE.window);

	_isInitialized = true;
}

void CP_Update(void)
{
	// Update Input
	CP_Input_Update();
	glfwPollEvents();

	// Reset camera transforms and the clip (our NanoVG keeps the rest of the
	// drawing state from one frame to the next)
	nvgResetTransform(_CORE.nvg);
	nvgResetScissor(_CORE.nvg);

	// Image Update
	CP_Image_Update();
}

void CP_Report_AddLine(CP_Report* report, const char* format, ...)
{
	size_t room = sizeof(report->text) - report->length;
	va_list args;
	va_start(args, format);
	int written = room > 1 ? vsnprintf(report->text + report->length, room, format, args) : -1;
	va_end(args);

	if (written < 0 || (size_t)written + 1 >= room)
	{
		// keep only whole lines
		report->text[report->length] = '\0';
		report->truncated = true;
		return;
	}
	report->length += (size_t)written;
	report->text[report->length++] = '\n';
	report->text[report->length] = '\0';
	++report->lines;
}

void CP_Report_AddAsset(CP_Report* report, const char* kind, const char* filepath, int loads)
{
	if (loads == 1)
	{
		CP_Report_AddLine(report, "  %-5s  %s: loaded, never freed", kind, filepath);
	}
	else
	{
		// Thousands of loads usually mean a Load call in an update function
		CP_Report_AddLine(report, "  %-5s  %s: %d loads not freed%s", kind, filepath, loads,
			loads >= 60 ? " (is it loaded every frame?)" : "");
	}
}

// Tell the programmer about assets they never freed, before CP_Shutdown frees
// them. Students learn to pair every Load with a Free, and a Load in an update
// function (which works, since loads of a file share it) shows up here.
static void CP_ReportLoadedAssets(void)
{
	CP_Report report = { 0 };
	CP_Image_ReportLoaded(&report);
	CP_Sound_ReportLoaded(&report);
	CP_Text_ReportLoaded(&report);
	if (report.lines == 0 && !report.truncated)
	{
		return;
	}

	char message[sizeof(report.text) + 1024];
	snprintf(message, sizeof(message),
		"CProcessing: these were still loaded when the program ended:\n"
		"%s%s"
		"CProcessing freed them, but every CP_Image_Load, CP_Sound_Load,\n"
		"CP_Sound_LoadStream and CP_Font_Load needs its own Free, and so does\n"
		"every image from CP_Image_Create, CP_Image_CreateFromData or\n"
		"CP_Image_Screenshot.\n"
		"Load assets once, in an init function, and free them in the exit\n"
		"function: https://github.com/DigiPen-Faculty/CProcessing/wiki/Assets-and-paths\n",
		report.text, report.truncated ? "  ...and more\n" : "");

	CP_Message_Write(message);
	// From Visual Studio's debugger, make sure it's seen
	CP_Message_ShowIfDebugging("CProcessing: files still loaded", message);
}

void CP_Shutdown(void)
{
	CP_ReportLoadedAssets();

	CP_Text_Shutdown();
	CP_Sound_Shutdown();
	CP_Image_Shutdown();
	CP_FrameRate_Shutdown();

	// Clean up GL resources while the GL context still exists, then glfw
	// (which destroys the window and context)
	CP_Canvas_Destroy();
	nvgDeleteGL3(_CORE.nvg);
	_CORE.nvg = NULL;
	glfwTerminate();
	_CORE.window = NULL;
	_CORE.hwnd = NULL;
}

// A window size chosen in a state's init (the usual place) is applied before
// that state's first update, not a frame later, so the first update sees the
// size it asked for, and what it draws (even if it only draws once) fits.
// Anything init drew is finished into the old canvas, which keeps it in its
// top left corner.
void CP_ApplyWindowSizeChosenInInit(void)
{
	if (!_deferredSizeChange || !_CORE.nvg)
	{
		return;
	}
	nvgEndFrame(_CORE.nvg);
	_deferredSizeChange = false;
	CP_DeferredSetWindowSizeInternal(_deferredWidth, _deferredHeight, _deferredFullscreen);
	CP_Canvas_Resize(_CORE.canvas_width, _CORE.canvas_height);
	CP_Canvas_Bind();
	nvgBeginFrame(_CORE.nvg, (float)_CORE.window_width, (float)_CORE.window_height, _CORE.pixel_ratio);
}

void CP_FrameStart(void)
{
	CP_FrameRate_FrameStart();

	if (_deferredSizeChange)
	{
		_deferredSizeChange = false;
		CP_DeferredSetWindowSizeInternal(_deferredWidth, _deferredHeight, _deferredFullscreen);
	}

	// follow any window size change the window system has applied, and draw
	// into the drawing layer again (the last frame ended with the window bound)
	CP_Canvas_Resize(_CORE.canvas_width, _CORE.canvas_height);
	CP_Canvas_Bind();

	nvgBeginFrame(_CORE.nvg, (float)_CORE.window_width, (float)_CORE.window_height, _CORE.pixel_ratio);
	_nvgFrameOpen = true;
}

void CP_FrameEnd(void)
{
	if (_drawingIntoImage)
	{
		CP_WARN_ONCE("CP_Image_BeginDrawing had no CP_Image_EndDrawing before the end of the frame, so CProcessing ended it. Call EndDrawing in the same frame.");
		CP_Image_EndDrawing();
	}
	if (_CORE.nstates > 1)
	{
		CP_WARN_ONCE("CP_Settings_Save had no CP_Settings_Restore by the end of the frame (%d Save%s open). Each Save needs a Restore in the same frame: otherwise the saved settings pile up, frame after frame.", _CORE.nstates - 1, _CORE.nstates == 2 ? "" : "s");
	}
	nvgEndFrame(_CORE.nvg);
	_nvgFrameOpen = false;
	CP_Canvas_Present(); // leaves the window's framebuffer bound, as macOS needs for the swap
	glfwSwapBuffers(_CORE.window);
	glFlush();
	glfwPollEvents();

	// Limit framerate
	CP_FrameRate_FrameEnd();
}

void CP_IncFrameCount(void)
{
	++_frameCount;
}

void CP_FrameRate_Init(void)
{
	// start the app at frame zero
	_frameCount = 0;

	const double now = glfwGetTime();
	_frameStartScheduled = now;
	_previousFrameEnd = now;
	_frameRateShown = 0.0;
	_frameRateSeconds = 0.0;
	_frameRateFrames = 0;

#if defined(_WIN32)
	if (!_frameTimer)
	{
		_frameTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
	}
#endif
}

void CP_FrameRate_Shutdown(void)
{
#if defined(_WIN32)
	if (_frameTimer)
	{
		CloseHandle(_frameTimer);
		_frameTimer = NULL;
	}
#endif
}

void CP_FrameRate_FrameStart(void)
{
	// Update frame count
	CP_IncFrameCount();
}

// Give the rest of this time slice to other programs, for a wait too short
// to sleep
static void CP_YieldThread(void)
{
#if defined(_WIN32)
	SwitchToThread();
#else
	sched_yield();
#endif
}

// Sleep for about this many seconds, giving the time back to other programs
static void CP_SleepSeconds(double seconds)
{
#if defined(_WIN32)
	if (_frameTimer)
	{
		LARGE_INTEGER due;
		due.QuadPart = -(LONGLONG)(seconds * 1e7); // negative: relative, in 100 ns units
		if (SetWaitableTimerEx(_frameTimer, &due, 0, NULL, NULL, NULL, 0))
		{
			WaitForSingleObject(_frameTimer, INFINITE);
			return;
		}
	}
	// No high-resolution timer: Sleep can wake about 16 ms late, so only sleep
	// when there is time for that, and yield otherwise
	if (seconds > 0.020)
	{
		Sleep((DWORD)((seconds - 0.016) * 1000.0));
	}
	else
	{
		CP_YieldThread();
	}
#else
	struct timespec duration;
	duration.tv_sec = (time_t)seconds;
	duration.tv_nsec = (long)((seconds - (double)duration.tv_sec) * 1e9);
	nanosleep(&duration, NULL);
#endif
}

// Wait until glfwGetTime() reaches the deadline: sleep for most of the wait,
// then yield for the last moment so the frame starts on time
static void CP_WaitUntil(double deadline)
{
	for (;;)
	{
		const double remaining = deadline - glfwGetTime();
		if (remaining <= 0.0)
		{
			return;
		}
		if (remaining > CP_FRAME_SPIN_SECONDS)
		{
			CP_SleepSeconds(remaining - CP_FRAME_SPIN_SECONDS);
		}
		else
		{
			CP_YieldThread();
		}
	}
}

// Whether the frame limiter waits: not without a limit, and not when vsync is
// on and the limit is at or above the display's refresh rate. Vsync already
// waits for the display then, and waiting as well would only make frames land
// on uneven refreshes.
static bool CP_FrameRate_LimiterIsOn(void)
{
	if (_frametimeTarget <= 0.0)
	{
		return false;
	}
	if (_vsync)
	{
		const int refresh = CP_System_GetDisplayRefreshRate();
		if (refresh > 0 && 1.0 / _frametimeTarget >= (double)refresh - 1.0)
		{
			return false;
		}
	}
	return true;
}

void CP_FrameRate_FrameEnd(void)
{
	if (CP_FrameRate_LimiterIsOn())
	{
		// Frames are due on a fixed schedule, one target apart, so the average
		// rate is exactly the target: a frame that starts a little late doesn't
		// push every frame after it later. More than a whole frame behind (a
		// slow frame, a breakpoint, a window being dragged), the schedule starts
		// again from now, rather than rushing frames to catch up.
		double due = _frameStartScheduled + _frametimeTarget;
		const double now = glfwGetTime();
		if (now > due + _frametimeTarget)
		{
			due = now;
		}
		CP_WaitUntil(due);
		_frameStartScheduled = due;
	}
	else
	{
		_frameStartScheduled = glfwGetTime();
	}

	// The frame's length: from the end of the last frame to the end of this
	// one, so no time between frames is lost
	const double end = glfwGetTime();
	const double length = end - _previousFrameEnd;
	_previousFrameEnd = end;
	_frametime = length < CP_MAX_DT ? length : CP_MAX_DT;

	// The frame rate shown is the frames per second over the last half second
	_frameRateSeconds += length;
	++_frameRateFrames;
	if (_frameRateSeconds >= CP_FRAME_RATE_AVERAGE_SECONDS)
	{
		_frameRateShown = (double)_frameRateFrames / _frameRateSeconds;
		_frameRateSeconds = 0.0;
		_frameRateFrames = 0;
	}
}

void CP_SetWindowSizeInternal(int new_width, int new_height, bool isFullscreen)
{
	_deferredVirtualWidth = 0;
	_deferredVirtualHeight = 0;
	_deferredSizeChange = true;
	_deferredWidth = new_width;
	_deferredHeight = new_height;
	_deferredFullscreen = isFullscreen;
}

void CP_DeferredSetWindowSizeInternal(int new_width, int new_height, bool isFullscreen)
{
	if (!_CORE.nvg)
	{
		// this will only happen if setting size before OpenGL init
		// use these sizes to override defaults during init
		_CORE.canvas_width = new_width;
		_CORE.canvas_height = new_height;
		_CORE.isFullscreen = isFullscreen;
		return;
	}

	// Fullscreen at a chosen size draws on a canvas of that size, as large as
	// the graphics card allows. It is set before the window changes, because
	// the window system's size callbacks come while it does.
	int virtualWidth = 0;
	int virtualHeight = 0;
	if (isFullscreen && new_width == 0 && new_height == 0 && _deferredVirtualWidth > 0 && _deferredVirtualHeight > 0)
	{
		GLint maxSize = 0;
		glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
		virtualWidth = _deferredVirtualWidth;
		virtualHeight = _deferredVirtualHeight;
		if (maxSize > 0 && (virtualWidth > maxSize || virtualHeight > maxSize))
		{
			CP_WARN_ONCE("CP_System_FullscreenAdvanced was given %d x %d, more than the graphics card can draw (%d across at most), so it uses a smaller size.", virtualWidth, virtualHeight, (int)maxSize);
			virtualWidth = CP_Math_ClampInt(virtualWidth, 1, maxSize);
			virtualHeight = CP_Math_ClampInt(virtualHeight, 1, maxSize);
		}
	}
	_virtualWidth = virtualWidth;
	_virtualHeight = virtualHeight;

	// Fullscreen goes to the monitor the window is on now, and a window is
	// centered on it. (Leaving fullscreen, that's the monitor it was
	// fullscreen on.)
	GLFWmonitor* monitor = CP_WindowMonitor();
	if (!isFullscreen && glfwGetWindowMonitor(_CORE.window))
	{
		// Leave fullscreen before measuring the monitor. A fullscreen window
		// that isn't at the monitor's own size (a program run by another
		// version of the library, a driver's choice) changes the monitor's
		// video mode until the window leaves, and a window centered on that
		// mode's size ends up off center on the desktop.
		const CP_ScreenRect fullscreenRect = CP_MonitorRect(monitor);
		glfwSetWindowMonitor(_CORE.window, NULL, fullscreenRect.x, fullscreenRect.y, new_width, new_height, GLFW_DONT_CARE);
	}
	CP_UpdateDisplaySize(monitor);

	if (isFullscreen && new_width == 0 && new_height == 0)
	{
		// force full screen values
		new_width = _CORE.native_width;
		new_height = _CORE.native_height;
	}
	else
	{
		// constrain input to valid values
		new_width = CP_Math_ClampInt(new_width, 0, _CORE.native_width);
		new_height = CP_Math_ClampInt(new_height, 0, _CORE.native_height);
	}

	// set window
	int windowPosX = 0;
	int windowPosY = 0;
	if (_CORE.window_posX >= 0 || _CORE.window_posY >= 0)
	{
		// custom position has been set prior to initialization
		windowPosX = _CORE.window_posX;
		windowPosY = _CORE.window_posY;
	}
	else if (!isFullscreen)
	{
		// set the window to the middle of the monitor (fullscreen ignores the
		// position)
		CP_CenterWindowOn(monitor, new_width, new_height, &windowPosX, &windowPosY);
	}
	// GLFW_DONT_CARE: in fullscreen, GLFW picks the monitor's highest refresh
	// rate for the size, rather than always 60 Hz
	glfwSetWindowMonitor(_CORE.window, isFullscreen ? monitor : NULL, windowPosX, windowPosY, new_width, new_height, GLFW_DONT_CARE);
	if (!isFullscreen)
	{
		// returning from fullscreen needs a size refresh to properly include window decoration dimensions
		glfwSetWindowSize(_CORE.window, new_width, new_height);
	}

	// get and store size values based on the actual window
	glfwGetFramebufferSize(_CORE.window, &_CORE.canvas_width, &_CORE.canvas_height);
	glfwGetWindowSize(_CORE.window, &_CORE.window_width, &_CORE.window_height);
	if (_virtualWidth > 0)
	{
		// the canvas is the chosen size, one pixel to a unit
		_CORE.window_width = _CORE.canvas_width = _virtualWidth;
		_CORE.window_height = _CORE.canvas_height = _virtualHeight;
		_CORE.pixel_ratio = 1.0f;
	}
	else
	{
		CP_UpdatePixelRatio();
	}
	// update openGL frame size
	glViewport(0, 0, _CORE.canvas_width, _CORE.canvas_height);
}
