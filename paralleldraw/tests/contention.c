// Standalone 32-bit Windows test. No game or DLL installation.
// i686-w64-mingw32-gcc -O2 -o build/contention.exe paralleldraw/tests/contention.c -static-libgcc
#include "../paralleldraw.c"
#include <assert.h>

#define ITERATIONS 20000
static HANDLE start;
static LONG owners[4], readers[4], failures;

static DWORD WINAPI exercise(void *arg) {
    Ctx *c = arg;
    WaitForSingleObject(start, INFINITE);
    for (int i = 0; i < ITERATIONS; ++i) {
        lk_x(c, LK_AT);
        lk_x(c, LK_AT);
        if (InterlockedIncrement(&owners[LK_AT]) != 1) InterlockedIncrement(&failures);
        lk_unx(c, LK_AT);
        if (g_wr[LK_AT][0] != c->id + 1) InterlockedIncrement(&failures);
        InterlockedDecrement(&owners[LK_AT]);
        lk_unx(c, LK_AT);
        int k = (i & 1) ? LK_SH : LK_MAT;
        if (((i / 2 + c->id) % 7) == 0) {
            lk_x(c, k);
            if (InterlockedIncrement(&owners[k]) != 1 || InterlockedCompareExchange(&readers[k], 0, 0))
                InterlockedIncrement(&failures);
            InterlockedDecrement(&owners[k]);
            lk_unx(c, k);
        } else {
            acq_s(c, k);
            InterlockedIncrement(&readers[k]);
            if (InterlockedCompareExchange(&owners[k], 0, 0)) InterlockedIncrement(&failures);
            InterlockedDecrement(&readers[k]);
            rel_s(c, k);
        }
        count_event(&c->stats.models);
    }
    return 0;
}

static void run(int n, int stats) {
    HANDLE threads[MAXT];
    g_nworkers = n - 1;
    g_stats = stats;
    start = CreateEventW(NULL, TRUE, FALSE, NULL);
    assert(start);
    memset(g_ctx, 0, sizeof g_ctx);
    for (int i = 0; i < n; ++i) {
        g_ctx[i].id = i;
        threads[i] = CreateThread(NULL, 0, exercise, &g_ctx[i], 0, NULL);
        assert(threads[i]);
    }
    SetEvent(start);
    DWORD result = WaitForMultipleObjects(n, threads, TRUE, 30000);
    assert(result == WAIT_OBJECT_0);
    DWORD waits = 0;
    for (int i = 0; i < n; ++i) {
        Ctx *c = &g_ctx[i];
        assert(!c->spin_k);
        for (int k = 0; k < 4; ++k) assert(!c->rd[k] && !c->x[k] && !g_wr[k][0]);
        assert(sample_count(&c->stats.models) == (stats ? ITERATIONS : 0));
        waits += sample_count(&c->stats.waits[LK_AT]);
        CloseHandle(threads[i]);
    }
    assert(stats || !waits);
    assert(!failures);
    CloseHandle(start);
    printf("threads=%d stats=%d iterations=%d waits=%lu OK\n", n, stats, n * ITERATIONS, waits);
}
int main(void) {
    for (int stats = 0; stats <= 1; ++stats) {
        run(1, stats);
        run(4, stats);
        run(8, stats);
        run(MAXT, stats);
    }
    return 0;
}
