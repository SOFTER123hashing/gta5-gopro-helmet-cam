#include <windows.h>
#include "shv_bridge.h"
#include "script.h"

BOOL APIENTRY DllMain(HMODULE hInstance, DWORD reason, LPVOID lpReserved)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hInstance);
        shv::scriptRegister(hInstance, ScriptMain);
        shv::keyboardHandlerRegister(OnKeyboardMessage);
        break;
    case DLL_PROCESS_DETACH:
        shv::scriptUnregister(hInstance);
        shv::keyboardHandlerUnregister(OnKeyboardMessage);
        break;
    }
    return TRUE;
}
