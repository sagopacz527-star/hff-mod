// Ornek mod: dusuk yercekimi (ay modu)
#include "modapi.h"
struct Vector3 { float x, y, z; };
static const ModApi* api;
static void* setGravity;

MOD_EXPORT bool mod_init(const ModApi* a) {
    if (a->version != MOD_API_VERSION) return false;
    api = a;
    void* physics = api->find_class("UnityEngine.PhysicsModule.dll", "UnityEngine", "Physics");
    setGravity = api->find_method(physics, "set_gravity", 1);
    if (!setGravity) MLOG("set_gravity oyunda yok");
    return setGravity != nullptr;
}
MOD_EXPORT void mod_update() {
    Vector3 g{0.0f, -4.0f, 0.0f}; // normal Unity degeri -9.81
    void* args[] = {&g};
    api->invoke(setGravity, nullptr, args);
}
