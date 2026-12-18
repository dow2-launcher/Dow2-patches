// ShadowLab 1, Retribution 3.19.1.10320. On-demand A/B for the renderer.
// The game's shadowmap_toggle command (0x7891F0) maps "off" to level 0,
// then calls 0x69EEB0 with EAX = renderer settings and ECX = level.
// This is separate from the player's saved video options. No Lua or config writes.
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define SETTINGS 0x013351A4u
#define WORLD 0x013356A4u
#define UPDATE 0x00F88068u
#define SET_LEVEL 0x0069EEB0u
typedef void (__stdcall *Update)(float);
static Update next_update;
static WCHAR path[MAX_PATH];
static DWORD owner;
static int held;
typedef struct {
    int level;
    BYTE pad[16], dirty, reserved[3];
    int size;
} Shadow;
typedef struct { Shadow *state; } Renderer;
static Renderer *saved_renderer;
static Shadow *saved_state;
static void *saved_world;
static int saved_level, saved_size;

static void note(const char *msg, int from, int to, int tick) {
    SYSTEMTIME t; GetLocalTime(&t);
    FILE *f = _wfopen(path, L"a");
    if (!f) return;
    fprintf(f, "%02u:%02u:%02u.%03u ShadowLab 1 %s level=%d->%d tick=%d\n",
            t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,msg,from,to,tick);
    fclose(f);
}
static void set_level(Renderer *r, int level) {
    __asm__ volatile ("call *%2" : "+a"(r), "+c"(level)
                      : "r"((void *)SET_LEVEL) : "edx", "memory", "cc");
}
static void on_frame(void) {
    int down = (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
    int press = down && !held && (GetAsyncKeyState(VK_CONTROL) & 0x8000);
    held = down;
    if (press) {
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        press = pid == GetCurrentProcessId();
    }
    if (!press && !saved_state) return;
    Renderer *r = *(Renderer **)SETTINGS;
    void *world = *(void **)WORLD;
    if (r && (press || world != saved_world) &&
        (IsBadReadPtr(r,sizeof *r) || !r->state || IsBadWritePtr(r->state,sizeof(Shadow)))) {
        saved_state = NULL;
        return;
    }
    if (saved_state && (r != saved_renderer || !r || r->state != saved_state ||
                        saved_state->level != 0 || saved_state->size != 1024)) {
        // A renderer reset or a new selection in Options wins over our snapshot.
        saved_state = NULL;
        note("renderer changed, override dropped",-1,-1,-1);
        return;
    }
    if (!press && world == saved_world) return;
    if (!r || !r->state || (!world && !saved_state)) return;
    Shadow *s = r->state;
    int tick = world && !IsBadReadPtr(world,0x17c) ? *(int *)((BYTE *)world+0x178) : -1;
    if (saved_state) {
        set_level(r,saved_level);
        s->size = saved_size; // also preserve a custom map resolution
        saved_state = NULL;
        note("restored",0,saved_level,tick);
    } else if (s->level >= 1 && s->level <= 3) {
        saved_renderer = r;
        saved_state = s;
        saved_world = world;
        saved_level = s->level;
        saved_size = s->size;
        set_level(r,0);
        note("off",saved_level,s->level,tick);
    } else {
        note("already off or unsupported",s->level,s->level,tick);
    }
}
static void __stdcall frame(float dt) {
    DWORD tid = GetCurrentThreadId();
    if (!owner) owner = tid;
    if (tid == owner) on_frame();
    next_update(dt);
}
static int supported(void) {
    static const unsigned char setter[] =
        "\x56\x8b\x30\x39\x0e\x0f\x95\xc2\x88\x56\x14\x8b\x30\x80\x7e\x14"
        "\x00\x74\x20\x33\xd2\x83\xf9\x01\x0f\x9f\xc2\x83\xea\x01\x81\xe2"
        "\x00\xfc\xff\xff\x81\xc2\x00\x08\x00\x00\x89\x56\x18\x8b\x00\x89"
        "\x08\x5e\xc3\x8b\xd6\x89\x0a\x5e\xc3";
    BYTE *base = (BYTE *)GetModuleHandleW(NULL);
    if ((DWORD)base != 0x400000) return 0;
    IMAGE_NT_HEADERS *nt = (void *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < WORLD+4-0x400000) return 0;
    return !IsBadReadPtr((void *)SET_LEVEL,sizeof setter-1) &&
        !memcmp((void *)SET_LEVEL,setter,sizeof setter-1) &&
        !IsBadReadPtr((void *)0x42a4d9,6) && !IsBadReadPtr((void *)0x40e96a,6) &&
        !memcmp((void *)0x42a4d9,"\xa1\xa4\x51\x33\x01\xc3",6) &&
        !memcmp((void *)0x40e96a,"\xff\x15\x68\x80\xf8\x00",6) &&
        !IsBadReadPtr((void *)WORLD,4) && !IsBadReadPtr((void *)SETTINGS,4) &&
        !IsBadReadPtr((void *)UPDATE,4) &&
        GetProcAddress(GetModuleHandleA("Shark.dll"),"?update@shark@@YGXM@Z");
}
static DWORD WINAPI install(void *arg) {
    char key[64]; DWORD old;
    wsprintfA(key,"Local\\dow2patch_iat_%lu",GetCurrentProcessId());
    HANDLE mx = CreateMutexA(NULL,FALSE,key);
    if (!mx) return 0;
    DWORD wait = WaitForSingleObject(mx,5000);
    if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED) { CloseHandle(mx); return 0; }
    // Same chain as PerfLog, LobbyStats and RoomJoin. Only the import slot changes.
    void *volatile *slot = (void *volatile *)UPDATE;
    if (supported() && *slot && VirtualProtect((void *)slot,4,PAGE_READWRITE,&old)) {
        void *cur;
        do {
            cur = *slot;
            if (!cur || cur == (void *)frame) break;
            next_update = (Update)cur;
        } while (InterlockedCompareExchangePointer(slot,(void *)frame,cur) != cur);
        VirtualProtect((void *)slot,4,old,&old);
    }
    ReleaseMutex(mx); CloseHandle(mx);
    note(next_update ? "ready Ctrl+F11" : "unsupported, idle",-1,-1,-1);
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE dll, DWORD reason, LPVOID reserved) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(dll);
    if (GetModuleFileNameW(dll,path,MAX_PATH) >= MAX_PATH) return TRUE;
    WCHAR *name = wcsrchr(path,L'\\');
    if (!name || name-path+1+sizeof(L"ShadowLab.log")/sizeof(WCHAR)>MAX_PATH) return TRUE;
    wcscpy(name+1,L"ShadowLab.ini");
    if (!GetPrivateProfileIntW(L"ShadowLab",L"Enabled",1,path)) return TRUE;
    wcscpy(name+1,L"ShadowLab.log");
    char key[64]; wsprintfA(key,"Local\\dow2_shadowlab_%lu",GetCurrentProcessId());
    HANDLE guard = CreateMutexA(NULL,FALSE,key);
    if (!guard || GetLastError()==ERROR_ALREADY_EXISTS) { if (guard) CloseHandle(guard); return TRUE; }
    HANDLE thread = CreateThread(NULL,0,install,NULL,0,NULL);
    if (thread) CloseHandle(thread);
    return TRUE;
}
