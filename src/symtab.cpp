#include "so_util.h"
#include "thunk_gen.h"
#include "android_api.h"

extern DynLibFunction symtable_libc[];
extern DynLibFunction symtable_gles2[];
extern DynLibFunction symtable_egl[];
extern DynLibFunction symtable_log[];
extern DynLibFunction symtable_opensles[];
extern DynLibFunction symtable_libm[];
extern DynLibFunction symtable_time[];
extern DynLibFunction symtable_pthread[];
extern DynLibFunction symtable_stat[];
extern DynLibFunction symtable_glprobe[];

DynLibFunction symtable_android[] = {
    THUNK_DIRECT(AAssetManager_open),
    THUNK_DIRECT(AAssetManager_openDir),
    THUNK_DIRECT(AAssetDir_getNextFileName),
    THUNK_DIRECT(AAssetDir_close),
    THUNK_DIRECT(AAsset_getBuffer),
    THUNK_DIRECT(AAsset_getLength),
    THUNK_DIRECT(AAsset_openFileDescriptor),
    THUNK_DIRECT(AAsset_close),

    THUNK_DIRECT(AConfiguration_new),
    THUNK_DIRECT(AConfiguration_delete),
    THUNK_DIRECT(AConfiguration_fromAssetManager),
    THUNK_DIRECT(AConfiguration_getLanguage),
    THUNK_DIRECT(AConfiguration_getCountry),

    THUNK_DIRECT(ANativeWindow_getWidth),
    THUNK_DIRECT(ANativeWindow_getHeight),
    THUNK_DIRECT(ANativeWindow_setBuffersGeometry),

    THUNK_DIRECT(ALooper_prepare),
    THUNK_DIRECT(ALooper_pollAll),
    THUNK_DIRECT(ALooper_addFd),

    THUNK_DIRECT(AInputEvent_getType),
    THUNK_DIRECT(AInputEvent_getDeviceId),
    THUNK_DIRECT(AInputEvent_getSource),
    THUNK_DIRECT(AKeyEvent_getAction),
    THUNK_DIRECT(AKeyEvent_getFlags),
    THUNK_DIRECT(AKeyEvent_getKeyCode),
    THUNK_DIRECT(AKeyEvent_getMetaState),
    THUNK_DIRECT(AMotionEvent_getAction),
    THUNK_DIRECT(AMotionEvent_getFlags),
    THUNK_DIRECT(AMotionEvent_getMetaState),
    THUNK_DIRECT(AMotionEvent_getPointerCount),
    THUNK_DIRECT(AMotionEvent_getPointerId),
    THUNK_DIRECT(AMotionEvent_getX),
    THUNK_DIRECT(AMotionEvent_getY),
    THUNK_DIRECT(AMotionEvent_getHistorySize),
    THUNK_DIRECT(AMotionEvent_getHistoricalX),
    THUNK_DIRECT(AMotionEvent_getHistoricalY),
    THUNK_DIRECT(AInputQueue_getEvent),
    THUNK_DIRECT(AInputQueue_preDispatchEvent),
    THUNK_DIRECT(AInputQueue_finishEvent),
    THUNK_DIRECT(AInputQueue_attachLooper),
    THUNK_DIRECT(AInputQueue_detachLooper),

    THUNK_DIRECT(ANativeActivity_finish),

    { NULL, 0 },
};

const char *so_builtin_libs[] = {
    "libc.so",
    "libdl.so",
    "libm.so",
    "libstdc++.so",
    "liblog.so",
    "libandroid.so",
    "libz.so",
    "libEGL.so",
    "libGLESv2.so",
    "libGLESv1_CM.so",
    "libOpenSLES.so",
    NULL,
};

DynLibFunction *so_static_patches[] = {
    NULL,
};

DynLibFunction *so_dynamic_libraries[] = {
    symtable_time,
    symtable_pthread,
    symtable_stat,
    symtable_android,
    symtable_log,
    symtable_egl,
    symtable_glprobe,
    symtable_gles2,
    symtable_opensles,
    symtable_libm,
    symtable_libc,
    NULL,
};
