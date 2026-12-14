#ifndef DRI_MATCH85_POLICY_H
#define DRI_MATCH85_POLICY_H
#include <stddef.h>
#include <stdint.h>

/* Temporary game-day selection only. Native match arrays still hold 85.
   Do not use this policy to trim, reorder or write a dynasty roster. */
enum { MATCH85_ACTIVE = 85, MATCH85_MAX = 100, MATCH85_CHARTS = 35 };
typedef struct { unsigned depth, overall; } Match85Player;

static int match85_better(const Match85Player *p, unsigned a, unsigned b) {
    if (!!p[a].depth != !!p[b].depth) return !!p[a].depth;
    if (p[a].depth && p[a].depth != p[b].depth) return p[a].depth < p[b].depth;
    if (p[a].overall != p[b].overall) return p[a].overall > p[b].overall;
    return a < b;
}

/* Selection is ranked; output keeps original relative order within each
   selected/reserve group. All refs remain present exactly once. */
static int match85_plan(const Match85Player *p, unsigned n, unsigned *order,
                        unsigned *assigned_omitted) {
    unsigned ranked[MATCH85_MAX]; unsigned char selected[MATCH85_MAX] = {0};
    if (!p || !order || !assigned_omitted || n > MATCH85_MAX) return 0;
    *assigned_omitted = 0;
    for (unsigned i = 0; i < n; ++i) {
        if (p[i].overall > 99 || p[i].depth > 30) return 0;
        ranked[i] = i; order[i] = i;
    }
    if (n <= MATCH85_ACTIVE) return 1;
    for (unsigned i = 1; i < n; ++i) {
        unsigned v = ranked[i], j = i;
        while (j && match85_better(p, v, ranked[j-1])) { ranked[j] = ranked[j-1]; --j; }
        ranked[j] = v;
    }
    for (unsigned i = 0; i < MATCH85_ACTIVE; ++i) selected[ranked[i]] = 1;
    unsigned k = 0;
    for (unsigned i = 0; i < n; ++i) if (selected[i]) order[k++] = i;
    for (unsigned i = 0; i < n; ++i) if (!selected[i]) {
        order[k++] = i;
        if (p[i].depth) ++*assigned_omitted;
    }
    return k == n;
}
#endif
