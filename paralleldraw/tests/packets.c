// Standalone duplicate detection tests, no game needed.
// i686-w64-mingw32-gcc -O2 -o build/packets.exe paralleldraw/tests/packets.c -static-libgcc
#include "../paralleldraw.c"
#include <assert.h>

static Emit arena[2][MAXI];
static void prepare(int n) {
    for (int t = 0; t < 2; ++t) g_ctx[t].arena[0] = arena[t];
    for (int i = 0; i < n; ++i) {
        g_items[0][i] = (Item){.thr = i % 2, .start = i, .n = 1};
        arena[i % 2][i].pkt = (void *)(ULONG_PTR)(i * 64 + 0x10000);
    }
}
int main(void) {
    // A model listed twice stays attached to its first slot. Depths are independent.
    for (int i = 0; i < MAXI; i++) {
        void *obj = (void *)(ULONG_PTR)(i * 128 + 0x20000);
        assert(!find_item(0, obj));
        assert(insert_item(0, obj, i));
        assert(!insert_item(0, obj, 0));
        assert(find_item(0, obj) == &g_items[0][i]);
        assert(!find_item(1, obj));
    }
    assert(g_nhused[0] == MAXI);
    // Full probe chain leaves the next model for the original walk.
    void *other = (void *)0x10000;
    unsigned base = hobj(other);
    for (int i = 0; i < 32; i++) g_hash[1][(base+i) & (HB-1)] = 1;
    assert(!insert_item(1, other, 0) && !find_item(1, other));
    assert(!g_nhused[1]);

    prepare(MAXI);
    mark_dups(0, MAXI);
    for (int i = 0; i < MAXI; ++i) assert(!g_items[0][i].rebuild);

    // Last index, cross-worker aliases, triple use, unaffected neighbours.
    arena[1][1].pkt = arena[0][2].pkt = arena[1][MAXI-1].pkt;
    mark_dups(0, MAXI);
    for (int i = 0; i < MAXI; ++i)
        assert(g_items[0][i].rebuild == (i == 1 || i == 2 || i == MAXI-1));

    // Two emissions from the same item.
    prepare(2);
    g_items[0][0].n = 2;
    arena[0][1].pkt = arena[0][0].pkt;
    mark_dups(0, 2);
    assert(g_items[0][0].rebuild && !g_items[0][1].rebuild);

    // Reuse a generation with the same keys. Old entries must be ignored.
    s_gen = 0xffff;
    prepare(MAXI);
    mark_dups(0, MAXI);
    assert(s_gen == 1 && !s_overflow);
    for (int i = 0; i < MAXI; ++i) assert(!g_items[0][i].rebuild);

    // All keys have the same 15-bit hash. Multiplicative inverse modulo 2^32.
    unsigned inv = 1;
    for (int i = 0; i < 5; ++i) inv *= 2 - 2654435761u * inv;
    for (unsigned i = 0, h = 1; i < 65; ++h) {
        assert(h < (1u << 17));
        unsigned key = h * inv;
        if (key >= (1u << 30)) continue;
        arena[i % 2][i].pkt = (void *)(ULONG_PTR)(key << 2);
        ++i;
    }
    mark_dups(0, 64);
    assert(!s_overflow);
    for (int i = 0; i < 64; ++i) assert(!g_items[0][i].rebuild);
    mark_dups(0, 65);
    assert(s_overflow == 1);
    for (int i = 0; i < 65; ++i) assert(g_items[0][i].rebuild);
    puts("unique, aliases, generation wrap, collision fallback OK");
    return 0;
}
