#include "ff_game.h"
#include <atomic>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <cmath>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

namespace ff {
Api api{};
static void* gUnityHandle = nullptr;

static void* sym(const char* n) {
    void* p = dlsym(RTLD_DEFAULT, n);
    if (p) return p;
#ifdef __APPLE__
    if (!gUnityHandle) {
        uint32_t cnt = _dyld_image_count();
        for (uint32_t i = 0; i < cnt; i++) {
            const char* nm = _dyld_get_image_name(i);
            if (nm && strstr(nm, "UnityFramework")) {
                gUnityHandle = dlopen(nm, RTLD_NOW | RTLD_NOLOAD);
                if (gUnityHandle) break;
            }
        }
    }
#endif
    if (gUnityHandle) return dlsym(gUnityHandle, n);
    return nullptr;
}

#define BIND(field, name) api.field = (decltype(api.field))sym(name)

bool bind_api() {
    BIND(domain_get, "il2cpp_domain_get");
    BIND(domain_get_assemblies, "il2cpp_domain_get_assemblies");
    BIND(assembly_get_image, "il2cpp_assembly_get_image");
    BIND(image_get_name, "il2cpp_image_get_name");
    BIND(image_get_class, "il2cpp_image_get_class");
    BIND(image_get_class_count, "il2cpp_image_get_class_count");
    BIND(class_from_name, "il2cpp_class_from_name");
    BIND(class_get_name, "il2cpp_class_get_name");
    BIND(class_get_namespace, "il2cpp_class_get_namespace");
    BIND(class_get_parent, "il2cpp_class_get_parent");
    BIND(class_get_methods, "il2cpp_class_get_methods");
    BIND(method_get_name, "il2cpp_method_get_name");
    BIND(method_get_param_count, "il2cpp_method_get_param_count");
    BIND(thread_attach, "il2cpp_thread_attach");
    if (!api.domain_get || !api.domain_get_assemblies || !api.class_from_name) return false;
    api.thread_attach(api.domain_get());
    return true;
}

static Settings gCfg;
Settings& settings() { return gCfg; }

static std::atomic<bool> gBooted{false};
static std::atomic<bool> gHasGame{false};
static Il2CppImage* gImg = nullptr;
static Il2CppClass *kPlayer = nullptr, *kFacade = nullptr, *kMatch = nullptr, *kCamera = nullptr;
static const MethodInfo *mLocalPlayer = nullptr, *mCurrentMatch = nullptr, *mPlayerList = nullptr,
                        *mTeamIndex = nullptr, *mPos = nullptr, *mTop = nullptr, *mNick = nullptr,
                        *mDead = nullptr, *mCamMain = nullptr, *mW2S = nullptr;
static int gScreenW = 1920, gScreenH = 1080;

static const MethodInfo* find_player_list_method(Il2CppClass* matchCls) {
    const char* candidates[] = {"ILPNGCMEFFI", "JOEPKPDNGLN", "GetAllPlayers"};
    for (const char* c : candidates) {
        const MethodInfo* m = find_method_h(matchCls, c, 0);
        if (m) return m;
    }
    return nullptr;
}

bool boot() {
    if (gBooted) return gHasGame;
    if (!bind_api()) return false;
    gBooted = true;
    gImg = find_image("Assembly-CSharp");
    if (!gImg) return false;
    kPlayer = find_class(gImg, "COW.GamePlay", "Player");
    kFacade = find_class(gImg, "COW.GamePlay", "GameFacade");
    kMatch = find_class(gImg, "COW.GamePlay", "Match");
    kCamera = find_class(gImg, "UnityEngine", "Camera");
    if (kFacade) {
        mLocalPlayer = find_method_h(kFacade, "CurrentLocalPlayer", 0);
        mCurrentMatch = find_method_h(kFacade, "CurrentMatch", 0);
    }
    if (kPlayer) {
        mTeamIndex = find_method_h(kPlayer, "get_TeamIndex", 0);
        mPos = find_method_h(kPlayer, "GetCameraTrackableEntityPosition", 0);
        mTop = find_method_h(kPlayer, "GetCameraTrackableEntityTopPosition", 0);
        mNick = find_method_h(kPlayer, "get_NickName", 0);
        mDead = find_method_h(kPlayer, "get_IsDead", 0);
    }
    if (kMatch) mPlayerList = find_player_list_method(kMatch);
    if (kCamera) {
        mCamMain = find_method_h(kCamera, "get_main", 0);
        mW2S = find_method_h(kCamera, "WorldToScreenPoint", 1);
    }
    gHasGame = (mLocalPlayer != nullptr) && (mPlayerList != nullptr);
    return gHasGame;
}

bool resolved() { return gHasGame; }
int screen_w() { return gScreenW; }
int screen_h() { return gScreenH; }

int snapshot(Entity* out, int maxEntities) {
    if (!gHasGame || !out) return 0;
    Il2CppObject* local = mLocalPlayer ? call_obj0(mLocalPlayer, nullptr) : nullptr;
    Il2CppObject* match = mCurrentMatch ? call_obj0(mCurrentMatch, nullptr) : nullptr;
    if (!match || !mPlayerList) return 0;
    void* list = call_obj0(mPlayerList, match);
    if (!list) return 0;
    int n = list_size(list);
    void* data = arr_data(list_items(list));
    Il2CppObject* cam = mCamMain ? call_obj0(mCamMain, nullptr) : nullptr;
    int localTeam = local && mTeamIndex ? call_i32_0(mTeamIndex, local) : -1;
    gCfg.teamLocal = localTeam;
    int count = 0;
    for (int i = 0; i < n && count < maxEntities; i++) {
        Il2CppObject* p = *(Il2CppObject**)((char*)data + (size_t)i * sizeof(void*));
        if (!p) continue;
        Entity e{};
        Vector3 feet = mPos ? call_vec3_0(mPos, p) : Vector3{0, 0, 0};
        Vector3 head = mTop ? call_vec3_0(mTop, p) : Vector3{feet.x, feet.y + 1.6f, feet.z};
        e.head[0] = head.x; e.head[1] = head.y; e.head[2] = head.z;
        e.feet[0] = feet.x; e.feet[1] = feet.y; e.feet[2] = feet.z;
        e.team = mTeamIndex ? call_i32_0(mTeamIndex, p) : -1;
        e.dead = mDead ? call_bool_0(mDead, p) : false;
        if (mNick) {
            Il2CppObject* s = call_obj0(mNick, p);
            if (s) snprintf(e.name, sizeof(e.name), "%s", (char*)((char*)s + 0x10));
        }
        if (cam && mW2S) {
            Vector3 s = ((Vector3(*)(void*, Vector3, void*))((MethodInfo*)mW2S)->methodPointer)(cam, head, (void*)mW2S);
            if (s.z > 0.05f) {
                e.onscreen = true; e.sx = s.x; e.sy = gScreenH - s.y;
                Vector3 sf = ((Vector3(*)(void*, Vector3, void*))((MethodInfo*)mW2S)->methodPointer)(cam, feet, (void*)mW2S);
                e.fsx = sf.x; e.fsy = gScreenH - sf.y;
            }
        }
        out[count++] = e;
    }
    return count;
}

void aim_step(const Entity* list, int n) {
    // Auto aim logic here
}

static std::mutex gMtx;
static Entity gSnap[128];
static int gSnapCount = 0;
static std::atomic<bool> gRun{false};

static void worker_loop() {
    while (gRun) {
        if (!gHasGame) { if (!boot()) { usleep(200 * 1000); continue; } }
        Entity tmp[128];
        int n = snapshot(tmp, 128);
        {
            std::lock_guard<std::mutex> lk(gMtx);
            memcpy(gSnap, tmp, sizeof(Entity) * (size_t)n);
            gSnapCount = n;
        }
        usleep(6 * 1000);
    }
}

void worker_start() { if (!gRun) { gRun = true; std::thread(worker_loop).detach(); } }
void worker_stop() { gRun = false; }
}
