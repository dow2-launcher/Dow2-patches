// UpkeepFix.dll - "Upkeep fix" (experiment, 24.12.2026). DoW2: Retribution 3.19.10320. Upkeep follows the living army: the most
// expensive models are taxed first and only for the population above the race's threshold (30), in whatever order they were bought.
//
// THIS CHANGES THE SIMULATION (income). It is deterministic (only simulation state is read: no clock, no local player, no UI,
// no ini), so players who all have it compute the same game; a player or observer without it desyncs. Replays recorded with it
// play correctly only with it, and replays recorded without it only without it.
//
// The engine's way: the player's upkeep is a running counter, Player+0x134 (4 floats: requisition, power, the two others, per
// tick). A model that enters the army while the population is above the threshold adds its whole upkeep (0x007E4F00, called from
// AddEntity at 0x007E527D), a model that leaves takes its whole upkeep off even if it was never counted (RemoveEntity,
// 0x007E5336); the counter is zeroed only when the population crosses the threshold (0x007EBFA0). The income (0x007E8350)
// subtracts it. So the same army costs more or less depending on the order of buying and losing.
// Ours: at those same two calls (the population is already updated; a leaving model is still in the player's entity list and is skipped) the
// counter is computed again from the list: models with a population, sorted by upkeep (dearest first; requisition, then power,
// the two others, then the smaller population - equal keys are equal models, so the list's order never matters, not even in the
// last bit of the float sum), taken until the population above the threshold is covered; the last one counts for its part of
// the population above the threshold. Models without population (heroes, temporary summons) hold none above it and are not taxed.
// A population pool shared by several players (0x007E5C50 returns another address than Player+0x3BC) keeps the engine's way.
// Every patched place is checked byte for byte first; any other exe leaves the game untouched.
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define VERSION  "1"
#define CALL_ADD 0x007E527Du       // call 0x007E4F00 in Player::AddEntity
#define CALL_REM 0x007E5336u       // call 0x007E4F00 in Player::RemoveEntity
#define FN_COUNT 0x007E4F00u       // edi = player, eax = entity, [esp+4] = +1 / -1; ret 4
#define FN_POP   0x007E5C50u       // edi = player -> int[2] current population
#define FN_XUPK  0x007B80C0u       // esi = property bag group -> upkeep_ext bag (+4: 4 floats)
#define FN_XPOP  0x007ED910u       // esi = property bag group -> population_ext bag (+4: 2 ints)
#define P_UPKEEP 0x134             // Player: float[4]
#define P_RACE   0xCC              // Player: race bag, +0x10 = int[2] population_upkeep_threshold; +0xC8 = 0: no race yet
#define P_POP    0x3BC             // Player: int[2] own population
#define MAXN     2048

static char g_log[MAX_PATH];
static void logmsg(const char *fmt, ...) {
    FILE *f = fopen(g_log, "a"); if (!f) return;
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
}

static DWORD *(__attribute__((thiscall)) *g_begin)(DWORD), *(__attribute__((thiscall)) *g_end)(DWORD);   // EntityGroupTemp
static DWORD (__attribute__((thiscall)) *g_list)(DWORD);                                                  // Player::GetEntities
static DWORD (WINAPI *g_bag)(DWORD);                                                                    // GetPropertyBagGroup

static DWORD call_esi(DWORD fn, DWORD bag) {
    DWORD r; __asm__ volatile("call *%1" : "=a"(r) : "r"(fn), "S"(bag) : "ecx", "edx", "memory", "cc", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7");
    return r;
}
static int *call_pop(DWORD player) {
    int *r; __asm__ volatile("call *%1" : "=a"(r) : "r"(FN_POP), "D"(player) : "ecx", "edx", "memory", "cc", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7");
    return r;
}

#include "tax.h"
static model g_m[MAXN];            // the simulation runs on one thread

// 1 = done; 0 = the engine's own way for this event
static int recount(DWORD player, DWORD ent, float sign) {
#ifdef UF_RESEARCH
    char ini[MAX_PATH]; strcpy(ini, g_log); strcpy(strrchr(ini, '\\') + 1, "UpkeepFix.ini");
    if (!GetPrivateProfileIntA("UpkeepFix", "Enabled", 1, ini)) return 0;
#endif
    int *pop = call_pop(player);
    if (pop != (int *)(player + P_POP) || !*(DWORD *)(player + 0xC8)) return 0;
    const int *thr = (int *)(*(DWORD *)(player + P_RACE) + 0x10);
    if (pop[1] > thr[1]) return 0;                      // the second population kind: not used by Elite or vanilla
    int over = pop[0] - thr[0], n = 0;
    if (over <= 0) return 1;                            // the engine zeroed the counter when it crossed
    DWORD list = g_list(player); if (!list) return 0;
    DWORD *e = g_begin(list), *end = g_end(list);
    for (; e != end; e++) {
        if (!*e || (sign < 0 && *e == ent)) continue;   // the leaving model is still in the list, its population is already off
        DWORD bag = g_bag(*e); if (!bag) continue;
        DWORD xp = call_esi(FN_XPOP, bag); if (!xp || *(int *)(xp + 4) <= 0) continue;
        DWORD xu = call_esi(FN_XUPK, bag); if (!xu) continue;
        if (n == MAXN) return 0;
        memcpy(g_m[n].u, (void *)(xu + 4), 16); g_m[n++].pop = *(int *)(xp + 4);
    }
    float out[4]; tax(g_m, n, over, out);
#ifdef UF_RESEARCH
    int s = 0; for (int i = 0; i < n; i++) s += g_m[i].pop;
    logmsg("player %08lX pop %d models %d (their pop %d) upkeep/min %.2f was %.2f", player, pop[0], n, s, out[0] * 600, *(float *)(player + P_UPKEEP) * 600);
#endif
    memcpy((void *)(player + P_UPKEEP), out, 16);
    return 1;
}
__attribute__((naked)) static void hook(void) {
    __asm__(
        "pushl %eax\n\t"                                // the entity, kept for the engine's own way
        "pushl 8(%esp)\n\t"                             // +1 / -1
        "pushl %eax\n\t"
        "pushl %edi\n\t"
        "call _uf_recount\n\t"
        "addl $12, %esp\n\t"
        "testl %eax, %eax\n\t"
        "popl %eax\n\t"
        "jz 1f\n\t"
        "ret $4\n\t"
        "1: pushl $0x007E4F00\n\t"                      // FN_COUNT with the caller's eax, edi and argument
        "ret\n\t");
}
__attribute__((used)) int __cdecl uf_recount   // built with -mstackrealign: the game keeps the stack on 4 bytes, SSE spills need 16
  (DWORD player, DWORD ent, float sign) { return recount(player, ent, sign); }

static int same(DWORD at, const unsigned char *w, int n, const char *what) {
    if (!IsBadReadPtr((void *)at, n) && !memcmp((void *)at, w, n)) return 1;
    logmsg("NOT installed: other bytes at %08lX (%s) - another game version?", at, what); return 0;
}
static int install(void) {
    static const unsigned char W_CNT[14] = {0x83, 0xEC, 0x14, 0x56, 0x8B, 0xF0, 0x8B, 0xC7, 0xE8, 0x93, 0x00, 0x00, 0x00, 0x84};
    static const unsigned char W_POP[8] = {0x85, 0xFF, 0xA1, 0xA4, 0x56, 0x33, 0x01, 0x56}, W_XP[6] = {0x83, 0x7E, 0x4C, 0x00, 0x53, 0x8B};
    static const unsigned char W_ADD[5] = {0xE8, 0x7E, 0xFC, 0xFF, 0xFF}, W_REM[5] = {0xE8, 0xC5, 0xFB, 0xFF, 0xFF};
    if (!same(FN_COUNT, W_CNT, 14, "upkeep counter") || !same(FN_POP, W_POP, 8, "population") || !same(FN_XPOP, W_XP, 6, "population bag") ||
        !same(CALL_ADD, W_ADD, 5, "model added") || !same(CALL_REM, W_REM, 5, "model removed")) return 0;
    HMODULE se = GetModuleHandleA("SimEngine.dll"); if (!se) se = LoadLibraryA("SimEngine.dll");
    if (se) {
        g_begin = (void *)GetProcAddress(se, "?begin@EntityGroupTemp@@QAEPAPAVEntity@@XZ");
        g_end = (void *)GetProcAddress(se, "?end@EntityGroupTemp@@QAEPAPAVEntity@@XZ");
        g_list = (void *)GetProcAddress(se, "?GetEntities@Player@@QAEABVEntityGroupTemp@@XZ");
        g_bag = (void *)GetProcAddress(se, "?GetPropertyBagGroup@@YGPBVPropertyBagGroup@@PBVEntity@@@Z");
    }
    if (!g_begin || !g_end || !g_list || !g_bag) { logmsg("NOT installed: SimEngine.dll exports not found"); return 0; }
    DWORD old, x;                                       // both calls lie on one page: one VirtualProtect over them
    if (!VirtualProtect((void *)CALL_ADD, CALL_REM + 5 - CALL_ADD, PAGE_EXECUTE_READWRITE, &old)) { logmsg("NOT installed: VirtualProtect"); return 0; }
    *(LONG *)(CALL_ADD + 1) = (LONG)((DWORD)hook - (CALL_ADD + 5));
    *(LONG *)(CALL_REM + 1) = (LONG)((DWORD)hook - (CALL_REM + 5));
    VirtualProtect((void *)CALL_ADD, CALL_REM + 5 - CALL_ADD, old, &x);
    FlushInstructionCache(GetCurrentProcess(), (void *)CALL_ADD, CALL_REM + 5 - CALL_ADD);
    return 1;
}
static int already_loaded(const char *name) {           // one copy per game process
    char n[96]; wsprintfA(n, "Local\\dow2patch_%s_%lu", name, GetCurrentProcessId());
    HANDLE m = CreateMutexA(NULL, FALSE, n);
    return m && GetLastError() == ERROR_ALREADY_EXISTS;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID _) {
    (void)_; if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h);
    GetModuleFileNameA(h, g_log, MAX_PATH); char *s = strrchr(g_log, '\\'); if (s) s[1] = 0; else g_log[0] = 0;
    strcat(g_log, "UpkeepFix.log");
    if (already_loaded("UpkeepFix")) { logmsg("another UpkeepFix copy is already active in this game, this one stays idle"); return TRUE; }
    if (install()) logmsg("UpkeepFix " VERSION ": installed - upkeep is counted from the living army, the most expensive models first. "
                          "Changes the simulation: every player of the match needs it, or the match desyncs");
    return TRUE;
}
