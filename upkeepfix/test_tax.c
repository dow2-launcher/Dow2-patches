// the tax itself, natively: gcc -O2 -o /tmp/test_tax upkeepfix/test_tax.c && /tmp/test_tax. Any order of the same army -> the same bits.
#include <stdio.h>
#include "tax.h"
static model M(float perMin, int pop) { model m = {{perMin / 600, 0, 0, 0}, pop}; return m; }
static float run(model *a, int n, int over) { model b[64]; float o[4]; memcpy(b, a, n * sizeof *a); tax(b, n, over, o); return o[0]; }
static int bad; static void near_(const char *w, float got, float want) { int ok = got * 600 > want - .02 && got * 600 < want + .02; bad += !ok; printf("%s %-46s %.2f (want %.2f)\n", ok ? "PASS" : "FAIL", w, got * 600, want); }
int main(void) {
    model a[64]; int n = 0;
    a[n++] = M(57.4f, 21); for (int i = 0; i < 10; i++) a[n++] = M(7.65f, 3);
    near_("Baneblade + 30 pop of infantry", run(a, n, 21), 57.4f); near_("the same, 1 pop above", run(a, n, 1), 57.4f / 21);
    near_("30 pop: nothing", run(a, n, 0), 0); near_("24 above: tank + one trooper", run(a, n, 24), 65.05f);
    n = 0; for (int i = 0; i < 3; i++) a[n++] = M(20.4f, 7); for (int i = 0; i < 3; i++) a[n++] = M(12.75f, 5);
    near_("scouts lost: 36 pop = 6/7 of a terminator", run(a, n, 6), 20.4f * 6 / 7);
    n = 0; a[n++] = M(57.4f, 21); a[n++] = M(25.5f, 5); a[n++] = M(20.4f, 7); a[n++] = M(10.8f, 5); a[n++] = M(8.6f, 4); a[n++] = M(7.6f, 4); a[n++] = M(6.5f, 3); a[n++] = M(7.65f, 3);
    unsigned r = 1; int diff = 0, down = 0;
    for (int over = 0; over <= 52; over++) { float w = run(a, n, over); for (int k = 0; k < 2000; k++) {
        for (int i = n - 1; i > 0; i--) { r = r * 1103515245u + 12345u; int j = (r >> 16) % (i + 1); model t = a[i]; a[i] = a[j]; a[j] = t; }
        float g = run(a, n, over); diff += memcmp(&g, &w, 4) != 0; } if (over && w <= run(a, n, over - 1)) down++; }
    printf("%s 106000 shuffled armies: %d differ; more population never cheaper: %d breaks\n", diff || down ? "FAIL" : "PASS", diff, down); bad += diff + down;
    // buying a model never lowers the upkeep, losing one never raises it
    int wrong = 0; for (int k = 0; k < 200000; k++) { int m = 0, p = 0; model b[64]; for (int i = 0; i < 12; i++) { r = r * 1103515245u + 12345u; b[m] = a[(r >> 16) % n]; p += b[m++].pop; }
        float w = run(b, m, p - 30), l = run(b, m - 1, p - b[m - 1].pop - 30); wrong += l > w * 1.00001f; }
    printf("%s 200000 random armies: losing a model raised the upkeep %d times\n", wrong ? "FAIL" : "PASS", wrong); return bad + wrong != 0;
}
