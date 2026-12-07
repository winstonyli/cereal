/* prove_sum.c - the retained contracts of --prove (prove_sum.h). */
#include "c/prove_sum.h"

#include "c/cexpr_int.h"
#include "c/check_int.h"
#include "c/prove_smt.h"

struct ProveSums {
    Contract **by;          /* indexed by symbol ref (file-scope functions only) */
    uint8_t *defd;          /* ... and whether the function's definition came before this point */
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

static struct ProveSums *room(Checker *c, uint32_t sym)
{
    struct ProveSums *p;
    if (!c->psums)
        c->psums = xcalloc(1, sizeof *c->psums);
    p = c->psums;
    if (sym >= p->n) {
        size_t n = (size_t)sym + 64;
        p->by = xrealloc(p->by, n * sizeof *p->by);
        p->defd = xrealloc(p->defd, n);
        memset(p->by + p->n, 0, (n - p->n) * sizeof *p->by);
        memset(p->defd + p->n, 0, n - p->n);
        p->n = n;
    }
    return p;
}

void sum_retain(Checker *c, uint32_t root)
{
    El *e = xcalloc(1, sizeof *e);
    Contract *k = xcalloc(1, sizeof *k), *old;
    struct ProveSums *p;
    uint32_t j;
    bool proto = ntag(c, root) == N_INIT_DECL;
    e->c = c;
    if (!(proto ? tast_proto_specs(e, root, &k->req, &k->ens) : tast_specs(e, root, &k->req, &k->ens))) {
        drop_pool(e, k);
        return;
    }
    k->sym = e->fsym;
    k->proto = proto;
    k->unlowerable = e->why[0] != 0;
    old = (Contract *)sum_find(c, k->sym);
    if (!proto)
        room(c, k->sym)->defd[k->sym] = 1;
    if (k->unlowerable) {
        k->req.len = k->ens.len = 0;
    } else if (!k->req.len && !k->ens.len) {
        if (!proto && old && !old->proto)
            forget(c, k->sym);          /* a redefinition without specs replaces the earlier contract */
        drop_pool(e, k);                /* a prototype's stays: the definition inherits it */
        return;
    }
    if (proto && !old && c->psums && k->sym < c->psums->n && c->psums->defd[k->sym] && (k->req.len || k->ens.len)) {
        cerror(c, cnode_loc(c, root), "contract on the declaration of '%s' after its definition",
               cident(c, csym(c, k->sym)->name));
        drop_pool(e, k);
        return;
    }
    if (old && (old->proto || proto)) {  /* one contract per function: on its prototype or on its definition */
        cerror(c, cnode_loc(c, root), "contract on both the declaration and the definition of '%s'",
               cident(c, csym(c, k->sym)->name));
        drop_pool(e, k);
        return;
    }
    k->e = e;
    k->stub.e = e;
    tast_psym(e, &k->psym);
    for (j = 0; j < k->req.len && !k->call_unusable; j++)
        k->call_unusable = has_op(e, k->req.data[j], TO_SLICEEQ);
    for (j = 0; j < k->ens.len && !k->call_unusable; j++)
        k->call_unusable = has_op(e, k->ens.data[j], TO_SLICEEQ);
    p = room(c, k->sym);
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

void prove_end(Checker *c)
{
    ps_close(c->psv);
    c->psv = NULL;
}

void prove_free(Checker *c)
{
    size_t i;
    prove_end(c);
    if (!c->psums)
        return;
    for (i = 0; i < c->psums->n; i++)
        contract_free(c->psums->by[i]);
    free(c->psums->by);
    free(c->psums->defd);
    free(c->psums);
    c->psums = NULL;
}
