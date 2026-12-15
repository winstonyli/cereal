/* A fresh store puts a new object behind a pointer field: where the old object lay says nothing of the new one
 * (docs/PROVE_OBLIGATIONS_DESIGN.md, section 14).  fresh_loc_f learns that the old p->nx is not a[0], then re-points p->nx at
 * a call result, which may be a[0]: a FALSE CLAIM, proved while the new object kept the old one's slot and base.
 * fresh_loc_t reads back what it wrote through the new object: true wherever it lies. */
struct N { int v; struct N *nx; };
#pragma cereal ensures $len(return) >= 1
struct N *mkn(void);
int fresh_loc_f(struct N *p, int *a)
{
#pragma cereal requires $len(a) >= 1 && $len(p->nx) >= 1
#pragma cereal ensures return == 1
    p->nx->v = 1;
    a[0] = 2;
    if (p->nx->v != 1) return 1;
    p->nx = mkn();
    a[0] = 2;
    p->nx->v = 3;
    if (a[0] == 2) return 1;
    return 0;
}
int fresh_loc_t(struct N *p, int *a)
{
#pragma cereal requires $len(a) >= 1 && $len(p->nx) >= 1
#pragma cereal ensures return == 1
    p->nx->v = 1;
    a[0] = 2;
    if (p->nx->v != 1) return 1;
    p->nx = mkn();
    a[0] = 2;
    p->nx->v = 3;
    if (p->nx->v == 3) return 1;
    return 0;
}
