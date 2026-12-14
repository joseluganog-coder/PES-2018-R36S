/*
 * EGL over SDL.
 *
 * The game drives its own EGL: it asks for a display, picks a config, makes a
 * window surface out of the ANativeWindow it was handed, creates a GLES2
 * context and swaps it. There is no EGL on the R36S that will accept an
 * ANativeWindow, so these entry points sit on top of the one SDL window and
 * the one SDL GLES2 context the loader owns.
 *
 * Nothing here invents a result the host cannot back: eglMakeCurrent really
 * calls SDL_GL_MakeCurrent, eglSwapBuffers really swaps, eglQuerySurface
 * really reports the window size. Where the game asks something SDL cannot
 * answer (config attributes it never reads back), the call fails with a real
 * EGL error code rather than a plausible-looking zero.
 */
#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>

#include "thunks/khronos/glad.h"

#include "fb_probe.h"

extern "C" void android_cursor_draw(int fb_width, int fb_height);
#include "so_util.h"
#include "trace.h"

extern DynLibFunction symtable_gles2[];
extern DynLibFunction symtable_glprobe[];

extern "C" {

typedef unsigned int EGLBoolean;
typedef unsigned int EGLenum;
typedef int32_t      EGLint;
typedef void        *EGLDisplay;
typedef void        *EGLConfig;
typedef void        *EGLSurface;
typedef void        *EGLContext;
typedef void        *EGLNativeWindowType;
typedef void       (*__eglMustCastToProperFunctionPointerType)(void);

#ifndef EGL_BUFFER_DESTROYED
#define EGL_BUFFER_DESTROYED 0x3095
#endif

#ifndef EGL_SWAP_BEHAVIOR
#define EGL_SWAP_BEHAVIOR 0x3093
#endif

#define EGL_FALSE               0
#define EGL_TRUE                1
#define EGL_NO_DISPLAY          ((EGLDisplay)0)
#define EGL_NO_SURFACE          ((EGLSurface)0)
#define EGL_NO_CONTEXT          ((EGLContext)0)

#define EGL_SUCCESS             0x3000
#define EGL_NOT_INITIALIZED     0x3001
#define EGL_BAD_ATTRIBUTE       0x3004
#define EGL_BAD_PARAMETER       0x300C

#define EGL_BUFFER_SIZE         0x3020
#define EGL_ALPHA_SIZE          0x3021
#define EGL_BLUE_SIZE           0x3022
#define EGL_GREEN_SIZE          0x3023
#define EGL_RED_SIZE            0x3024
#define EGL_DEPTH_SIZE          0x3025
#define EGL_STENCIL_SIZE        0x3026
#define EGL_SAMPLES             0x3031
#define EGL_SURFACE_TYPE        0x3033
#define EGL_NATIVE_VISUAL_ID    0x302E
#define EGL_RENDERABLE_TYPE     0x3040
#define EGL_HEIGHT              0x3056
#define EGL_WIDTH               0x3057
#define EGL_DRAW                0x3059
#define EGL_READ                0x305A
#define EGL_OPENGL_ES_API       0x30A0

/* Opaque non-null cookies. The game only ever passes them back to us. */
#define THE_DISPLAY ((EGLDisplay)(uintptr_t)0xE61D1591)
#define THE_CONFIG  ((EGLConfig )(uintptr_t)0xE61CF6C0)
#define THE_SURFACE ((EGLSurface)(uintptr_t)0xE6157FAC)
#define THE_CONTEXT ((EGLContext)(uintptr_t)0xE61C07E1)

static SDL_Window    *g_window = NULL;
static SDL_GLContext  g_gl     = NULL;
static EGLint         g_error  = EGL_SUCCESS;
static bool           g_current = false;

/*
 * The surface size the game is told about.
 *
 * This is where the engine actually learns how big its screen is: it asks
