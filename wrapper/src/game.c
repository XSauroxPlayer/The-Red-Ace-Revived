/* The Red Ace: what the port changes in the game (RedAce.exe), without touching the files on disk.

   - Build: RedAce.exe 1.03 (PE time stamp 0x3c56bc74, the RealArcade release), loaded at its fixed base 0x400000.
   - The game reads and writes everything in its own folder (redace.ini, characters.ini, SopwithErrorLog.txt).
     Its registry layer (Software\SmallRockets\) is only logged here.
   - Window: in front with the keyboard focus when it is created.
   - Widescreen: the 3D adapts to any display mode by itself (wider view, same height) and the menus fill the screen
     (the game stretches its 640x480 HTML pages over the mode). Its Video Options page links only 640x480, 800x600,
     1024x768 and 1280x1024: every mode we offer becomes a link.
*/
#include "dd.h"
#include "game.h"
#include "present.h"

static char g_dir[MAX_PATH];            /* the game folder */

static LSTATUS (WINAPI *real_RegOpenKeyExA)(HKEY, LPCSTR, DWORD, REGSAM, PHKEY);
static LSTATUS (WINAPI *real_RegCreateKeyExA)(HKEY, LPCSTR, DWORD, LPSTR, DWORD, REGSAM, LPSECURITY_ATTRIBUTES, PHKEY, LPDWORD);
static HANDLE (WINAPI *real_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
static void (WINAPI *real_OutputDebugStringA)(LPCSTR);
static HWND (WINAPI *real_CreateWindowExA)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);

static const char *root_name(HKEY k)
{
    return k == HKEY_LOCAL_MACHINE ? "HKLM" : k == HKEY_CURRENT_USER ? "HKCU" : k == HKEY_CLASSES_ROOT ? "HKCR" : "key";
}

static LSTATUS WINAPI my_RegOpenKeyExA(HKEY root, LPCSTR sub, DWORD opt, REGSAM sam, PHKEY out)
{
    LSTATUS r = real_RegOpenKeyExA(root, sub, opt, sam, out);
    log_debug("RegOpenKeyExA %s\\%s => %ld", root_name(root), sub ? sub : "", r);
    return r;
}

static LSTATUS WINAPI my_RegCreateKeyExA(HKEY root, LPCSTR sub, DWORD res, LPSTR cls, DWORD opt, REGSAM sam,
                                        LPSECURITY_ATTRIBUTES sa, PHKEY out, LPDWORD disp)
{
    LSTATUS r = real_RegCreateKeyExA(root, sub, res, cls, opt, sam, sa, out, disp);
    log_line("RegCreateKeyExA %s\\%s => %ld", root_name(root), sub ? sub : "", r);
    return r;
}

static HANDLE WINAPI my_CreateFileA(LPCSTR name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                    DWORD flags, HANDLE tmpl)
{
    HANDLE h = real_CreateFileA(name, access, share, sa, disp, flags, tmpl);
    if (h == INVALID_HANDLE_VALUE) log_debug("open %s failed: %lu", name, GetLastError());
    else log_trace("open %s", name);
    return h;
}

static void WINAPI my_OutputDebugStringA(LPCSTR s)
{
    char buf[512];
    lstrcpynA(buf, s ? s : "", sizeof buf);
    for (char *e = buf + lstrlenA(buf); e > buf && (e[-1] == '\n' || e[-1] == '\r'); ) *--e = 0;
    log_debug("game: %s", buf);
}

/* ---- window ---- */

static void bring_to_front(HWND hwnd)
{
    HWND fg = GetForegroundWindow();
    DWORD fg_thread = fg ? GetWindowThreadProcessId(fg, NULL) : 0, me = GetCurrentThreadId();
    /* Windows lets a process take the foreground only in some cases: sharing the input state of the thread that
       has it lifts the restriction */
    BOOL attached = fg_thread && fg_thread != me && AttachThreadInput(me, fg_thread, TRUE);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
    SetFocus(hwnd);
    if (attached) AttachThreadInput(me, fg_thread, FALSE);
}

static HWND WINAPI my_CreateWindowExA(DWORD ex, LPCSTR cls, LPCSTR title, DWORD style, int x, int y, int w, int h,
                                     HWND parent, HMENU menu, HINSTANCE inst, LPVOID param)
{
    HWND hwnd = real_CreateWindowExA(ex, cls, title, style, x, y, w, h, parent, menu, inst, param);
    log_debug("CreateWindowExA(ex 0x%lx, %s, \"%s\", style 0x%lx, %d,%d %dx%d) = %p, error %lu", ex,
              HIWORD(cls) ? cls : "#atom", HIWORD(title) ? title : "", style, x, y, w, h, hwnd, hwnd ? 0 : GetLastError());
    if (hwnd && !(style & WS_CHILD)) bring_to_front(hwnd);
    return hwnd;
}

/* ---- builds ---- */

typedef struct {
    DWORD timestamp;
    const char *name;
    DWORD all_modes_jne1, all_modes_jne2;   /* Video Options: the jumps that leave a mode out of the links */
} Build;

static const Build builds[] = {
    { 0x3c56bc74, "RedAce.exe 1.03", 0x40ce53, 0x40ce62 },
};

/* same-length code patch, only over the bytes we expect */
static BOOL patch(DWORD va, const BYTE *want, const BYTE *put, int n)
{
    BYTE *p = (BYTE *)(ULONG_PTR)va;
    if (memcmp(p, want, n)) {
        log_line("patch at %08lx: unexpected bytes, skipped", va);
        return FALSE;
    }
    DWORD old;
    VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy(p, put, n);
    VirtualProtect(p, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, n);
    return TRUE;
}

static void widescreen(const Build *b)
{
    static const BYTE jne1[] = { 0x75, 0x3f }, jne2[] = { 0x75, 0x30 }, nops[] = { 0x90, 0x90 };
    if (patch(b->all_modes_jne1, jne1, nops, 2) && patch(b->all_modes_jne2, jne2, nops, 2))
        log_debug("widescreen: every mode is a link in Video Options");
}

void game_init(HMODULE game, const char *dir, const char *ini)
{
    lstrcpynA(g_dir, dir, sizeof g_dir);
    BYTE *base = (BYTE *)game;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    const Build *b = NULL;
    for (int i = 0; i < ARRAYSIZE(builds); i++)
        if (builds[i].timestamp == nt->FileHeader.TimeDateStamp) b = &builds[i];
    if (b) {
        log_line("The Red Ace, %s", b->name);
        widescreen(b);
    }
    else log_line("unknown game executable (time stamp 0x%08lx)", nt->FileHeader.TimeDateStamp);

    hook_iat(game, "ADVAPI32.dll", "RegOpenKeyExA", my_RegOpenKeyExA, (void **)&real_RegOpenKeyExA);
    hook_iat(game, "ADVAPI32.dll", "RegCreateKeyExA", my_RegCreateKeyExA, (void **)&real_RegCreateKeyExA);
    hook_iat(game, "KERNEL32.dll", "CreateFileA", my_CreateFileA, (void **)&real_CreateFileA);
    hook_iat(game, "USER32.dll", "CreateWindowExA", my_CreateWindowExA, (void **)&real_CreateWindowExA);
    if (g_log_level >= 2)
        hook_iat(game, "KERNEL32.dll", "OutputDebugStringA", my_OutputDebugStringA, (void **)&real_OutputDebugStringA);
}
