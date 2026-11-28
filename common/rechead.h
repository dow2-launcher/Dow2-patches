// common/rechead.h - what a DoW2 replay's header says, for an add-on's log when the game refuses a replay (LiveReplay 6, 27.11.2026).
// The game's start of a replay (DOW2.exe 0x40F526) answers only yes / no and logs nothing. WarGood's log 27.11: a 3v3 automatch's
// "Watch" refused 4 times right after the header's data checksum was set, 1v1 watched fine - the reason had to be found by hand
// (the server's empty slots 3 / 7 of a 6-player lobby were not as the game writes them). Now the add-on logs what it gave the game:
//   - the header check known (0x42B259: build 10320, a zero word, "DOW2_REC", the game data checksum 0x7A0A30()) - which part fails;
//   - the chunks, the steps (FOLDPOST), the map (DATASDSC), DATABASE and every slot (FOLDGPLY / DATAINFO: type, team, race, hero,
//     army; an empty slot (type 7) closed = army -1 or open = army 0), so a refused file can be set beside the game's own replays.
// Plain C, no Windows: a host test includes it as it is. Every read is bounded - the file comes from the network.
// Usage: rechead_log(bytes, n, the game's data checksum, log) - log(fmt, ...) gets one line per call, without a newline.
#ifndef RECHEAD_H
#define RECHEAD_H
#include <stdio.h>
#include <string.h>

typedef void (*rechead_out)(const char *fmt, ...);

#define RH_BUILD 10320                        // DoW2: Retribution 3.19
#define RH_MAXINFO 12

static unsigned rh_u32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned)p[3] << 24; }

// UTF-16LE (n code units) -> UTF-8 in o (cap bytes, always ended); what does not fit is cut
static void rh_u16(const unsigned char *s, unsigned n, char *o, unsigned cap) {
    unsigned k = 0;
    for (unsigned i = 0; i < n && k + 5 < cap; i++) {
        unsigned c = s[2 * i] | s[2 * i + 1] << 8;
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n) {
            unsigned c2 = s[2 * i + 2] | s[2 * i + 3] << 8;
            if (c2 >= 0xDC00 && c2 < 0xE000) { c = 0x10000 + ((c - 0xD800) << 10) + (c2 - 0xDC00); i++; }
        }
        if (c < 0x20 || c == '"' || c == '\\') c = '?';
        if (c < 0x80) o[k++] = (char)c;
        else if (c < 0x800) { o[k++] = (char)(0xC0 | c >> 6); o[k++] = (char)(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { o[k++] = (char)(0xE0 | c >> 12); o[k++] = (char)(0x80 | (c >> 6 & 0x3F)); o[k++] = (char)(0x80 | (c & 0x3F)); }
        else { o[k++] = (char)(0xF0 | c >> 18); o[k++] = (char)(0x80 | (c >> 12 & 0x3F)); o[k++] = (char)(0x80 | (c >> 6 & 0x3F)); o[k++] = (char)(0x80 | (c & 0x3F)); }
    }
    o[k] = 0;
}

typedef struct {
    const unsigned char *d; size_t n;
    unsigned ticks; int haveTicks, cut;
    char map[200], chunks[360];
    int dbVer, dbSize, dbOpts;
    int nInfo; size_t info[RH_MAXINFO]; unsigned infoLen[RH_MAXINFO];
} RhCtx;

// the chunks from p on (as long as they are FOLD / DATA) -> where they end
static size_t rh_walk(RhCtx *c, size_t p, size_t end, int depth, const unsigned char *parent) {
    while (p + 28 <= end && (!memcmp(c->d + p, "FOLD", 4) || !memcmp(c->d + p, "DATA", 4))) {
        const unsigned char *t = c->d + p;
        unsigned ver = rh_u32(t + 8), size = rh_u32(t + 12), nlen = rh_u32(t + 16);
        if (nlen > end - p - 28 || size > end - p - 28 - nlen) { c->cut = 1; return p; }
        size_t po = p + 28 + nlen;
        if (!depth) {
            size_t k = strlen(c->chunks);
            snprintf(c->chunks + k, sizeof c->chunks - k, "%s%.8s v%u %u", k ? ", " : "", (const char *)t, ver, size);
        }
        if (!memcmp(t, "DATADATA", 8) && size == 4 && parent && !memcmp(parent, "FOLDPOST", 8)) { c->ticks = rh_u32(c->d + po); c->haveTicks = 1; }
        if (!memcmp(t, "DATASDSC", 8)) {
            for (size_t i = po + 4; i + 9 <= po + size; i++)
                if (!memcmp(c->d + i, "DATA:maps", 9)) {
                    unsigned l = rh_u32(c->d + i - 4);
                    if (l > po + size - i) l = (unsigned)(po + size - i);
                    if (l >= sizeof c->map) l = sizeof c->map - 1;
                    memcpy(c->map, c->d + i, l); c->map[l] = 0; break;
                }
        }
        if (!memcmp(t, "DATABASE", 8)) { c->dbVer = (int)ver; c->dbSize = (int)size; c->dbOpts = size >= 16 ? (int)rh_u32(c->d + po + 12) : -1; }
        if (!memcmp(t, "DATAINFO", 8)) {
            if (c->nInfo < RH_MAXINFO) { c->info[c->nInfo] = po; c->infoLen[c->nInfo] = size; }
            c->nInfo++;
        }
        if (!memcmp(t, "FOLD", 4) && depth < 4) rh_walk(c, po, po + size, depth + 1, t);
        p = po + size;
    }
    return p;
}

// one DATAINFO -> a line; *kind: 0 player, 1 empty closed, 2 empty open, 3 empty other, 4 not read; *team
typedef struct { const unsigned char *b; unsigned n, o; int bad; } RhR;
static unsigned rh_get(RhR *r) { if (r->bad || r->n - r->o < 4 || r->o > r->n) { r->bad = 1; return 0; } unsigned v = rh_u32(r->b + r->o); r->o += 4; return v; }
static const unsigned char *rh_take(RhR *r, unsigned n) { if (r->bad || r->o > r->n || n > r->n - r->o) { r->bad = 1; return NULL; } const unsigned char *p = r->b + r->o; r->o += n; return p; }
static void rh_slot(const unsigned char *b, unsigned n, int k, rechead_out out, int *kind, int *team) {
    RhR r = {b, n, 0, 0}; char name[96] = "", race[40] = "", clan[64] = "";
    unsigned nl = rh_get(&r); const unsigned char *ns = nl <= 256 ? rh_take(&r, nl * 2) : (r.bad = 1, NULL);
    if (ns) rh_u16(ns, nl, name, sizeof name);
    unsigned type = rh_get(&r); int tm = (int)rh_get(&r);
    unsigned rl = rh_get(&r); const unsigned char *rs = rl <= 64 ? rh_take(&r, rl) : (r.bad = 1, NULL);
    if (rs) { unsigned l = rl < sizeof race - 1 ? rl : sizeof race - 1; memcpy(race, rs, l); race[l] = 0; for (unsigned i = 0; i < l; i++) if (race[i] < 0x20 || race[i] > 0x7E) race[i] = '?'; }
    unsigned prof = rh_get(&r); rh_get(&r); unsigned army = rh_get(&r); rh_get(&r); rh_get(&r); int hero = (int)rh_get(&r);
    const unsigned char *rnd = rh_take(&r, 1); unsigned army2 = rh_get(&r);
    rh_take(&r, 4); rh_take(&r, 1);
    unsigned bl = rh_get(&r); rh_take(&r, bl <= 1024 ? bl : (r.bad = 1, 0)); rh_get(&r);
    unsigned cl = rh_get(&r); const unsigned char *cs = cl <= 256 ? rh_take(&r, cl * 2) : (r.bad = 1, NULL);
    if (cs) rh_u16(cs, cl, clan, sizeof clan);
    int racei = (int)rh_get(&r);
    *team = tm;
    if (r.bad) { *kind = 4; out("header: slot %d: %u bytes, not read as a slot (type %u team %d)", k, n, type, tm); return; }
    if (type == 7) {
        *kind = army == 0xFFFFFFFFu && army2 == 0xFFFFFFFFu ? 1 : army == 0 && army2 == 0 ? 2 : 3;
        out("header: slot %d: empty (type 7), %s, team %d", k, *kind == 1 ? "closed (army -1)" : *kind == 2 ? "open (army 0)" : "army neither -1 nor 0", tm);
        return;
    }
    *kind = race[0] ? 0 : 5;                                          // 5: a seat without a race (an observer's)
    out("header: slot %d: type %u team %d race %s (%d) hero %d army %u/%u%s profile %u \"%s\"%s%s%s%s", k, type, tm, race[0] ? race : "-", racei, hero,
        army, army2, rnd && *rnd ? " random" : "", prof, name, clan[0] ? " clan \"" : "", clan, clan[0] ? "\"" : "", r.o != n ? " (bytes left over)" : "");
}

static void rechead_log(const unsigned char *d, size_t n, unsigned mine, rechead_out out) {
    if (n < 0x54) { out("why: the file has %u bytes - less than a replay header (84)", (unsigned)n); return; }
    unsigned build = rh_u32(d), crc = rh_u32(d + 4), z = rh_u32(d + 8); int mark = !memcmp(d + 12, "DOW2_REC", 8);
    if (build != RH_BUILD || z || !mark || crc != mine) {
        char w[200]; w[0] = 0; size_t k;
        if (build != RH_BUILD) { k = strlen(w); snprintf(w + k, sizeof w - k, "build %u, not %u (3.19); ", build, RH_BUILD); }
        if (z) { k = strlen(w); snprintf(w + k, sizeof w - k, "3rd word %08X, not 0; ", z); }
        if (!mark) { k = strlen(w); snprintf(w + k, sizeof w - k, "no DOW2_REC mark; "); }
        if (crc != mine) { k = strlen(w); snprintf(w + k, sizeof w - k, "game data %08X, this game has %08X; ", crc, mine); }
        out("why: the header check (0x42B259) fails - %s", w);
    } else
        out("why: not the header check (build %u, DOW2_REC, game data %08X = this game's) - the game refused what the header describes:", build, crc);
    RhCtx c; memset(&c, 0, sizeof c); c.d = d; c.n = n; c.dbOpts = -1;
    size_t p = 0x54;
    while (p + 36 <= n) {                                             // the chunky blocks: "Relic Chunky" + its head, then chunks
        if (!memcmp(d + p, "Relic Chunky\r\n\x1a\x00", 16)) { unsigned hl = rh_u32(d + p + 24); if (hl < 36 || hl > n - p) { c.cut = 1; break; } p += hl; continue; }
        size_t q = rh_walk(&c, p, n, 0, NULL);
        if (c.cut || q == p) break;                                   // cut off, or the records begin
        p = q;
    }
    char ticks[24]; if (c.haveTicks) snprintf(ticks, sizeof ticks, "%u", c.ticks); else snprintf(ticks, sizeof ticks, "?");
    out("header: %s steps, map %s, chunks: %s%s", ticks, c.map[0] ? c.map : "(none)", c.chunks[0] ? c.chunks : "(none)", c.cut ? " - CUT OFF / a size past the end" : "");
    out("header: DATABASE v%d, %d bytes, %d options", c.dbVer, c.dbSize, c.dbOpts);
    int pl[2] = {0, 0}, other = 0, norace = 0, closed = 0, open = 0, odd = 0;
    for (int k = 0; k < c.nInfo && k < RH_MAXINFO; k++) {
        int kind = 4, team = 0; rh_slot(d + c.info[k], c.infoLen[k], k, out, &kind, &team);
        if (kind == 0) { if (team == 0 || team == 1) pl[team]++; else other++; }
        else if (kind == 5) norace++; else if (kind == 1) closed++; else if (kind == 2) open++; else odd++;
    }
    out("header: %d slots (the game's own replays: 8) - players: team 0: %d, team 1: %d, other teams: %d; without a race: %d; empty: %d closed, %d open%s",
        c.nInfo, pl[0], pl[1], other, norace, closed, open, odd ? "; some not read" : "");
}
#endif
