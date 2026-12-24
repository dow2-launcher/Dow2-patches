// GroupCast.dll - one ability order reaches the whole selection again (Dawn of War II: Retribution 3.19, Elite).
//
// The HUD groups the abilities of the selected squads strictly by the ability itself (0x00B55C40, a map keyed by the
// ability's property bag group), and a click orders only the squads that hold that very ability (0x00B9D4E0). Elite gave
// some heroes an ability of their own where vanilla shared one: the Warp Spider Exarch's teleport
// (warpspider_hero\eld_teleport_target_warpspider_exarch) against the Warp Spiders' (warpspider\eld_teleport_target_
// warpspider), and the Farseer's fleet of foot (.._warlock) against the infantry's. So with both selected the hero
// teleports and the squad stays behind.
//
// Fix, client side only: when the player's HUD orders an ability of a group (GroupCast.ini Group1..Group9), every other
// selected squad of the local player that holds another ability of the same group, and not the ordered one, gets the same
// order with its own ability, through the same CommandProxy method. These are the game's own orders: they go through the
// command queue and are simulated the same on every machine - no desync, the other players don't need the DLL. A squad whose
// ability is recharging, or which has no energy, is refused by the game's own check, as after a click of its own.
//
// Hooks: vftables of CommandProxy (0x0110E514) and EventGeneratorCommandProxy (0x01117704, the HUD's): +0x30 (owner,
// ability id, queued) 0x00AF52E0, +0x38 (with a Target) 0x00AF51A0, +0x40 (Target[5]) 0x00AF4D50. The current value of a
// slot is called on, so JumpRetry (same slots) and this one work together in either order.
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#define VT_PROXY    0x0110E514u
#define VT_EVPROXY  0x01117704u
#define SLOT_NONE   0x30
#define SLOT_TGT    0x38
#define SLOT_MULTI  0x40
#define SLOT_CHECK  0xA8                             // can this owner use this ability on these targets (the HUD's own check)
#define F_NONE      0x00AF52E0u
#define F_TGT       0x00AF51A0u
#define F_MULTI     0x00AF4D50u
#define F_SELECTED  0x00AFAE80u                      // Misc_IsSquadSelected: bool __stdcall (Squad*)
#define F_OWNERTGT  0x009B9CB0u                      // eax = ConstOwnerPointer*, esi = out, push Player*; ret 4
#define TGT_SIZE    0x1C
#define MAXG 9
#define MAXM 8

typedef void  (__fastcall *AbNone_t)(void *self, void *edx, void *owner, DWORD abil, int queued);
typedef void  (__fastcall *AbTgt_t)(void *self, void *edx, void *owner, DWORD abil, void *target, int queued);
typedef char  (__fastcall *Check_t)(void *self, void *edx, void *who, void *group, void *targets, void *errs);
typedef int   (__fastcall *I0_t)(void *obj, void *edx);
typedef void *(__fastcall *P0_t)(const void *obj, void *edx);
typedef void  (__fastcall *V0_t)(void *obj, void *edx);
typedef void  (__fastcall *V1_t)(void *obj, void *edx, const void *a);
typedef void *(__fastcall *QI_t)(void *ctl, void *edx, unsigned id);
typedef void *(__fastcall *Name_t)(void *mgr, void *edx, const char *name);
typedef void *(__stdcall *Inst_t)(void);
typedef char  (__stdcall *Sel_t)(void *squad);

static AbNone_t o_none[2]; static AbTgt_t o_tgt[2], o_mul[2];
static I0_t p_otype, p_sqid; static P0_t p_osq, p_squads, p_begin, p_end; static V1_t p_octor, p_tcopy; static V0_t p_tdef, p_tdtor;
static QI_t p_qi; static Name_t p_byname; static Inst_t p_inst;
static wchar_t g_dir[MAX_PATH], g_ini[MAX_PATH]; static char g_inia[MAX_PATH];
static int g_verbose, g_resolved, g_busy;
static char g_name[MAXG][MAXM][160]; static void *g_grp[MAXG][MAXM]; static int g_n[MAXG];
static DWORD g_lastAb = 0xFFFFFFFF, g_lastT;

static void logmsg(const char *fmt, ...) {
    wchar_t p[MAX_PATH]; _snwprintf(p, MAX_PATH, L"%lsGroupCast.log", g_dir);
    FILE *f = _wfopen(p, L"a"); if (!f) return;
    SYSTEMTIME t; GetLocalTime(&t); fprintf(f, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a; va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
}
static const char *const DEF[] = {
    "ability\\pvp\\race_eldar\\warpspider\\eld_teleport_target_warpspider+ability\\pvp\\race_eldar\\warpspider_hero\\eld_teleport_target_warpspider_exarch",
    "ability\\pvp\\race_eldar\\eld_speed_self_fleetoffoot+ability\\pvp\\race_eldar\\eld_speed_self_fleetoffoot_warlock" };
static void load_groups(void) {
    for (int g = 0; g < MAXG; g++) {
        char key[16], buf[1400]; wsprintfA(key, "Group%d", g + 1); g_n[g] = 0;
        GetPrivateProfileStringA("GroupCast", key, g < 2 ? DEF[g] : "", buf, sizeof buf, g_inia);
        for (char *s = strtok(buf, "+"); s && g_n[g] < MAXM; s = strtok(NULL, "+")) {
            while (*s == ' ') s++;
            size_t n = strlen(s); while (n && (s[n - 1] == ' ' || s[n - 1] == '\r')) s[--n] = 0;
            for (char *c = s; *c; c++) if (*c == '/') *c = '\\';
            if (n) lstrcpynA(g_name[g][g_n[g]++], s, 160);
        }
    }
}
static void resolve(void) {                          // names -> property bag groups, once the game has loaded them
    if (g_resolved) return;
    void *mgr = p_inst(); if (!mgr) return;
    g_resolved = 1;
    for (int g = 0; g < MAXG; g++) for (int i = 0; i < g_n[g]; i++) {
        g_grp[g][i] = p_byname(mgr, NULL, g_name[g][i]);
        logmsg("group %d: %s -> %s", g + 1, g_name[g][i], g_grp[g][i] ? "found" : "not in this game");
    }
}
static DWORD ab_id(void *grp) { return *(DWORD *)((char *)grp + 0x50); }
// the squad's own list of abilities, as the HUD reads it (0x00B55990: SquadController::QI(3), +0x14 begin, +0x18 end)
static int holds(void *sq, void *grp) {
    void *ctl = *(void **)((char *)sq + 0x48); if (!ctl) return 0;
    char *ext = p_qi(ctl, NULL, 3); if (!ext) return 0;
    void **b = *(void ***)(ext + 0x14), **e = *(void ***)(ext + 0x18);
    for (; b && b < e; b++) if (*b == grp) return 1;
    return 0;
}
static int can_use(void *self, void *player, void *owner, void *grp, void *tgts) {
    unsigned char who[64]; memset(who, 0, sizeof who);
    DWORD v[3 + 0x14]; memset(v, 0, sizeof v); v[0] = (DWORD)&v[3]; v[2] = 0x13;      // the game's small vector of errors
    DWORD a = (DWORD)owner;
    __asm__ volatile ("pushl %2\n\tcall *%3" : "+a"(a) : "S"(who), "r"(player), "r"((DWORD)F_OWNERTGT) : "ecx", "edx", "memory", "cc");
    Check_t f = *(Check_t *)(*(char **)self + SLOT_CHECK);
    return f(self, NULL, who, grp, tgts, v) != 0;
}

static void spread(void *self, int vt, void *owner, DWORD abil, void *targets, int nt, int queued) {
    if (g_busy || !owner || p_otype(owner, NULL) != 1) return;                       // 1 = a squad
    void *me = *(void **)((char *)self + 4), *first = p_osq(owner, NULL);
    if (!me || !first || *(void **)((char *)first + 0x4C) != me) return;
    resolve();
    int g = -1, mine = -1;
    for (int k = 0; k < MAXG && g < 0; k++) for (int i = 0; i < g_n[k]; i++) if (g_grp[k][i] && ab_id(g_grp[k][i]) == abil) { g = k; mine = i; break; }
    if (g < 0) return;
    DWORD now = GetTickCount();
    if (g_lastAb == abil && now - g_lastT < 60) { g_lastT = now; return; }           // the same click, its next caster
    g_lastAb = abil; g_lastT = now;
    if (!GetPrivateProfileIntW(L"GroupCast", L"Enabled", 1, g_ini)) return;
    g_verbose = GetPrivateProfileIntW(L"GroupCast", L"Verbose", 0, g_ini);
    unsigned char t5[TGT_SIZE * 5];
    for (int k = 0; k < 5; k++) p_tdef(t5 + k * TGT_SIZE, NULL);
    for (int k = 0; k < nt; k++) p_tcopy(t5 + k * TGT_SIZE, NULL, (char *)targets + k * TGT_SIZE);
    const void *grp = p_squads(me, NULL);
    void **b = p_begin(grp, NULL), **e = p_end(grp, NULL);
    void *list[64]; int n = 0;
    for (; b != e && n < 64; b++) if (*b && *b != first && ((Sel_t)F_SELECTED)(*b)) list[n++] = *b;
    g_busy = 1;
    for (int s = 0; s < n; s++) {
        if (holds(list[s], g_grp[g][mine])) continue;                               // the HUD orders this one itself
        for (int i = 0; i < g_n[g]; i++) {
            void *ab = g_grp[g][i]; if (i == mine || !ab || !holds(list[s], ab)) continue;
            unsigned char own[64]; memset(own, 0, sizeof own); p_octor(own, NULL, list[s]);
            int ok = nt ? can_use(self, me, own, ab, t5) : 1;                       // no target: the simulation checks alone
            if (ok) {
                if (!nt) o_none[vt](self, NULL, own, ab_id(ab), queued);
                else if (nt == 1) o_tgt[vt](self, NULL, own, ab_id(ab), t5, queued);
                else o_mul[vt](self, NULL, own, ab_id(ab), t5, queued);
            }
            if (g_verbose) logmsg("ability %lu of squad %d -> squad %d, its ability %lu: %s", (unsigned long)abil, p_sqid(first, NULL),
                                  p_sqid(list[s], NULL), (unsigned long)ab_id(ab), ok ? "ordered" : "can't use it now");
            break;
        }
    }
    g_busy = 0;
    for (int k = 0; k < 5; k++) p_tdtor(t5 + k * TGT_SIZE, NULL);
}
#define HOOKS(V) \
static void __fastcall hk_none##V(void *s, void *d, void *o, DWORD a, int q) { o_none[V](s, d, o, a, q); spread(s, V, o, a, NULL, 0, q); } \
static void __fastcall hk_tgt##V(void *s, void *d, void *o, DWORD a, void *t, int q) { o_tgt[V](s, d, o, a, t, q); spread(s, V, o, a, t, 1, q); } \
static void __fastcall hk_mul##V(void *s, void *d, void *o, DWORD a, void *t, int q) { o_mul[V](s, d, o, a, t, q); spread(s, V, o, a, t, 5, q); }
HOOKS(0)
HOOKS(1)

static void *sim(const char *name) {
    HMODULE m = GetModuleHandleA("SimEngine.dll"); void *p = m ? (void *)GetProcAddress(m, name) : NULL;
    if (!p) logmsg("SimEngine.dll: %s not found", name);
    return p;
}
static int is_319(void) {                            // the code this DLL calls and hooks, before any other add-on's hook
    static const unsigned char sel[] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C }, own[] = { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x57, 0x50 };
    return !IsBadReadPtr((void *)F_SELECTED, 8) && !memcmp((void *)F_SELECTED, sel, sizeof sel) && !memcmp((void *)F_OWNERTGT, own, sizeof own);
}
static void put(DWORD at, DWORD expect, void *to, void **orig, const char *what) {
    DWORD *slot = (DWORD *)at, o;
    if (*slot != expect) logmsg("%s: already hooked by another add-on - chained", what);
    *orig = (void *)*slot; VirtualProtect(slot, 4, PAGE_READWRITE, &o); *slot = (DWORD)to; VirtualProtect(slot, 4, o, &o);
}
static int install(void) {
    if (!is_319()) { logmsg("not the 3.19 executable - not hooking"); return 0; }
    p_otype  = (I0_t) sim("?GetType@ConstOwnerPointer@@QBE?AW4OwnerType@1@XZ");
    p_osq    = (P0_t) sim("?GetSquad@ConstOwnerPointer@@QBEPBVSquad@@XZ");
    p_octor  = (V1_t) sim("??0ConstOwnerPointer@@QAE@PBVSquad@@@Z");
    p_tdef   = (V0_t) sim("??0Target@@QAE@XZ");
    p_tdtor  = (V0_t) sim("??1Target@@UAE@XZ");
    p_tcopy  = (V1_t) sim("??4Target@@QAEAAV0@ABV0@@Z");
    p_sqid   = (I0_t) sim("?GetID@Squad@@QBEKXZ");
    p_squads = (P0_t) sim("?GetSquads@Player@@QBEABVSquadGroupTemp@@XZ");
    p_begin  = (P0_t) sim("?begin@SquadGroupTemp@@QBEPBQAVSquad@@XZ");
    p_end    = (P0_t) sim("?end@SquadGroupTemp@@QBEPBQAVSquad@@XZ");
    p_qi     = (QI_t) sim("?QI@SquadController@@QAEPAVSquadExtension@@I@Z");
    p_inst   = (Inst_t)sim("?Instance@PropertyBagGroupManager@@SGAAV1@XZ");
    p_byname = (Name_t)sim("?GetGroup@PropertyBagGroupManager@@QAEPBVPropertyBagGroup@@PBD@Z");
    if (!p_otype || !p_osq || !p_octor || !p_tdef || !p_tdtor || !p_tcopy || !p_sqid || !p_squads || !p_begin || !p_end || !p_qi || !p_inst || !p_byname) return 0;
    put(VT_PROXY + SLOT_NONE, F_NONE, hk_none0, (void **)&o_none[0], "CommandProxy +0x30");
    put(VT_PROXY + SLOT_TGT, F_TGT, hk_tgt0, (void **)&o_tgt[0], "CommandProxy +0x38");
    put(VT_PROXY + SLOT_MULTI, F_MULTI, hk_mul0, (void **)&o_mul[0], "CommandProxy +0x40");
    put(VT_EVPROXY + SLOT_NONE, F_NONE, hk_none1, (void **)&o_none[1], "HUD proxy +0x30");
    put(VT_EVPROXY + SLOT_TGT, F_TGT, hk_tgt1, (void **)&o_tgt[1], "HUD proxy +0x38");
    put(VT_EVPROXY + SLOT_MULTI, F_MULTI, hk_mul1, (void **)&o_mul[1], "HUD proxy +0x40");
    return 1;
}
static DWORD WINAPI worker(LPVOID _) {
    (void)_;
    for (int i = 0; i < 120 && !(GetModuleHandleA("SimEngine.dll") && !IsBadReadPtr((void *)VT_EVPROXY, 0x44)); i++) Sleep(500);
    Sleep(1500);                                     // JumpRetry checks its slots strictly - let it hook first
    logmsg("GroupCast 1 start: %s", install() ? "installed" : "NOT installed");
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID _) {
    (void)_;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h);
    GetModuleFileNameW(h, g_dir, MAX_PATH); wchar_t *s = wcsrchr(g_dir, L'\\'); if (s) s[1] = 0; else g_dir[0] = 0;
    _snwprintf(g_ini, MAX_PATH, L"%lsGroupCast.ini", g_dir); WideCharToMultiByte(CP_ACP, 0, g_ini, -1, g_inia, MAX_PATH, NULL, NULL);
    char mx[64]; wsprintfA(mx, "Local\\dow2patch_GroupCast_%lu", GetCurrentProcessId());
    HANDLE m = CreateMutexA(NULL, FALSE, mx);
    if (m && GetLastError() == ERROR_ALREADY_EXISTS) { logmsg("another GroupCast copy is already active in this game, this one stays idle"); return TRUE; }
    if (!GetPrivateProfileIntW(L"GroupCast", L"Enabled", 1, g_ini)) { logmsg("disabled in GroupCast.ini"); return TRUE; }
    g_verbose = GetPrivateProfileIntW(L"GroupCast", L"Verbose", 0, g_ini);
    load_groups();
    CloseHandle(CreateThread(NULL, 0, worker, NULL, 0, NULL));
    return TRUE;
}
