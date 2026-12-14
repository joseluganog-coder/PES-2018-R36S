#include <vector>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <sys/stat.h>
#include <unistd.h>
#include "jni.h"
#include "jni_internals.h"

static Class util;
static std::string data() {
    const char *p = getenv("MINIGORE_DATA_DIR");
    return p && *p ? p : "gamedata";
}
static jobject path(const char *method, const std::string &p) {
    fprintf(stderr, "PES JNI: %s -> %s\n", method, p.c_str());
    return (jobject)new String(p.c_str());
}
static jobject application(JNIEnv *, jclass, jobject) { return path("getApplicationDirectory", data()); }
static jobject cache(JNIEnv *, jclass, jobject) {
    auto p = data()+"/cache"; mkdir(p.c_str(),0755); return path("getCacheDirectory",p);
}
static jobject externalFiles(JNIEnv *, jclass, jobject) { return path("getExternalFilesDirectory",data()); }
static jobject externalStorage(JNIEnv *, jclass, jobject) { return path("getExternalStorageDirectory",data()); }
static jobject expansion(JNIEnv *, jclass, jobject) {
    const char *dir = getenv("PES_OBB_DIR");
    std::string p = dir && *dir ? dir : "obb";
    if (p.back() != '/') p += '/';
    p += "main.302030301.jp.konami.pesam.obb";
    if (access(p.c_str(),R_OK)!=0) fprintf(stderr,"PES JNI: OBB not readable: %s\n",p.c_str());
    return path("getMainExpansionFilePath",p);
}
extern "C" bool pes_asset_exists(const char *);
static jboolean exists(JNIEnv *, jclass, jobject, jstring name) {
    return name && pes_asset_exists(((String*)name)->str) ? JNI_TRUE : JNI_FALSE;
}
static const ManagedMethod methods[] = {
    ManagedMethod::RegisterStatic<&exists>(util,"isExistAssetFile","(Landroid/content/Context;Ljava/lang/String;)Z"),
    ManagedMethod::RegisterStatic<&application>(util,"getApplicationDirectory","(Landroid/content/Context;)Ljava/lang/String;"),
    ManagedMethod::RegisterStatic<&cache>(util,"getCacheDirectory","(Landroid/content/Context;)Ljava/lang/String;"),
    ManagedMethod::RegisterStatic<&externalFiles>(util,"getExternalFilesDirectory","(Landroid/content/Context;)Ljava/lang/String;"),
    ManagedMethod::RegisterStatic<&externalStorage>(util,"getExternalStorageDirectory","(Landroid/content/Context;)Ljava/lang/String;"),
    ManagedMethod::RegisterStatic<&expansion>(util,"getMainExpansionFilePath","(Landroid/content/Context;)Ljava/lang/String;"),
    {NULL}
};
static const int registered = [](){
    util = Class{"jp/konami/AndroidUtil","AndroidUtil",methods,nullptr,nullptr,0};
    return ClassRegistry::register_class(util);
}();
