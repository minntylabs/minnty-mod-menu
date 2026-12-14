// Script Hook V binding, resolved at run time. Replaces the SDK's main.h, whose
// import library only works with Microsoft's compiler.
#pragma once
#include <windows.h>

namespace shv {

using ScriptMain = void (*)();
using KeyboardHandler = void (*)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended,
                                 BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);

inline void (*registerScript)(HMODULE, ScriptMain);
inline void (*unregisterScript)(HMODULE);
inline void (*registerKeyboardHandler)(KeyboardHandler);
inline void (*unregisterKeyboardHandler)(KeyboardHandler);
inline void (*wait)(DWORD);
inline int (*getAllVehicles)(int *handles, int capacity);
inline int (*getAllPeds)(int *handles, int capacity);
inline void (*nativeInit)(UINT64);
inline void (*nativePush)(UINT64);
inline UINT64 *(*nativeCall)();

template <typename Fn>
bool resolve(HMODULE dll, Fn &fn, const char *name) {
    fn = reinterpret_cast<Fn>(GetProcAddress(dll, name));
    return fn != nullptr;
}

inline bool load() {
    // LoadLibrary, not GetModuleHandle: ASIs can load before ScriptHookV.dll.
    HMODULE dll = LoadLibraryA("ScriptHookV.dll");
    return dll
        && resolve(dll, registerScript, "?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z")
        && resolve(dll, unregisterScript, "?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z")
        && resolve(dll, registerKeyboardHandler, "?keyboardHandlerRegister@@YAXP6AXKGEHHHH@Z@Z")
        && resolve(dll, unregisterKeyboardHandler, "?keyboardHandlerUnregister@@YAXP6AXKGEHHHH@Z@Z")
        && resolve(dll, wait, "?scriptWait@@YAXK@Z")
        && resolve(dll, getAllVehicles, "?worldGetAllVehicles@@YAHPEAHH@Z")
        && resolve(dll, getAllPeds, "?worldGetAllPeds@@YAHPEAHH@Z")
        && resolve(dll, nativeInit, "?nativeInit@@YAX_K@Z")
        && resolve(dll, nativePush, "?nativePush64@@YAX_K@Z")
        && resolve(dll, nativeCall, "?nativeCall@@YAPEA_KXZ");
}

} // namespace shv
