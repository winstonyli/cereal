/* two calls at different sites returning one object (lookup(c, i) with equal i) */
struct N { int k; int j; };
struct C { int nn; };
struct N *lookup(struct C *c, int i);
int two_sites(struct C *c, int i, int j)
{
#pragma cereal ensures return == 1
    struct N *a = lookup(c, i);
    struct N *b = lookup(c, j);
    a->k = 1;
    b->k = 2;
    return a->k;
}
