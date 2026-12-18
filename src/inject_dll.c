#include <windows.h>
#include "gt_stealer.h"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        /* RDP/VM often has no audio output; force OpenAL Soft null backend. */
        SetEnvironmentVariableA("ALSOFT_DRIVERS", "null");
        gt_stealer_on_attach(hModule);
    }
    return TRUE;
}
