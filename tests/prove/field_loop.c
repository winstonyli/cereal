/* Stores to fields in a loop are havoced per region; the invariant carries the facts. */
struct S { int x; int n; };

int fill(struct S *p, unsigned m)
{
#pragma cereal requires m <= $len(p)
#pragma cereal ensures return == 0
    unsigned i;
    for (i = 0; i < m; i++) {
#pragma cereal invariant i <= m
        p[i].n = 1;
        p[i].x = 2;
    }
    return 0;
}

int fill_bad(struct S *p, unsigned m)
{
#pragma cereal ensures return == 0
    unsigned i;
    for (i = 0; i < m; i++) {
#pragma cereal invariant i <= m
        p[i].n = 1;
    }
    return 0;
}
