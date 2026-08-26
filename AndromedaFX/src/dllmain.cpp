#include "runtime/PluginRuntime.h"

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        Andromeda::Runtime::PluginRuntime::Instance().Initialize(module);
    }
    else if (reason == DLL_PROCESS_DETACH) {
        Andromeda::Runtime::PluginRuntime::Instance().Shutdown();
    }
    return TRUE;
}