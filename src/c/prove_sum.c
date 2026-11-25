/* prove_sum.c - the retained contracts of --prove (prove_sum.h). */
#include "c/prove_sum.h"

#include "c/check_int.h"

struct ProveSums {
    Contract **by;          /* indexed by symbol ref (file-scope functions only) */
    size_t n;
};

static void contract_free(Contract *k)
{
    if (!k)
        return;
    vec_free(&k->e->nodes);
    vec_free(&k->e->kids);
    vec_free(&k->e->bytes);
    vec_free(&k->e->params);
    free(k->e);
    vec_free(&k->req);
    vec_free(&k->ens);
    vec_free(&k->psym);
    free(k);
}

static void drop_pool(El *e, Contract *k)
{
    vec_free(&k->req);
    vec_free(&k->ens);
    vec_free(&e->nodes);
    vec_free(&e->kids);
    vec_free(&e->bytes);
    vec_free(&e->params);
    free(e);
    free(k);
}

static bool has_op(const El *e, uint32_t n, int op)
{
    const TNode *t = &e->nodes.data[n];
    uint32_t j;
    if (t->op == op)
        return true;
    for (j = 0; j < t->nkids; j++)
        if (has_op(e, e->kids.data[t->kid0 + j], op))
            return true;
    return false;
}

static void forget(Checker *c, uint32_t sym)
{
    struct ProveSums *p = c->psums;
    if (p && sym < p->n) {
        contract_free(p->by[sym]);
        p->by[sym] = NULL;
    }
}

void sum_retain(Checker *c, uint32_t root)
{
    El *e = xcalloc(1, sizeof *e);
    Contract *k = xcalloc(1, sizeof *k);
    struct ProveSums *p;
    uint32_t j;
    e->c = c;
    if (!tast_specs(e, root, &k->req, &k->ens)) {
        drop_pool(e, k);
        return;
    }
    k->sym = e->fsym;
    k->unlowerable = e->why[0] != 0;
    if (k->unlowerable) {
        k->req.len = k->ens.len = 0;
    } else if (!k->req.len && !k->ens.len) {
        forget(c, k->sym);              /* a redefinition without specs replaces the earlier contract */
        drop_pool(e, k);
        return;
    }
    k->e = e;
    k->stub.e = e;
    for (j = 0; j < e->params.len; j++)
        vec_push(&k->psym, c->cb[e->params.data[j]] - 1);
    for (j = 0; j < k->req.len && !k->call_unusable; j++)
        k->call_unusable = has_op(e, k->req.data[j], TO_SLICEEQ);
    for (j = 0; j < k->ens.len && !k->call_unusable; j++)
        k->call_unusable = has_op(e, k->ens.data[j], TO_SLICEEQ);
    if (!c->psums)
        c->psums = xcalloc(1, sizeof *c->psums);
    p = c->psums;
    if (k->sym >= p->n) {
        size_t n = (size_t)k->sym + 64;
        p->by = xrealloc(p->by, n * sizeof *p->by);
        memset(p->by + p->n, 0, (n - p->n) * sizeof *p->by);
        p->n = n;
    }
    contract_free(p->by[k->sym]);       /* a redefinition: the latest wins */
    p->by[k->sym] = k;
    if (c->opt.dump_sums)
        fprintf(c->opt.tast, "contract %s: %u requires, %u ensures%s%s\n", cident(c, csym(c, k->sym)->name),
                (unsigned)k->req.len, (unsigned)k->ens.len, k->unlowerable ? ", unlowerable" : "",
                k->call_unusable ? ", call_unusable" : "");
}

const Contract *sum_find(Checker *c, uint32_t sym)
{
    struct ProveSums *p = c->psums;
    return p && sym < p->n ? p->by[sym] : NULL;
}

void prove_sums_free(Checker *c)
{
    size_t i;
    if (!c->psums)
        return;
    for (i = 0; i < c->psums->n; i++)
        contract_free(c->psums->by[i]);
    free(c->psums->by);
    free(c->psums);
    c->psums = NULL;
}
