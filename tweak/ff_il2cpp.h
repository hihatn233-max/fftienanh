#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <dlfcn.h>

namespace ff {

struct Vector3 { float x, y, z; };
struct Quaternion { float x, y, z, w; };

struct Il2CppClass;
struct Il2CppObject;
struct MethodInfo { void* methodPointer; void* invoker_method; };
struct FieldInfo;
struct Il2CppImage;
struct Il2CppAssembly;
struct Il2CppDomain;
struct Il2CppString;
struct Il2CppType;

struct Api {
    Il2CppDomain*   (*domain_get)();
    const Il2CppAssembly** (*domain_get_assemblies)(Il2CppDomain*, size_t*);
    Il2CppImage*    (*assembly_get_image)(const Il2CppAssembly*);
    const char*     (*image_get_name)(const Il2CppImage*);
    size_t          (*image_get_class_count)(const Il2CppImage*);
    Il2CppClass*    (*image_get_class)(const Il2CppImage*, size_t);
    Il2CppClass*    (*class_from_name)(const Il2CppImage*, const char*, const char*);
    const char*     (*class_get_name)(Il2CppClass*);
    const char*     (*class_get_namespace)(Il2CppClass*);
    Il2CppClass*    (*class_get_parent)(Il2CppClass*);
    const MethodInfo* (*class_get_methods)(Il2CppClass*, void**);
    const MethodInfo* (*class_get_method_from_name)(Il2CppClass*, const char*, int);
    const char*     (*method_get_name)(const MethodInfo*);
    uint32_t        (*method_get_param_count)(const MethodInfo*);
    const Il2CppType* (*method_get_param)(const MethodInfo*, uint32_t);
    const Il2CppType* (*method_get_return_type)(const MethodInfo*);
    char*           (*type_get_name)(const Il2CppType*);
    FieldInfo*      (*class_get_field_from_name)(Il2CppClass*, const char*);
    const FieldInfo* (*class_get_fields)(Il2CppClass*, void**);
    const char*     (*field_get_name)(FieldInfo*);
    const Il2CppType* (*field_get_type)(FieldInfo*);
    size_t          (*field_get_offset)(FieldInfo*);
    void            (*field_get_value)(Il2CppObject*, FieldInfo*, void*);
    void            (*field_set_value)(Il2CppObject*, FieldInfo*, void*);
    void            (*field_static_get_value)(FieldInfo*, void*);
    Il2CppClass*    (*object_get_class)(Il2CppObject*);
    Il2CppObject*   (*object_new)(Il2CppClass*);
    void            (*runtime_class_init)(Il2CppClass*);
    Il2CppString*   (*string_new)(const char*);
    const char*     (*string_chars)(Il2CppString*);
    int32_t         (*string_length)(Il2CppString*);
    Il2CppObject*   (*thread_attach)(Il2CppDomain*);
    void            (*gc_disable)();
    void            (*free)(void*);
};

extern Api api;
bool bind_api();

inline Il2CppImage* find_image(const char* needle) {
    if (!api.domain_get || !api.domain_get_assemblies) return nullptr;
    size_t n = 0;
    const Il2CppAssembly** asms = api.domain_get_assemblies(api.domain_get(), &n);
    if (!asms) return nullptr;
    for (size_t i = 0; i < n; i++) {
        Il2CppImage* img = api.assembly_get_image(asms[i]);
        if (!img || !api.image_get_name) continue;
        const char* nm = api.image_get_name(img);
        if (nm && strstr(nm, needle)) return img;
    }
    return nullptr;
}

inline Il2CppClass* find_class(Il2CppImage* img, const char* ns, const char* name) {
    if (!img || !api.class_from_name) return nullptr;
    return api.class_from_name(img, ns, name);
}

inline std::vector<const MethodInfo*> methods_of(Il2CppClass* k) {
    std::vector<const MethodInfo*> out;
    if (!k || !api.class_get_methods) return out;
    void* iter = nullptr;
    const MethodInfo* m = nullptr;
    while ((m = api.class_get_methods(k, &iter)) != nullptr) out.push_back(m);
    return out;
}

inline const MethodInfo* find_method_h(Il2CppClass* k, const char* name, int argc = -1) {
    for (Il2CppClass* c = k; c; c = (api.class_get_parent ? api.class_get_parent(c) : nullptr)) {
        for (const MethodInfo* m : methods_of(c)) {
            const char* mn = api.method_get_name(m);
            if (!mn) continue;
            if (argc >= 0 && (int)api.method_get_param_count(m) != argc) continue;
            if (strcmp(mn, name) == 0) return m;
        }
    }
    return nullptr;
}

inline Il2CppObject* call_obj0(const MethodInfo* m, void* self) {
    return ((Il2CppObject* (*)(void*, const MethodInfo*))m->methodPointer)(self, m);
}
inline int32_t call_i32_0(const MethodInfo* m, void* self) {
    return ((int32_t (*)(void*, const MethodInfo*))m->methodPointer)(self, m);
}
inline bool call_bool_0(const MethodInfo* m, void* self) {
    return ((bool (*)(void*, const MethodInfo*))m->methodPointer)(self, m);
}
inline Vector3 call_vec3_0(const MethodInfo* m, void* self) {
    return ((Vector3 (*)(void*, const MethodInfo*))m->methodPointer)(self, m);
}
inline void* list_items(void* list) { return *(void**)((char*)list + 0x10); }
inline int   list_size(void* list)  { return *(int*)((char*)list + 0x18); }
inline void* arr_data(void* arr)    { return (void*)((char*)arr + 0x20); }

}
