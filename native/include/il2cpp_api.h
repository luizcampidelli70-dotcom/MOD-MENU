#pragma once
#include <cstdint>
#include <cstddef>

struct Il2CppDomain;
struct Il2CppAssembly;
struct Il2CppImage;
struct Il2CppClass;
struct MethodInfo;
struct Il2CppObject;
struct Il2CppString;

struct Vector3 {
    float x, y, z;
};

struct Quaternion {
    float x, y, z, w;
};

namespace Il2Cpp {
    bool Init();

    Il2CppDomain* DomainGet();
    const Il2CppAssembly** DomainGetAssemblies(Il2CppDomain* domain, size_t* size);
    const Il2CppImage* AssemblyGetImage(const Il2CppAssembly* assembly);
    const char* ImageGetName(const Il2CppImage* image);
    const Il2CppImage* GetImageByName(const char* name);

    Il2CppClass* ClassFromName(const Il2CppImage* image, const char* namespaze, const char* name);
    const MethodInfo* ClassGetMethodFromName(Il2CppClass* klass, const char* name, int argsCount);
    void* GetMethodPointer(const char* imageName, const char* namespaze, const char* className, const char* methodName, int argsCount);

    Il2CppObject* RuntimeInvoke(const MethodInfo* method, void* obj, void** params, Il2CppObject** exc);
    Il2CppObject* ObjectNew(Il2CppClass* klass);
    Il2CppString* StringNew(const char* str);
}
