#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <cmath>
#include <atomic>
#include <android/log.h>
#include "dobby.h"
#include "il2cpp_api.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GooseMod", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "GooseMod", __VA_ARGS__)

namespace {
    // Toggle states controlled by Java UI
    std::atomic<bool> g_immuneShoo{false};
    std::atomic<bool> g_silentSteps{false};
    std::atomic<bool> g_freeCam{false};
    std::atomic<bool> g_freeCam2Noclip{false};
    std::atomic<float> g_gameSpeed{1.0f};
    std::atomic<float> g_camMoveSpeed{0.25f};

    // Pending one-shot actions (executed safely on Unity main thread)
    std::atomic<bool> g_reqDebugHud{false};
    std::atomic<bool> g_reqGlobalHonk{false};
    std::atomic<bool> g_reqRapture{false};
    std::atomic<bool> g_reqUnlockGoals{false};
    std::atomic<bool> g_reqTeleportGooseToCam{false};

    // FreeCam movement vector from UI D-Pad
    std::atomic<float> g_camForward{0.0f};
    std::atomic<float> g_camRight{0.0f};
    std::atomic<float> g_camUp{0.0f};
    std::atomic<float> g_camYawDelta{0.0f};
    std::atomic<float> g_camPitchDelta{0.0f};

    // Saved FreeCam transform
    bool g_freeCamInitialized = false;
    Vector3 g_freeCamPos{0.0f, 5.0f, 0.0f};
    float g_freeCamYaw = 0.0f;
    float g_freeCamPitch = 25.0f;

    // Cached instances
    void* g_gooseInstance = nullptr;
    void* g_gooseHonkerInstance = nullptr;
    void* g_cheatManagerInstance = nullptr;
    void* g_goalManagerInstance = nullptr;
    void* g_cameraManagerInstance = nullptr;
    bool g_noclipApplied = false;

    // UnityEngine function pointers
    using fn_get_main_cam = void* (*)();
    using fn_get_transform = void* (*)(void* component);
    using fn_get_pos = Vector3 (*)(void* transform);
    using fn_set_pos = void (*)(void* transform, Vector3 pos);
    using fn_get_euler = Vector3 (*)(void* transform);
    using fn_set_euler = void (*)(void* transform, Vector3 euler);
    using fn_set_timescale = void (*)(float scale);
    using fn_get_gameobject = void* (*)(void* component);
    using fn_collider_set_enabled = void (*)(void* collider, bool enabled);

    fn_get_main_cam u_get_main_cam = nullptr;
    fn_get_transform u_get_transform = nullptr;
    fn_get_pos u_get_pos = nullptr;
    fn_set_pos u_set_pos = nullptr;
    fn_get_euler u_get_euler = nullptr;
    fn_set_euler u_set_euler = nullptr;
    fn_set_timescale u_set_timescale = nullptr;
    fn_get_gameobject u_get_gameobject = nullptr;
    fn_collider_set_enabled u_collider_set_enabled = nullptr;

    // Original hooked game functions
    void (*orig_Goose_Update)(void* self) = nullptr;
    void (*orig_Goose_Shoo)(void* self, void* arg) = nullptr;
    void (*orig_Goose_Drop)(void* self, bool arg) = nullptr;
    bool (*orig_GooseBeak_Blocked)(void* self) = nullptr;
    bool (*orig_GooseFoot_Silenced)(void* self) = nullptr;
    void (*orig_CameraManager_LateUpdate)(void* self) = nullptr;
    void (*orig_GameSpeed_Update)(void* self) = nullptr;
    void (*orig_Honker_Update)(void* self) = nullptr;
    void (*orig_Cheat_Update)(void* self) = nullptr;
    void (*orig_GoalMgr_Update)(void* self) = nullptr;

    // One-shot methods
    void (*fn_DebugHud_Create)() = nullptr;
    void (*fn_Honker_PlayGlobal)(void* self) = nullptr;
    void (*fn_Cheat_Rapture)(void* self) = nullptr;
    void (*fn_GoalMgr_UnlockMenu)(void* self) = nullptr;
    void (*fn_GoalMgr_UnlockExtra)(void* self) = nullptr;

    void ApplyGooseNoclip(void* goose, bool enableNoclip) {
        if (!goose || !u_get_gameobject) return;
        // Toggle Collider on the Goose object via UnityEngine.GameObject::GetComponentsInChildren
        const Il2CppImage* coreImg = Il2Cpp::GetImageByName("UnityEngine.CoreModule.dll");
        const Il2CppImage* physImg = Il2Cpp::GetImageByName("UnityEngine.PhysicsModule.dll");
        if (!coreImg || !physImg) return;

        Il2CppClass* goClass = Il2Cpp::ClassFromName(coreImg, "UnityEngine", "GameObject");
        Il2CppClass* colClass = Il2Cpp::ClassFromName(physImg, "UnityEngine", "Collider");
        if (!goClass || !colClass) return;

        // Use GetComponent<Collider> / Collider::set_enabled via Il2Cpp::GetMethodPointer
        if (!u_collider_set_enabled) {
            u_collider_set_enabled = reinterpret_cast<fn_collider_set_enabled>(
                Il2Cpp::GetMethodPointer("UnityEngine.PhysicsModule.dll", "UnityEngine", "Collider", "set_enabled", 1)
            );
        }
        using fn_get_comp = void* (*)(void* go, Il2CppObject* type);
        // Fallback: use Component::GetComponent(Type) if needed, or Rigidbody::set_detectCollisions
        using fn_rb_set_detect = void (*)(void* rb, bool detect);
        using fn_rb_set_kinematic = void (*)(void* rb, bool kinematic);
        auto rb_detect = reinterpret_cast<fn_rb_set_detect>(
            Il2Cpp::GetMethodPointer("UnityEngine.PhysicsModule.dll", "UnityEngine", "Rigidbody", "set_detectCollisions", 1)
        );
        auto rb_kinematic = reinterpret_cast<fn_rb_set_kinematic>(
            Il2Cpp::GetMethodPointer("UnityEngine.PhysicsModule.dll", "UnityEngine", "Rigidbody", "set_isKinematic", 1)
        );

        // Locate Rigidbody attached to Goose via UnityEngine.Component::GetComponent(string)
        using fn_get_comp_str = void* (*)(void* comp, Il2CppString* typeName);
        auto get_comp_str = reinterpret_cast<fn_get_comp_str>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Component", "GetComponent", 1)
        );
        if (get_comp_str) {
            void* rb = get_comp_str(goose, Il2Cpp::StringNew("Rigidbody"));
            if (rb) {
                if (rb_detect) rb_detect(rb, !enableNoclip);
                if (rb_kinematic) rb_kinematic(rb, enableNoclip);
            }
            void* col = get_comp_str(goose, Il2Cpp::StringNew("Collider"));
            if (col && u_collider_set_enabled) {
                u_collider_set_enabled(col, !enableNoclip);
            }
        }
    }

    void hook_Goose_Update(void* self) {
        g_gooseInstance = self;

        if (g_reqDebugHud.exchange(false) && fn_DebugHud_Create) {
            fn_DebugHud_Create();
        }

        if (g_freeCam2Noclip.load() != g_noclipApplied) {
            g_noclipApplied = g_freeCam2Noclip.load();
            ApplyGooseNoclip(self, g_noclipApplied);
        }

        if (g_reqTeleportGooseToCam.exchange(false) && u_get_transform && u_set_pos && g_freeCamInitialized) {
            void* gooseTf = u_get_transform(self);
            if (gooseTf) {
                u_set_pos(gooseTf, g_freeCamPos);
            }
        }

        // In FreeCam 2.0, move the goose along with the free camera through walls
        if (g_freeCam2Noclip.load() && u_get_transform && u_set_pos && g_freeCamInitialized) {
            void* gooseTf = u_get_transform(self);
            if (gooseTf) {
                Vector3 target = g_freeCamPos;
                target.y -= 1.2f;
                u_set_pos(gooseTf, target);
            }
        }

        if (orig_Goose_Update) orig_Goose_Update(self);
    }

    void hook_Goose_Shoo(void* self, void* arg) {
        if (g_immuneShoo.load()) return;
        if (orig_Goose_Shoo) orig_Goose_Shoo(self, arg);
    }

    void hook_Goose_Drop(void* self, bool arg) {
        if (g_immuneShoo.load()) return;
        if (orig_Goose_Drop) orig_Goose_Drop(self, arg);
    }

    bool hook_GooseBeak_Blocked(void* self) {
        if (g_immuneShoo.load()) return false;
        return orig_GooseBeak_Blocked ? orig_GooseBeak_Blocked(self) : false;
    }

    bool hook_GooseFoot_Silenced(void* self) {
        if (g_silentSteps.load()) return true;
        return orig_GooseFoot_Silenced ? orig_GooseFoot_Silenced(self) : false;
    }

    void hook_CameraManager_LateUpdate(void* self) {
        g_cameraManagerInstance = self;

        if (!g_freeCam.load() && !g_freeCam2Noclip.load()) {
            g_freeCamInitialized = false;
            if (orig_CameraManager_LateUpdate) orig_CameraManager_LateUpdate(self);
            return;
        }

        if (!u_get_main_cam || !u_get_transform || !u_get_pos || !u_set_pos || !u_get_euler || !u_set_euler) {
            if (orig_CameraManager_LateUpdate) orig_CameraManager_LateUpdate(self);
            return;
        }

        void* mainCam = u_get_main_cam();
        if (!mainCam) return;
        void* camTf = u_get_transform(mainCam);
        if (!camTf) return;

        if (!g_freeCamInitialized) {
            g_freeCamPos = u_get_pos(camTf);
            Vector3 euler = u_get_euler(camTf);
            g_freeCamPitch = euler.x;
            g_freeCamYaw = euler.y;
            g_freeCamInitialized = true;
        }

        g_freeCamYaw += g_camYawDelta.exchange(0.0f);
        g_freeCamPitch += g_camPitchDelta.exchange(0.0f);
        if (g_freeCamPitch > 89.0f) g_freeCamPitch = 89.0f;
        if (g_freeCamPitch < -89.0f) g_freeCamPitch = -89.0f;

        float radYaw = g_freeCamYaw * 3.14159265f / 180.0f;
        float fwdX = std::sin(radYaw);
        float fwdZ = std::cos(radYaw);
        float rightX = std::cos(radYaw);
        float rightZ = -std::sin(radYaw);

        float spd = g_camMoveSpeed.load();
        float f = g_camForward.load();
        float r = g_camRight.load();
        float u = g_camUp.load();

        g_freeCamPos.x += (fwdX * f + rightX * r) * spd;
        g_freeCamPos.z += (fwdZ * f + rightZ * r) * spd;
        g_freeCamPos.y += u * spd;

        u_set_pos(camTf, g_freeCamPos);
        u_set_euler(camTf, Vector3{g_freeCamPitch, g_freeCamYaw, 0.0f});
        // Skip orig_CameraManager_LateUpdate so the camera stays free!
    }

    void hook_GameSpeed_Update(void* self) {
        if (orig_GameSpeed_Update) orig_GameSpeed_Update(self);
        float targetSpeed = g_gameSpeed.load();
        if (u_set_timescale && std::fabs(targetSpeed - 1.0f) > 0.01f) {
            u_set_timescale(targetSpeed);
        }
    }

    void hook_Honker_Update(void* self) {
        g_gooseHonkerInstance = self;
        if (g_reqGlobalHonk.exchange(false) && fn_Honker_PlayGlobal) {
            fn_Honker_PlayGlobal(self);
        }
        if (orig_Honker_Update) orig_Honker_Update(self);
    }

    void hook_Cheat_Update(void* self) {
        g_cheatManagerInstance = self;
        if (g_reqRapture.exchange(false) && fn_Cheat_Rapture) {
            fn_Cheat_Rapture(self);
        }
        if (orig_Cheat_Update) orig_Cheat_Update(self);
    }

    void hook_GoalMgr_Update(void* self) {
        g_goalManagerInstance = self;
        if (g_reqUnlockGoals.exchange(false)) {
            if (fn_GoalMgr_UnlockMenu) fn_GoalMgr_UnlockMenu(self);
            if (fn_GoalMgr_UnlockExtra) fn_GoalMgr_UnlockExtra(self);
        }
        if (orig_GoalMgr_Update) orig_GoalMgr_Update(self);
    }

    void* InitThread(void*) {
        // Wait for libil2cpp.so to be loaded by Unity
        while (!Il2Cpp::Init()) {
            usleep(200000);
        }

        // Wait for Assembly-CSharp.dll to register
        while (!Il2Cpp::GetImageByName("Assembly-CSharp.dll")) {
            usleep(200000);
        }

        LOGI("IL2CPP & Assembly-CSharp.dll ready! Resolving methods...");

        // Resolve UnityEngine CoreModule helpers
        u_get_main_cam = reinterpret_cast<fn_get_main_cam>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Camera", "get_main", 0));
        u_get_transform = reinterpret_cast<fn_get_transform>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Component", "get_transform", 0));
        u_get_gameobject = reinterpret_cast<fn_get_gameobject>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Component", "get_gameObject", 0));
        u_get_pos = reinterpret_cast<fn_get_pos>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Transform", "get_position", 0));
        u_set_pos = reinterpret_cast<fn_set_pos>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Transform", "set_position", 1));
        u_get_euler = reinterpret_cast<fn_get_euler>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Transform", "get_eulerAngles", 0));
        u_set_euler = reinterpret_cast<fn_set_euler>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Transform", "set_eulerAngles", 1));
        u_set_timescale = reinterpret_cast<fn_set_timescale>(
            Il2Cpp::GetMethodPointer("UnityEngine.CoreModule.dll", "UnityEngine", "Time", "set_timeScale", 1));

        // Resolve one-shot game methods
        fn_DebugHud_Create = reinterpret_cast<void (*)()>(
            Il2Cpp::GetMethodPointer("Assembly-CSharp.dll", "Mobile", "GooseDebugHud", "Create", 0));
        fn_Honker_PlayGlobal = reinterpret_cast<void (*)(void*)>(
            Il2Cpp::GetMethodPointer("Assembly-CSharp.dll", "", "GooseHonker", "PlayGlobalHonk", 0));
        fn_Cheat_Rapture = reinterpret_cast<void (*)(void*)>(
            Il2Cpp::GetMethodPointer("Assembly-CSharp.dll", "", "CheatManager", "Rapture", 0));
        fn_GoalMgr_UnlockMenu = reinterpret_cast<void (*)(void*)>(
            Il2Cpp::GetMethodPointer("Assembly-CSharp.dll", "", "GoalManager", "UnlockGoalMenu", 0));
        fn_GoalMgr_UnlockExtra = reinterpret_cast<void (*)(void*)>(
            Il2Cpp::GetMethodPointer("Assembly-CSharp.dll", "", "GoalManager", "UnlockExtraGoals", 0));

        // Install Dobby hooks
        auto installHook = [](const char* ns, const char* cls, const char* method, int args, void* detour, void** orig) {
            void* target = Il2Cpp::GetMethodPointer("Assembly-CSharp.dll", ns, cls, method, args);
            if (target) {
                DobbyHook(target, detour, orig);
                LOGI("Hooked %s.%s::%s", ns, cls, method);
            } else {
                LOGE("Could not find %s.%s::%s", ns, cls, method);
            }
        };

        installHook("", "Goose", "Update", 0, (void*)hook_Goose_Update, (void**)&orig_Goose_Update);
        installHook("", "Goose", "Shoo", 1, (void*)hook_Goose_Shoo, (void**)&orig_Goose_Shoo);
        installHook("", "Goose", "Drop", 1, (void*)hook_Goose_Drop, (void**)&orig_Goose_Drop);
        installHook("", "GooseBeak", "get_isBlockedDueToShoo", 0, (void*)hook_GooseBeak_Blocked, (void**)&orig_GooseBeak_Blocked);
        installHook("", "GooseFoot", "get_silenced", 0, (void*)hook_GooseFoot_Silenced, (void**)&orig_GooseFoot_Silenced);
        installHook("", "CameraManager", "LateUpdate", 0, (void*)hook_CameraManager_LateUpdate, (void**)&orig_CameraManager_LateUpdate);
        installHook("", "GameSpeedManager", "Update", 0, (void*)hook_GameSpeed_Update, (void**)&orig_GameSpeed_Update);
        installHook("", "GooseHonker", "Update", 0, (void*)hook_Honker_Update, (void**)&orig_Honker_Update);
        installHook("", "CheatManager", "Update", 0, (void*)hook_Cheat_Update, (void**)&orig_Cheat_Update);
        installHook("", "GoalManager", "Update", 0, (void*)hook_GoalMgr_Update, (void**)&orig_GoalMgr_Update);

        return nullptr;
    }
}

extern "C" {
    JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
        pthread_t ptid;
        pthread_create(&ptid, nullptr, InitThread, nullptr);
        return JNI_VERSION_1_6;
    }

    JNIEXPORT void JNICALL Java_com_goosemod_MenuService_nativeSetToggle(JNIEnv*, jobject, jint id, jboolean enabled) {
        switch (id) {
            case 1: g_immuneShoo.store(enabled); break;
            case 2: g_silentSteps.store(enabled); break;
            case 3: g_freeCam.store(enabled); break;
            case 4: g_freeCam2Noclip.store(enabled); break;
            default: break;
        }
    }

    JNIEXPORT void JNICALL Java_com_goosemod_MenuService_nativeSetSpeed(JNIEnv*, jobject, jfloat speed) {
        g_gameSpeed.store(speed);
        if (u_set_timescale) u_set_timescale(speed);
    }

    JNIEXPORT void JNICALL Java_com_goosemod_MenuService_nativeTriggerAction(JNIEnv*, jobject, jint id) {
        switch (id) {
            case 1: g_reqDebugHud.store(true); break;
            case 2: g_reqGlobalHonk.store(true); break;
            case 3: g_reqRapture.store(true); break;
            case 4: g_reqUnlockGoals.store(true); break;
            case 5: g_reqTeleportGooseToCam.store(true); break;
            default: break;
        }
    }

    JNIEXPORT void JNICALL Java_com_goosemod_MenuService_nativeSetCameraInput(JNIEnv*, jobject, jfloat fwd, jfloat right, jfloat up, jfloat yawDelta, jfloat pitchDelta) {
        g_camForward.store(fwd);
        g_camRight.store(right);
        g_camUp.store(up);
        if (yawDelta != 0.0f) g_camYawDelta.store(yawDelta);
        if (pitchDelta != 0.0f) g_camPitchDelta.store(pitchDelta);
    }
}
