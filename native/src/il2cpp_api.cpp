#include "il2cpp_api.h"
#include <dlfcn.h>
#include <cstring>
#include <android/log.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GooseMod", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "GooseMod", __VA_ARGS__)

namespace {
    using fn_domain_get = Il2CppDomain* (*)();
    using fn_domain_get_assemblies = const Il2CppAssembly** (*)(Il2CppDomain*, size_t*);
    using fn_assembly_get_image = const Il2CppImage* (*)(const Il2CppAssembly*);
    using fn_image_get_name = const char* (*)(const Il2CppImage*);
    using fn_class_from_name = Il2CppClass* (*)(const Il2CppImage*, const char*, const char*);
    using fn_class_get_method = const MethodInfo* (*)(Il2CppClass*, const char*, int);
    using fn_runtime_invoke = Il2CppObject* (*)(const MethodInfo*, void*, void**, Il2CppObject**);
    using fn_object_new = Il2CppObject* (*)(Il2CppClass*);
    using fn_string_new = Il2CppString* (*)(const char*);

    fn_domain_get p_domain_get = nullptr;
    fn_domain_get_assemblies p_domain_get_assemblies = nullptr;
    fn_assembly_get_image p_assembly_get_image = nullptr;
    fn_image_get_name p_image_get_name = nullptr;
    fn_class_from_name p_class_from_name = nullptr;
    fn_class_get_method p_class_get_method = nullptr;
    fn_runtime_invoke p_runtime_invoke = nullptr;
    fn_object_new p_object_new = nullptr;
    fn_string_new p_string_new = nullptr;

    struct MethodInfoStub {
        void* methodPointer;
    };
}

namespace Il2Cpp {
    bool Init() {
        void* handle = dlopen("libil2cpp.so", RTLD_NOW);
        if (!handle) {
            LOGE("Failed to dlopen libil2cpp.so: %s", dlerror());
            return false;
        }
        p_domain_get = reinterpret_cast<fn_domain_get>(dlsym(handle, "il2cpp_domain_get"));
        p_domain_get_assemblies = reinterpret_cast<fn_domain_get_assemblies>(dlsym(handle, "il2cpp_domain_get_assemblies"));
        p_assembly_get_image = reinterpret_cast<fn_assembly_get_image>(dlsym(handle, "il2cpp_assembly_get_image"));
        p_image_get_name = reinterpret_cast<fn_image_get_name>(dlsym(handle, "il2cpp_image_get_name"));
        p_class_from_name = reinterpret_cast<fn_class_from_name>(dlsym(handle, "il2cpp_class_from_name"));
        p_class_get_method = reinterpret_cast<fn_class_get_method>(dlsym(handle, "il2cpp_class_get_method_from_name"));
        p_runtime_invoke = reinterpret_cast<fn_runtime_invoke>(dlsym(handle, "il2cpp_runtime_invoke"));
        p_object_new = reinterpret_cast<fn_object_new>(dlsym(handle, "il2cpp_object_new"));
        p_string_new = reinterpret_cast<fn_string_new>(dlsym(handle, "il2cpp_string_new"));

        return p_domain_get && p_domain_get_assemblies && p_assembly_get_image &&
               p_class_from_name && p_class_get_method;
    }

    Il2CppDomain* DomainGet() { return p_domain_get ? p_domain_get() : nullptr; }

    const Il2CppAssembly** DomainGetAssemblies(Il2CppDomain* domain, size_t* size) {
        return p_domain_get_assemblies ? p_domain_get_assemblies(domain, size) : nullptr;
    }

    const Il2CppImage* AssemblyGetImage(const Il2CppAssembly* assembly) {
        return p_assembly_get_image ? p_assembly_get_image(assembly) : nullptr;
    }

    const char* ImageGetName(const Il2CppImage* image) {
        return p_image_get_name ? p_image_get_name(image) : nullptr;
    }

    const Il2CppImage* GetImageByName(const char* name) {
        Il2CppDomain* domain = DomainGet();
        if (!domain) return nullptr;
        size_t count = 0;
        const Il2CppAssembly** assemblies = DomainGetAssemblies(domain, &count);
        for (size_t i = 0; i < count; ++i) {
            const Il2CppImage* img = AssemblyGetImage(assemblies[i]);
            if (!img) continue;
            const char* imgName = ImageGetName(img);
            if (imgName && std::strcmp(imgName, name) == 0) {
                return img;
            }
        }
        return nullptr;
    }

    Il2CppClass* ClassFromName(const Il2CppImage* image, const char* namespaze, const char* name) {
        return (p_class_from_name && image) ? p_class_from_name(image, namespaze, name) : nullptr;
    }

    const MethodInfo* ClassGetMethodFromName(Il2CppClass* klass, const char* name, int argsCount) {
        return (p_class_get_method && klass) ? p_class_get_method(klass, name, argsCount) : nullptr;
    }

    void* GetMethodPointer(const char* imageName, const char* namespaze, const char* className, const char* methodName, int argsCount) {
        const Il2CppImage* img = GetImageByName(imageName);
        if (!img) return nullptr;
        Il2CppClass* klass = ClassFromName(img, namespaze, className);
        if (!klass) return nullptr;
        const MethodInfo* method = ClassGetMethodFromName(klass, methodName, argsCount);
        if (!method) return nullptr;
        return reinterpret_cast<const MethodInfoStub*>(method)->methodPointer;
    }

    Il2CppObject* RuntimeInvoke(const MethodInfo* method, void* obj, void** params, Il2CppObject** exc) {
        return (p_runtime_invoke && method) ? p_runtime_invoke(method, obj, params, exc) : nullptr;
    }

    Il2CppObject* ObjectNew(Il2CppClass* klass) {
        return (p_object_new && klass) ? p_object_new(klass) : nullptr;
    }

    Il2CppString* StringNew(const char* str) {
        return p_string_new ? p_string_new(str) : nullptr;
    }
}
