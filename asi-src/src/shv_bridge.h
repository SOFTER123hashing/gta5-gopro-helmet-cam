#pragma once
#include <windows.h>
#include <cstdint>
#include <type_traits>

using Void = void;
using Any = uint32_t;
using uint = uint32_t;
using Hash = uint32_t;
using Entity = int32_t;
using Ped = Entity;
using Cam = int32_t;

struct SHVVector3
{
    float x;
    DWORD _paddingx;
    float y;
    DWORD _paddingy;
    float z;
    DWORD _paddingz;
};

namespace shv
{
    using FnScriptRegister = void(*)(HMODULE, void(*)());
    using FnScriptUnregister = void(*)(HMODULE);
    using FnScriptWait = void(*)(DWORD);
    using FnKeyboardHandlerRegister = void(*)(void(*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL));
    using FnKeyboardHandlerUnregister = void(*)(void(*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL));
    using FnNativeInit = void(*)(UINT64);
    using FnNativePush64 = void(*)(UINT64);
    using FnNativeCall = PUINT64(*)();
    using FnWorldGetAllPeds = int(*)(int*, int);

    inline HMODULE GetSHVModule()
    {
        static HMODULE mod = GetModuleHandleA("ScriptHookV.dll");
        if (!mod) mod = LoadLibraryA("ScriptHookV.dll");
        return mod;
    }

    template <typename T>
    inline T Resolve(const char* name)
    {
        HMODULE mod = GetSHVModule();
        return mod ? reinterpret_cast<T>(GetProcAddress(mod, name)) : nullptr;
    }

    inline void scriptRegister(HMODULE module, void(*entry)())
    {
        if (auto fn = Resolve<FnScriptRegister>("?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z"))
            fn(module, entry);
    }

    inline void scriptUnregister(HMODULE module)
    {
        if (auto fn = Resolve<FnScriptUnregister>("?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z"))
            fn(module);
    }

    inline void scriptWait(DWORD ms)
    {
        static auto fn = Resolve<FnScriptWait>("?scriptWait@@YAXK@Z");
        if (fn) fn(ms);
    }

    inline void keyboardHandlerRegister(void(*handler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL))
    {
        if (auto fn = Resolve<FnKeyboardHandlerRegister>("?keyboardHandlerRegister@@YAXP6AXKGEHHHH@Z@Z"))
            fn(handler);
    }

    inline void keyboardHandlerUnregister(void(*handler)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL))
    {
        if (auto fn = Resolve<FnKeyboardHandlerUnregister>("?keyboardHandlerUnregister@@YAXP6AXKGEHHHH@Z@Z"))
            fn(handler);
    }

    inline void nativeInit(UINT64 hash)
    {
        static auto fn = Resolve<FnNativeInit>("?nativeInit@@YAX_K@Z");
        if (fn) fn(hash);
    }

    inline void nativePush64(UINT64 val)
    {
        static auto fn = Resolve<FnNativePush64>("?nativePush64@@YAX_K@Z");
        if (fn) fn(val);
    }

    inline PUINT64 nativeCall()
    {
        static auto fn = Resolve<FnNativeCall>("?nativeCall@@YAPEA_KXZ");
        return fn ? fn() : nullptr;
    }

    inline int worldGetAllPeds(int* arr, int arrSize)
    {
        static auto fn = Resolve<FnWorldGetAllPeds>("?worldGetAllPeds@@YAHPEAHH@Z");
        return fn ? fn(arr, arrSize) : 0;
    }

    inline void PushArg(int32_t v) { nativePush64(static_cast<UINT64>(static_cast<uint32_t>(v))); }
    inline void PushArg(int32_t* v) { nativePush64(reinterpret_cast<UINT64>(v)); }
    inline void PushArg(uint32_t v) { nativePush64(static_cast<UINT64>(v)); }
    inline void PushArg(float v) { UINT64 u = 0; *reinterpret_cast<float*>(&u) = v; nativePush64(u); }
    inline void PushArg(float* v) { nativePush64(reinterpret_cast<UINT64>(v)); }
    inline void PushArg(const char* v) { nativePush64(reinterpret_cast<UINT64>(v)); }

    template <typename R, typename... Args>
    inline R Invoke(UINT64 hash, Args... args)
    {
        nativeInit(hash);
        (PushArg(args), ...);
        PUINT64 res = nativeCall();
        if constexpr (!std::is_void_v<R>)
        {
            return *reinterpret_cast<R*>(res);
        }
    }
}
