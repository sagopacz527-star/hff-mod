#pragma once
#include <android/log.h>
#define MLOG(...) __android_log_print(ANDROID_LOG_INFO, "HFFMod", __VA_ARGS__)
#define MOD_API_VERSION 1

// Loader'in modlara verdigi fonksiyonlar (IL2CPP disa aktarimlari)
struct ModApi {
    int version;
    void* (*find_class)(const char* assembly, const char* ns, const char* name);
    void* (*find_method)(void* klass, const char* name, int argc);
    bool  (*invoke)(void* method, void* obj, void** args); // false: hata
};

// Her mod .so su iki fonksiyonu disa aktarir
typedef bool (*mod_init_t)(const ModApi*);   // bir kez
typedef void (*mod_update_t)();              // her karede (Unity ana thread)
#define MOD_EXPORT extern "C" __attribute__((visibility("default")))
