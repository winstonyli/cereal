root='/home/winstonyli/g2r4/x/sv_u/u2/t/src/c/'
def sub(fn, old, new, cnt=1):
    s=open(root+fn).read()
    assert s.count(old)==cnt, (fn, old[:40], s.count(old))
    open(root+fn,'w').write(s.replace(old,new))
sub('prove_run.c','#include "c/prove_memo.h"\n','#include "c/prove_memo.h"\n#include "c/prove_walk.h"\n')
sub('prove_run.c','''/* The state head t's region (number r) starts from:''','''/* ---- the frame of an array the loop stores (u2 prototype) ---- */

static bool new_var(const Ps *ps, const PsNode *n, int wm)
{
    (void)ps;
    return n->op == PS_VAR && n->k >= (uint64_t)wm;
}

/* May the target tree n of a store be evaluated once, at the region start, to give the address every iteration writes?  Only constants,
 * operators, and loads of cells the loop leaves kept (a scalar, a pointer entry or cell, an array nothing in the loop stores). */
static bool inv_tree(Ctx *x, uint32_t n, const uint8_t *st)
{
    const TNode *t = nd(x->L, n);
    uint32_t j;
    switch (t->op) {
    case TO_CONST: case TO_SYM:
        return true;
    case TO_LOAD: {
        uint32_t lv = kid(x->L, n, 0);
        const TNode *l = nd(x->L, lv);
        int c;
        if (l->op == TO_SYM) {
            c = slot_of(x, l->sym, false);
            if (c < 0)
                c = pslot_of(x, l->sym, false);
            return c < 0 || !st[c];
        }
        if (l->op != TO_DEREF && l->op != TO_FIELD)
            return false;
        c = store_cell(x, lv);
        if (c < 0 || st[c])
            return false;
        break;
    }
    case TO_CAST: case TO_UNOP: case TO_BINOP: case TO_PTRADD: case TO_ADDR: case TO_DEREF: case TO_FIELD:
        break;
    default:
        return false;
    }
    for (j = 0; j < t->nkids; j++)
        if (!inv_tree(x, kid(x->L, n, j), st))
            return false;
    return true;
}

/* The address store node n writes, evaluated on the scratch state sc (nothing it logs or owes is kept); false when it is not the same
 * at every iteration: a tree that reads what the loop changes, a term over a variable made at or after the region start (wm), or a refusal. */
static bool inv_addr(Ctx *x, St *sc, uint32_t n, size_t c, const uint8_t *st, size_t wm, Addr *out)
{
    Cfg *L = x->L;
    uint32_t lv = kid(L, n, 0), d = lv, off = 0, gn = x->gnode;
    size_t g = x->goals.len, a = x->acc.len, k = x->kills.len;
    jmp_buf save;
    bool ok = false;
    if (!inv_tree(x, lv, st))
        return false;
    memcpy(&save, &x->jb, sizeof save);
    if (!setjmp(x->jb)) {
        Val p;
        if (nd(L, lv)->op == TO_DEREF)
            p = ev(x, sc, kid(L, lv, 0));
        else
            p = field_base(x, sc, lv, &d, &off);
        if (p.k == V_PTR && (nd(L, lv)->op != TO_DEREF || !x->al.data[p.al].rec) && (int)x->sl.len + farr_of(x, p.al, off) == (int)c) {
            PsSet seen = {0};
            *out = aaddr(x, sc, p, off);
            ok = !(out->slot && ps_any(&x->ps, &seen, out->slot, new_var, (int)wm)) && !ps_any(&x->ps, &seen, out->idx, new_var, (int)wm);
            ps_set_free(&seen);
        }
    }
    memcpy(&x->jb, &save, sizeof save);
    x->L = L;
    x->pool = NULL;
    x->args = NULL;
    x->atens = false;
    x->inspec = false;
    x->gnode = gn;
    x->goals.len = g;
    x->acc.len = a;
    x->kills.len = k;
    return ok;
}

/* The memory of field array cell c at the head of a loop whose stores to it all write one address each (the same at every iteration):
 * the arrival memory with each such address holding a fresh value; 0 when some store's address varies. */
static PsT frame_mem(Ctx *x, const St *s, size_t c, const uint8_t *in, const uint8_t *st, size_t wm)
{
    const El *e = x->L->e;
    St *sc = st_copy(x, s);
    VEC(Addr) ads = {0};
    PsT m = s->loc[c];
    uint32_t i;
    size_t j;
    bool ok = true;
    for (i = 0; ok && i < e->nodes.len; i++) {
        Addr ad;
        bool dup = false;
        if (!in[i] || e->nodes.data[i].op != TO_STORE || store_cell(x, e->kids.data[e->nodes.data[i].kid0]) != (int)c)
            continue;
        if (!(ok = inv_addr(x, sc, i, c, st, wm, &ad)))
            break;
        for (j = 0; j < ads.len; j++)
            dup |= ads.data[j].slot == ad.slot && ads.data[j].idx == ad.idx;
        if (!dup)
            vec_push(&ads, ad);
    }
    for (j = 0; ok && j < ads.len; j++)
        m = mem_put(x, m, ads.data[j], ps_fresh(&x->ps, PS_BV, x->fa.data[c - x->sl.len].w));
    vec_free(&ads);
    return ok ? m : 0;
}

/* The state head t's region (number r) starts from:''')
sub('prove_run.c','''    s = st_copy(x, merge(x, list));
    for (i = 0; i < st_cells(x); i++)
        if (st[i])
            s->loc[i] = st[i] & LS_STALE ? 0 : cell_fresh(x, i, r);
    return s;''','''    s = st_copy(x, merge(x, list));
    wm = x->ps.v.len;
    for (i = 0; i < st_cells(x); i++)
        if (st[i] && (i < x->sl.len || st[i] != LS_FRESH))
            s->loc[i] = st[i] & LS_STALE ? 0 : cell_fresh(x, i, r);
    for (i = x->sl.len; i < st_cells(x); i++)
        if (st[i] == LS_FRESH) {
            PsT m = getenv("U2_OFF") ? 0 : frame_mem(x, s, i, loop_nodes(x, t), st, wm);
            s->loc[i] = m ? m : cell_fresh(x, i, r);
        }
    return s;''')
sub('prove_run.c','''    St *list = NULL, *s, *q;
    size_t i;
    if (!x->arr[t])''','''    St *list = NULL, *s, *q;
    size_t i, wm;
    if (!x->arr[t])''')
print('ok')
