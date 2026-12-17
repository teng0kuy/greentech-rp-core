#include <windows.h>
#include <stdio.h>
#include <string.h>

struct fake_str {
    char buf[16];
    unsigned long long size;
    unsigned long long cap;
};

static int g_style = 3;
static unsigned int g_id = 0x1337;
static struct fake_str g_input;

/* Fake CDialog::Respond: same 31-byte signature, then epilogue:
   add rsp,0x210; pop rbp; ret */
__attribute__((section(".text"), aligned(16)))
static unsigned char g_fake_fn[0x400] = {
    0x48,0x89,0x5c,0x24,0x10, 0x48,0x89,0x74,0x24,0x18,
    0x48,0x89,0x7c,0x24,0x20, 0x55, 0x48,0x8d,0xac,0x24,
    0xf0,0xfe,0xff,0xff, 0x48,0x81,0xec,0x10,0x02,0x00,0x00,
    0x48,0x81,0xc4,0x10,0x02,0x00,0x00, 0x5d, 0xc3
};

static void wr32(unsigned char *p, long long v) {
    *(int *)p = (int)v;
}

int main(void) {
    DWORD old;
    unsigned char *fn = g_fake_fn;
    HMODULE h;
    int i;

    memset(&g_input, 0, sizeof(g_input));
    strcpy(g_input.buf, "testpass");
    g_input.size = strlen(g_input.buf);
    g_input.cap = 0xF;

    if (!VirtualProtect(fn, sizeof(g_fake_fn), PAGE_EXECUTE_READWRITE, &old)) {
        printf("vprotect fail\n"); return 1;
    }
    /* fn+0x8b: 8b 0d <disp32> -> style */
    fn[0x8B] = 0x8B; fn[0x8C] = 0x0D;
    wr32(fn + 0x8D, (long long)((unsigned char *)&g_style - (fn + 0x8B + 6)));
    /* fn+0x15c: 48 8d 15 <disp32> -> std::string */
    fn[0x15C] = 0x48; fn[0x15D] = 0x8D; fn[0x15E] = 0x15;
    wr32(fn + 0x15F, (long long)((unsigned char *)&g_input - (fn + 0x15C + 7)));
    /* fn+0x1b4: 8b 05 <disp32> -> dialog id */
    fn[0x1B4] = 0x8B; fn[0x1B5] = 0x05;
    wr32(fn + 0x1B6, (long long)((unsigned char *)&g_id - (fn + 0x1B4 + 6)));
    FlushInstructionCache(GetCurrentProcess(), fn, sizeof(g_fake_fn));
    VirtualProtect(fn, sizeof(g_fake_fn), old, &old);

    printf("main=%p fake=%p\n", (void *)GetModuleHandleW(NULL), (void *)fn);
    fflush(stdout);

    h = LoadLibraryA("imm32.dll");
    printf("dll=%p\n", (void *)h);
    fflush(stdout);
    if (!h) return 2;

    Sleep(2500);

    ((void (*)(int))fn)(1);
    Sleep(1000);
    printf("called\n");
    fflush(stdout);
    return 0;
}
