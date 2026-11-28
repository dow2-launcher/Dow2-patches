// make test: common/rechead.h (LiveReplay 6's log of a refused replay) on a 3v3 header built here as the game writes one (the layout
// of 3 players' Elite 3.2.1 3v3 replays): what it says for open / closed empty slots and another data checksum; every cut and
// random damage of the header read without a crash.
#include <stdarg.h>
#include <stdlib.h>
#include "../../common/rechead.h"

static char got[16384]; static size_t gotn; static int quiet;
static void out(const char *fmt, ...) {
    if (quiet) return;
    va_list a; va_start(a, fmt); int m = vsnprintf(got + gotn, sizeof got - gotn - 2, fmt, a); va_end(a);
    if (m > 0) gotn += (size_t)m < sizeof got - gotn - 2 ? (size_t)m : sizeof got - gotn - 2;
    got[gotn++] = '\n'; got[gotn] = 0;
}
static int fails;
static void want(const char *what, const char *s) { if (!strstr(got, s)) { printf("FAIL %s: no \"%s\" in:\n%s\n", what, s, got); fails++; } }

typedef struct { unsigned char b[8192]; size_t n; } Buf;
static void put(Buf *o, const void *p, size_t n) { memcpy(o->b + o->n, p, n); o->n += n; }
static void u32(Buf *o, unsigned v) { unsigned char x[4] = {v, v >> 8, v >> 16, v >> 24}; put(o, x, 4); }
static void u8(Buf *o, unsigned v) { unsigned char x = v; put(o, &x, 1); }
static void ws(Buf *o, const char *s) { u32(o, (unsigned)strlen(s)); for (; *s; s++) { u8(o, (unsigned char)*s); u8(o, 0); } }
static void as(Buf *o, const char *s) { u32(o, (unsigned)strlen(s)); put(o, s, strlen(s)); }
static void chunk(Buf *o, const char *tid, unsigned ver, const Buf *p, int fold) {
    put(o, tid, 8); u32(o, ver); u32(o, (unsigned)p->n); u32(o, 0); u32(o, fold ? 0 : 0xFFFFFFFF); u32(o, 0); put(o, p->b, p->n);
}
static void chunky(Buf *o) { put(o, "Relic Chunky\r\n\x1a\x00", 16); u32(o, 3); u32(o, 1); u32(o, 0x24); u32(o, 0x1C); u32(o, 1); }
static void player(Buf *o, const char *name, unsigned type, int team, const char *race, int racei) {
    ws(o, name); u32(o, type); u32(o, (unsigned)team); as(o, race);
    u32(o, 10000000 + racei); u32(o, 0); u32(o, 60); u32(o, 0); u32(o, 0); u32(o, 1); u8(o, 0); u32(o, 60);
    u32(o, 0x2C10002C); u8(o, 1); as(o, "data:art\\badges\\units\\nobadge"); u32(o, 0); ws(o, "clan"); u32(o, (unsigned)racei);
}
static void empty(Buf *o, int team, int open) {          // the game's own bytes: closed (1v1 / 2v2) or open (3v3 slots 3 / 7)
    u32(o, 0); u32(o, 7); u32(o, (unsigned)team); u32(o, 0); u32(o, 0xFFFFFFFF); u32(o, 0xFFFFFFFF);
    u32(o, open ? 0 : 0xFFFFFFFF); u32(o, 0); u32(o, 0); u32(o, 0xFFFFFFFF); u8(o, 0); u32(o, open ? 0 : 0xFFFFFFFF);
    u32(o, 0); u8(o, 0); u32(o, 0); u32(o, 0); u32(o, 0); u32(o, 0xFFFFFFFF);
}
static void build(Buf *f, unsigned crc, int open) {
    static const char *R[6] = {"orks", "eldar", "eldar", "eldar", "tyranids", "imperial_guard"}; static const int RI[6] = {4, 1, 1, 1, 7, 2};
    memset(f, 0, sizeof *f);
    u32(f, 10320); u32(f, crc); u32(f, 0); put(f, "DOW2_REC", 8); for (int i = 0; i < 64; i++) u8(f, 0);
    Buf t = {{0}, 0}, p = {{0}, 0};
    chunky(f); u32(&t, 1234); chunk(&p, "DATADATA", 1, &t, 0); chunk(f, "FOLDPOST", 1, &p, 1);
    chunky(f); t.n = 0; u32(&t, 2); ws(&t, "1/1/2011 12:00 AM"); as(&t, "DOW2"); as(&t, "DATA:maps\\pvp\\6p_test_map"); chunk(f, "DATASDSC", 2008, &t, 0);
    Buf info = {{0}, 0}; t.n = 0; u32(&t, 16); u32(&t, 8); u32(&t, 0x6B0A72B3); u32(&t, 0); chunk(&info, "DATABASE", 9, &t, 0);
    for (int k = 0; k < 8; k++) {
        Buf s = {{0}, 0}, g = {{0}, 0};
        if (k % 4 == 3) empty(&s, open ? k / 4 : 0, open);
        else { int i = k / 4 * 3 + k % 4; char nm[16]; snprintf(nm, sizeof nm, "Player %d", i + 1); player(&s, nm, k == 4 ? 0 : 3, k / 4, R[i], RI[i]); }
        chunk(&g, "DATAINFO", 7, &s, 0); chunk(&info, "FOLDGPLY", 4, &g, 1);
    }
    chunk(f, "FOLDINFO", 1, &info, 1);
    u32(f, 0); u32(f, 17); for (int i = 0; i < 17; i++) u8(f, 0x20);                         // a record after the header
}

int main(void) {
    const unsigned MINE = 0x819567F8;                       // Elite 3.2.1
    Buf f;
    build(&f, MINE, 1); gotn = 0; rechead_log(f.b, f.n, MINE, out);
    want("3v3 as the game", "not the header check"); want("3v3 as the game", "1234 steps, map DATA:maps\\pvp\\6p_test_map");
    want("3v3 as the game", "chunks: FOLDPOST v1 32, DATASDSC v2008"); want("3v3 as the game", "DATABASE v9, 16 bytes, 0 options");
    want("3v3 as the game", "slot 4: type 0 team 1 race eldar (1)"); want("3v3 as the game", "slot 7: empty (type 7), open (army 0), team 1");
    want("3v3 as the game", "8 slots (the game's own replays: 8) - players: team 0: 3, team 1: 3, other teams: 0; without a race: 0; empty: 0 closed, 2 open");
    build(&f, 0xD6805B7D, 0); gotn = 0; rechead_log(f.b, f.n, MINE, out);
    want("old server", "the header check (0x42B259) fails - game data D6805B7D, this game has 819567F8");
    want("old server", "slot 7: empty (type 7), closed (army -1), team 0"); want("old server", "empty: 2 closed, 0 open");
    gotn = 0; rechead_log(f.b, 40, MINE, out); want("short", "the file has 40 bytes - less than a replay header (84)");
    quiet = 1;
    for (size_t l = 0; l <= f.n; l++) { unsigned char *c = malloc(l ? l : 1); memcpy(c, f.b, l); rechead_log(c, l, MINE, out); free(c); }
    srand(7);
    for (int t = 0; t < 50000; t++) {
        unsigned char *c = malloc(f.n); memcpy(c, f.b, f.n);
        for (int j = 0; j < 1 + rand() % 6; j++) c[rand() % f.n] = (unsigned char)rand();
        rechead_log(c, f.n, MINE, out); free(c);
    }
    if (fails) return 1;
    printf("rechead: a 3v3 header (open / closed empty slots, another data checksum), %u cuts, 50000 damaged headers - ok\n", (unsigned)f.n + 1);
    return 0;
}
