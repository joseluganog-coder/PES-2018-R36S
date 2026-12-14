#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <cstdint>
#include <new>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <net/if.h>
#include <sys/syscall.h>
#include <dlfcn.h>
#include "so_util.h"
#include "android_api.h"
#include "libc/bionic_file.h"
extern "C" AAssetManager *android_assets_manager();
extern "C" int pes_asset_read(AAsset *, void *, size_t);
extern "C" int32_t pes_asset_seek(AAsset *, int32_t, int);
static AAssetManager *asset_java(void *, void *) { return android_assets_manager(); }
// Volatile accesses prevent GCC from replacing these loops with libc calls.
static __attribute__((noinline)) void *pes_memcpy(void *d,const void *s,size_t n) {
    auto *out=(volatile unsigned char*)d; auto *in=(const volatile unsigned char*)s;
    for(size_t i=0;i<n;++i) out[i]=in[i]; return d;
}
static __attribute__((noinline)) void *pes_memmove(void *d,const void *s,size_t n) {
    auto *out=(volatile unsigned char*)d; auto *in=(const volatile unsigned char*)s;
    if ((uintptr_t)d>(uintptr_t)s && (uintptr_t)d-(uintptr_t)s<n) { while(n) { --n; out[n]=in[n]; } }
    else for(size_t i=0;i<n;++i) out[i]=in[i]; return d;
}
static __attribute__((noinline)) void *pes_memset(void *d,int c,size_t n) {
    auto *out=(volatile unsigned char*)d; for(size_t i=0;i<n;++i) out[i]=(unsigned char)c; return d;
}
static void pure_virtual() { fprintf(stderr,"PES: pure virtual call\n"); abort(); }
static void *new32(unsigned n) { return ::operator new(n); }
static void delete32(void *p) { ::operator delete(p); }
static void delete_array32(void *p) { ::operator delete[](p); }
static void assertion(const char *file,int line,const char *fn,const char *expr) { fprintf(stderr,"PES assertion: %s:%d %s: %s\n",file,line,fn,expr); abort(); }
static int tid() { return (int)syscall(SYS_gettid); }
static int dir_read(DIR *d,bionic_dirent *out,bionic_dirent **result) {
    if (!d || !out || !result) return EINVAL;
    *result=nullptr; errno=0; auto *e=readdir(d); if (!e) return errno;
    memset(out,0,sizeof(*out)); out->d_ino=e->d_ino; out->d_off=e->d_off; out->d_type=e->d_type; out->d_reclen=sizeof(*out); strncpy(out->d_name,e->d_name,sizeof(out->d_name)-1); *result=out; return 0;
}
// No physical Android sensors: return absence, not fabricated events.
static int sensor_token;
static void *sensor_manager() { return &sensor_token; }
static void *sensor_default(void *,int) { return nullptr; }
static void *sensor_queue(void *,void *,int,void *,void *) { return nullptr; }
static int sensor_op(void *,const void *) { return -EINVAL; }
static int sensor_rate(void *,const void *,int32_t) { return -EINVAL; }
static int sensor_delay(const void *) { return 0; }
static int sensor_destroy(void *,void *) { return -EINVAL; }
static ssize_t sensor_events(void *,void *,size_t) { return -EINVAL; }
#define ENTRY(n,f) {n,reinterpret_cast<uintptr_t>(&f)}
// ARM EABI guard functions use a 32-bit guard. Resolve the host implementation.
static uintptr_t host(const char *name) { return reinterpret_cast<uintptr_t>(dlsym(RTLD_DEFAULT,name)); }
// Resolve the real ARM RTABI entry points, not C++ aggregate-return wrappers.
DynLibFunction symtable_compat[] = {
 ENTRY("memcpy",pes_memcpy), ENTRY("memmove",pes_memmove), ENTRY("memset",pes_memset),
 {"__aeabi_idivmod",host("__aeabi_idivmod")},
 {"__aeabi_uidivmod",host("__aeabi_uidivmod")},
 {"__aeabi_ldivmod",host("__aeabi_ldivmod")},
 {"__aeabi_uldivmod",host("__aeabi_uldivmod")},
 {"__cxa_type_match",host("__cxa_type_match")},
 ENTRY("__cxa_pure_virtual",pure_virtual),
 {"__cxa_guard_acquire",host("__cxa_guard_acquire")},
 {"__cxa_guard_release",host("__cxa_guard_release")},
 {"__cxa_guard_abort",host("__cxa_guard_abort")},
 ENTRY("_Znwj",new32), ENTRY("_ZdlPv",delete32), ENTRY("_ZdaPv",delete_array32),
 ENTRY("__assert2",assertion), ENTRY("gettid",tid), ENTRY("readdir_r",dir_read),
 ENTRY("fcntl",fcntl), ENTRY("if_indextoname",if_indextoname), ENTRY("if_nametoindex",if_nametoindex),
 ENTRY("AAsset_read",pes_asset_read), ENTRY("AAsset_seek",pes_asset_seek), ENTRY("AAssetManager_fromJava",asset_java),
 ENTRY("ASensorManager_getInstance",sensor_manager), ENTRY("ASensorManager_getDefaultSensor",sensor_default),
 ENTRY("ASensorManager_createEventQueue",sensor_queue), ENTRY("ASensorEventQueue_enableSensor",sensor_op),
 ENTRY("ASensorEventQueue_disableSensor",sensor_op), ENTRY("ASensor_getMinDelay",sensor_delay),
 ENTRY("ASensorEventQueue_setEventRate",sensor_rate), ENTRY("ASensorManager_destroyEventQueue",sensor_destroy),
 ENTRY("ASensorEventQueue_getEvents",sensor_events),
 // Host EHABI entry point is experimental for guest exceptions.
 {nullptr,0}
};
