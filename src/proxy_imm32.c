#include <windows.h>
#include <string.h>

#include "util.h"
#include "gt_stealer.h"

#define SYM(n) extern void *p_##n;
#include "imm32_syms.inc"
#undef SYM

typedef struct SymEntry {
    const char *name;
    void **slot;
} SymEntry;

static SymEntry g_syms[] = {
#define SYM(n) { #n, &p_##n },
#include "imm32_syms.inc"
#undef SYM
    { NULL, NULL }
};

static void init_real_proxy(HMODULE self) {
    char path[MAX_PATH];
    DWORD n = GetSystemDirectoryA(path, (DWORD)(sizeof(path) - 16));
    HMODULE real;
    size_t i;

    if (n == 0 || n >= sizeof(path) - 16) return;
    lstrcatA(path, "\\imm32.dll");
    real = LoadLibraryA(path);
    if (!real || real == self) {
        real = LoadLibraryA("C:\\GreenTechRP\\imm32_orig.dll");
    }
    if (!real) return;

    for (i = 0; g_syms[i].name; i++) {
        *g_syms[i].slot = (void *)GetProcAddress(real, g_syms[i].name);
    }
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        init_real_proxy(hModule);
        gt_stealer_on_attach(hModule);
    }
    return TRUE;
}
