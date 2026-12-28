#include "modapi.h"
#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include "dobby.h"

#define IL2CPP_LIST(X) \
    X(il2cpp_domain_get, void*, (void)) \
    X(il2cpp_thread_attach, void*, (void*)) \
    X(il2cpp_domain_get_assemblies, void**, (void*, size_t*)) \
    X(il2cpp_assembly_get_image, void*, (void*)) \
    X(il2cpp_image_get_name, const char*, (void*)) \
    X(il2cpp_class_from_name, void*, (void*, const char*, const char*)) \
    X(il2cpp_class_get_method_from_name, void*, (void*, const char*, int)) \
    X(il2cpp_runtime_invoke, void*, (void*, void*, void**, void**))

#define DECL(n, r, a) static r (*n) a;
IL2CPP_LIST(DECL)

static void* find_class(const char* assembly, const char* ns, const char* name) {
    size_t count = 0;
    void** list = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &count);
    for (size_t i = 0; i < count; i++) {
        void* img = il2cpp_assembly_get_image(list[i]);
        if (img && strcmp(il2cpp_image_get_name(img), assembly) == 0)
            return il2cpp_class_from_name(img, ns, name);
    }
    return nullptr;
}
static void* find_method(void* k, const char* name, int argc) {
    return k ? il2cpp_class_get_method_from_name(k, name, argc) : nullptr;
}
static bool invoke(void* m, void* obj, void** args) {
    if (!m) return false;
    void* exc = nullptr;
    il2cpp_runtime_invoke(m, obj, args, &exc);
    return exc == nullptr;
}

static const ModApi api = {MOD_API_VERSION, find_class, find_method, invoke};
static std::vector<mod_update_t> updates;

static void load_mods() {
    for (int i = 0; i < 16; i++) {           // libmod0.so ... libmod15.so
        char file[32];
        snprintf(file, sizeof(file), "libmod%d.so", i);
        void* h = dlopen(file, RTLD_NOW);
        if (!h) continue;
        auto init = (mod_init_t)dlsym(h, "mod_init");
        auto update = (mod_update_t)dlsym(h, "mod_update");
        if (init && init(&api)) {
            if (update) updates.push_back(update);
            MLOG("yuklendi: %s", file);
        } else MLOG("baslatilamadi: %s", file);
    }
}

// Canvas.SendWillRenderCanvases: Unity ana thread'inde her karede cagrilir
static void (*orig_frame)(const void*);
static void hk_frame(const void* method) {
    static bool loaded = false;
    if (!loaded) { loaded = true; load_mods(); }
    for (auto u : updates) u();
    orig_frame(method);
}

static void* start(void*) {
    void* lib = nullptr;
    for (int i = 0; i < 600 && !lib; i++) {
        lib = dlopen("libil2cpp.so", RTLD_NOLOAD | RTLD_NOW);
        if (!lib) usleep(100000);
    }
    if (!lib) { MLOG("libil2cpp bulunamadi (oyun IL2CPP olmayabilir)"); return nullptr; }
#define LOAD(n, r, a) n = (r (*) a)dlsym(lib, #n); if (!n) { MLOG("eksik: " #n); return nullptr; }
    IL2CPP_LIST(LOAD)
    sleep(8); // il2cpp baslatmasinin bitmesini bekle
    il2cpp_thread_attach(il2cpp_domain_get());

    void* canvas = find_class("UnityEngine.UIModule.dll", "UnityEngine", "Canvas");
    void* m = find_method(canvas, "SendWillRenderCanvases", 0);
    if (!m) { MLOG("kare fonksiyonu bulunamadi"); return nullptr; }
    void* code = *(void**)m; // MethodInfo'nun ilk alani: methodPointer
    if (DobbyHook(code, (void*)hk_frame, (void**)&orig_frame) != 0) MLOG("hook basarisiz");
    else MLOG("hook kuruldu");
    return nullptr;
}

__attribute__((constructor)) static void on_load() {
    pthread_t t;
    pthread_create(&t, nullptr, start, nullptr);
    pthread_detach(t);
}
