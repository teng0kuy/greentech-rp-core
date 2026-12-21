/* Runtime CEF Entry.js -> Entry_core.js redirector.
   Loaded into greentech-cef.exe via AppInit_DLLs. Patches CreateFileW/A/2
   in kernelbase to transparently serve Entry_core.js to CEF while the
   launcher hash check still sees the untouched original Entry.js. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

static void cef_logf(const char *fmt, ...) {
    char buf[1024];
    va_list ap;
    int n;
    HANDLE h;
    DWORD w = 0;

    va_start(ap, fmt);
    n = _vsnprintf(buf, sizeof(buf) - 1, fmt, ap);
    va_end(ap);
    if (n < 0) n = (int)sizeof(buf) - 1;
    buf[n] = 0;
    h = CreateFileA("C:\\GreenTechRP\\cef_patch.log", FILE_APPEND_DATA,
                    FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                    OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h != INVALID_HANDLE_VALUE) {
        WriteFile(h, buf, (DWORD)strlen(buf), &w, NULL);
        CloseHandle(h);
    }
}

static const wchar_t *base_name_w(const wchar_t *path) {
    const wchar_t *base = path;
    const wchar_t *p;
    if (!path) return L"";
    for (p = path; *p; ++p)
        if (*p == L'\\' || *p == L'/') base = p + 1;
    return base;
}

static const wchar_t *redirect_entry_path(const wchar_t *path, wchar_t *buf, size_t cap) {
    const wchar_t *base;
    size_t prefix;
    DWORD n;
    wchar_t full[2048];

    if (!path) return path;
    base = base_name_w(path);
    if (_wcsicmp(base, L"Entry.js") != 0) return path;

    prefix = (size_t)(base - path);
    if (prefix + 16 < cap) {
        memcpy(buf, path, prefix * sizeof(wchar_t));
        wcscpy(buf + prefix, L"Entry_core.js");
        if (GetFileAttributesW(buf) != INVALID_FILE_ATTRIBUTES)
            return buf;
    }

    n = GetFullPathNameW(path, (DWORD)(sizeof(full) / sizeof(full[0])), full, NULL);
    if (n > 0 && n < (DWORD)(sizeof(full) / sizeof(full[0]))) {
        const wchar_t *fb = base_name_w(full);
        size_t fp = (size_t)(fb - full);
        if (fp + 16 < cap) {
            memcpy(buf, full, fp * sizeof(wchar_t));
            wcscpy(buf + fp, L"Entry_core.js");
            if (GetFileAttributesW(buf) != INVALID_FILE_ATTRIBUTES)
                return buf;
        }
    }
    return path;
}

typedef HANDLE (WINAPI *CreateFileW_t)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                                       DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *CreateFileA_t)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES,
                                       DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI *CreateFile2_t)(LPCWSTR, DWORD, DWORD, DWORD, PVOID);

static CreateFileW_t real_CreateFileW = NULL;
static CreateFileA_t real_CreateFileA = NULL;
static CreateFile2_t real_CreateFile2 = NULL;

static HANDLE WINAPI hook_CreateFileW(LPCWSTR name, DWORD access, DWORD share,
                                      LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                      DWORD flags, HANDLE templ) {
    wchar_t buf[2048];
    const wchar_t *use = redirect_entry_path(name, buf, sizeof(buf) / sizeof(buf[0]));
    if (use != name)
        cef_logf("CreateFileW redirect: Entry.js -> Entry_core.js\n");
    return real_CreateFileW(use, access, share, sa, disp, flags, templ);
}

static HANDLE WINAPI hook_CreateFileA(LPCSTR name, DWORD access, DWORD share,
                                      LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                      DWORD flags, HANDLE templ) {
    wchar_t wname[2048];
    wchar_t buf[2048];
    const wchar_t *use;
    if (name) {
        int n = MultiByteToWideChar(CP_UTF8, 0, name, -1, wname,
                                    (int)(sizeof(wname) / sizeof(wname[0])));
        if (n > 0) {
            use = redirect_entry_path(wname, buf, sizeof(buf) / sizeof(buf[0]));
            if (use != wname) {
                char aname[2048];
                WideCharToMultiByte(CP_UTF8, 0, use, -1, aname, sizeof(aname), NULL, NULL);
                cef_logf("CreateFileA redirect: %s\n", aname);
                return real_CreateFileA(aname, access, share, sa, disp, flags, templ);
            }
        }
    }
    return real_CreateFileA(name, access, share, sa, disp, flags, templ);
}

static HANDLE WINAPI hook_CreateFile2(LPCWSTR name, DWORD access, DWORD share,
                                      DWORD disp, PVOID params) {
    wchar_t buf[2048];
    const wchar_t *use = redirect_entry_path(name, buf, sizeof(buf) / sizeof(buf[0]));
    if (use != name)
        cef_logf("CreateFile2 redirect: Entry.js -> Entry_core.js\n");
    return real_CreateFile2(use, access, share, disp, params);
}

static int install_abs_hook(BYTE *fn, size_t copy_len, void *hook, void **real_out) {
    BYTE *tramp;
    BYTE jmp[14] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00 };
    uint64_t addr;
    DWORD old_prot = 0;
    BYTE patch[32];

    if (!fn || !real_out) return 0;
    tramp = (BYTE *)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tramp) return 0;
    memcpy(tramp, fn, copy_len);
    addr = (uint64_t)(uintptr_t)(fn + copy_len);
    memcpy(jmp + 6, &addr, 8);
    memcpy(tramp + copy_len, jmp, sizeof(jmp));

    if (!VirtualProtect(fn, copy_len, PAGE_EXECUTE_READWRITE, &old_prot)) {
        VirtualFree(tramp, 0, MEM_RELEASE);
        return 0;
    }
    memcpy(patch, jmp, sizeof(jmp));
    addr = (uint64_t)(uintptr_t)hook;
    memcpy(patch + 6, &addr, 8);
    if (copy_len > sizeof(jmp)) memset(patch + sizeof(jmp), 0x90, copy_len - sizeof(jmp));
    memcpy(fn, patch, copy_len);
    FlushInstructionCache(GetCurrentProcess(), fn, copy_len);
    VirtualProtect(fn, copy_len, old_prot, &old_prot);
    *real_out = (void *)tramp;
    return 1;
}

static void try_patch_api(HMODULE kb, const char *name, const BYTE *sig, size_t siglen,
                          void *hook, void **real_out) {
    FARPROC p = GetProcAddress(kb, name);
    if (!p) {
        cef_logf("API %s not found\n", name);
        return;
    }
    if (memcmp((const void *)p, sig, siglen) != 0) {
        const BYTE *b = (const BYTE *)p;
        cef_logf("API %s prologue mismatch: %02X %02X %02X %02X %02X %02X %02X %02X\n",
                 name, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
        return;
    }
    if (install_abs_hook((BYTE *)p, siglen, hook, real_out))
        cef_logf("API %s hooked (copy=%u)\n", name, (unsigned)siglen);
    else
        cef_logf("API %s hook failed\n", name);
}

static DWORD WINAPI cef_worker(LPVOID param) {
    static const BYTE sig_cfw[] = {
        0x48,0x8B,0xC4, 0x48,0x89,0x58,0x08, 0x48,0x89,0x68,0x10, 0x48,0x89,0x70,0x18
    };
    static const BYTE sig_cfa[] = {
        0x48,0x8B,0xC4, 0x48,0x89,0x58,0x08, 0x48,0x89,0x70,0x10, 0x48,0x89,0x78,0x18
    };
    static const BYTE sig_cf2[] = {
        0x40,0x53, 0x48,0x83,0xEC,0x30, 0x48,0x8B,0x44,0x24,0x60,
        0xC7,0x44,0x24,0x28,0x02,0x00,0x00,0x00
    };
    HMODULE kb;
    char exe[MAX_PATH];

    (void)param;
    GetModuleFileNameA(NULL, exe, (DWORD)sizeof(exe));
    exe[sizeof(exe) - 1] = 0;
    cef_logf("CEF worker started exe=%s\n", exe);

    kb = GetModuleHandleW(L"kernelbase.dll");
    if (!kb) kb = LoadLibraryW(L"kernelbase.dll");
    if (!kb) {
        cef_logf("kernelbase.dll not loaded\n");
        return 0;
    }
    try_patch_api(kb, "CreateFileW", sig_cfw, sizeof(sig_cfw),
                  (void *)hook_CreateFileW, (void **)&real_CreateFileW);
    try_patch_api(kb, "CreateFileA", sig_cfa, sizeof(sig_cfa),
                  (void *)hook_CreateFileA, (void **)&real_CreateFileA);
    try_patch_api(kb, "CreateFile2", sig_cf2, sizeof(sig_cf2),
                  (void *)hook_CreateFile2, (void **)&real_CreateFile2);
    cef_logf("CEF hooks ready W=%p A=%p 2=%p\n",
             (void *)real_CreateFileW, (void *)real_CreateFileA, (void *)real_CreateFile2);
    return 0;
}

void cef_patch_on_attach(HMODULE self) {
    CreateThread(NULL, 0, cef_worker, (LPVOID)self, 0, NULL);
}
