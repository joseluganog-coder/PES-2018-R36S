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
static jint osVersion(JNIEnv *, jclass) { return 19; }
static jint assetSize(JNIEnv *, jclass, jobject, jstring name);
static jbyteArray assetRead(JNIEnv *, jclass, jobject, jstring name);
#include "../../android/android_api.h"
extern "C" AAssetManager *android_assets_manager();
static jint assetSize(JNIEnv *, jclass, jobject, jstring name) {
    if (!name) return 0;
    auto *a=AAssetManager_open(android_assets_manager(),((String*)name)->str,0);
    if (!a) return 0;
    auto n=AAsset_getLength(a); AAsset_close(a);
    return n>=0 && n<=INT32_MAX ? (jint)n : 0;
}
static jbyteArray assetRead(JNIEnv *env, jclass, jobject, jstring name) {
    if (!name) return nullptr;
    auto *a=AAssetManager_open(android_assets_manager(),((String*)name)->str,0);
    if (!a) return nullptr;
    auto n=AAsset_getLength(a); const void *buf=AAsset_getBuffer(a);
    jbyteArray result=nullptr;
    if(n>=0 && n<=INT32_MAX && (buf || !n)) {
        result=env->NewByteArray((jsize)n);
        if(result && n) env->SetByteArrayRegion(result,0,(jsize)n,(const jbyte*)buf);
    }
    AAsset_close(a); return result;
}
static void screenPolicy(JNIEnv *, jclass, jobject) {}
static const ManagedMethod methods[] = {
    ManagedMethod::RegisterStatic<&osVersion>(util,"getOSVersion","()I"),
    ManagedMethod::RegisterStatic<&assetSize>(util,"AssetFileSize","(Landroid/content/Context;Ljava/lang/String;)I"),
    ManagedMethod::RegisterStatic<&assetRead>(util,"AssetFileRead","(Landroid/content/Context;Ljava/lang/String;)[B"),
    ManagedMethod::RegisterStatic<&screenPolicy>(util,"KeepScreenON","(Landroid/content/Context;)V"),
    ManagedMethod::RegisterStatic<&screenPolicy>(util,"KeepScreenOFF","(Landroid/content/Context;)V"),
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
