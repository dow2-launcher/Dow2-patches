// UpkeepFix: the upkeep of an army, dearest models first, only for the population above the threshold. No engine, no Windows:
// test_tax.c runs it natively.
#include <string.h>
typedef struct { float u[4]; int pop; } model;

static int before(const model *a, const model *b) {     // a is taxed before b
    for (int i = 0; i < 4; i++) if (a->u[i] != b->u[i]) return a->u[i] > b->u[i];
    return a->pop < b->pop;
}
static void tax(model *m, int n, int over, float out[4]) {
    for (int i = 1; i < n; i++) {                       // insertion sort: armies are ~20-80 models
        model t = m[i]; int j = i;
        while (j > 0 && before(&t, &m[j - 1])) { m[j] = m[j - 1]; j--; }
        m[j] = t;
    }
    out[0] = out[1] = out[2] = out[3] = 0;
    for (int i = 0; i < n && over > 0; i++) {
        if (m[i].pop <= over) { for (int k = 0; k < 4; k++) out[k] += m[i].u[k]; }
        else { float part = (float)over / (float)m[i].pop; for (int k = 0; k < 4; k++) out[k] += m[i].u[k] * part; }
        over -= m[i].pop;
    }
}
