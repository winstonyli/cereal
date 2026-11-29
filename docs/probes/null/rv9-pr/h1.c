struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct T3 { struct T t; int j; };
struct W { struct S *s; int k; };
struct P { struct S *arr; int n; };
struct A { struct S e[3]; int k; };
struct L { struct L *next; int *d; int v; };
struct Q { int *buf; int *other; };
void init(struct S *s);
void clear(struct S *s);
void other(int k);
int ok(int k);
int cond(struct S *s);
struct S *mk(void);
struct S *pick(struct S *s);
int **addr(struct S *s);
int *getb(struct S *s);
void clr_ip(int **pp);
void clr_t(struct T *t);
void clr_t3(struct T3 *t);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_q(struct Q *q);
void clr_a(struct A *q);
void clr_p(struct P *q);
void die(void) __attribute__((noreturn));
int rec(struct S *s, int n);
int *lookup(int c);
void use(int *p);
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);

/* ---- routes: direct, parent, grandparent ---- */
int h_direct(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    init(s);
    if (!s->buf) return a[100];
    return 0;
}
int h_parent(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    clr_t(t);
    if (!t->in.buf) return a[100];
    return 0;
}
int h_gp(struct T3 *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->t.in.buf) return 0;
    clr_t3(t);
    if (!t->t.in.buf) return a[100];
    return 0;
}
int h_gp_mid(struct T3 *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->t.in.buf) return 0;
    clr_t(&t->t);
    if (!t->t.in.buf) return a[100];
    return 0;
}
int h_gp_leaf(struct T3 *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->t.in.buf) return 0;
    clear(&t->t.in);
    if (!t->t.in.buf) return a[100];
    return 0;
}
int h_deep_ptr(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s->buf) return 0;
    clr_w(w);
    if (!w->s->buf) return a[100];
    return 0;
}
int h_deep_ptr_leaf(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s->buf) return 0;
    init(w->s);
    if (!w->s->buf) return a[100];
    return 0;
}
/* callee takes address of the field */
int h_addr_field(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clr_ip(&s->buf);
    if (!s->buf) return a[100];
    return 0;
}
/* callee returns the address of the field then we store through it */
int h_ret_addr(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    int **pp = addr(s);
    *pp = 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_ret_addr2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    *addr(s) = 0;
    if (!s->buf) return a[100];
    return 0;
}
/* callee returns a pointer into the struct */
int h_ret_inner(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = getb(s);
    if (!s->buf) return 0;
    other(0);
    if (!s->buf) return a[100];
    return p == 0;
}
int h_pick(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = pick(s);
    if (!s->buf) return 0;
    clear(t);
    if (!s->buf) return a[100];
    return 0;
}
int h_pick2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = pick(s);
    if (!t->buf) return 0;
    clear(s);
    if (!t->buf) return a[100];
    return 0;
}
int h_pick3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = pick(s);
    if (!t->buf) return 0;
    if (!s->buf) return a[100];
    return 0;
}
/* sibling fields */
int h_sib(struct Q *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->buf) return 0;
    use(q->other);
    if (!q->buf) return a[100];
    return 0;
}
int h_sib2(struct Q *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->buf) return 0;
    if (!q->other) return 0;
    clr_q(q);
    if (!q->buf || !q->other) return a[100];
    return 0;
}
int h_sib3(struct Q *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->buf) return 0;
    if (!q->other) return a[100];
    return 0;
}
int h_sib4(struct Q *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (q->buf) { if (q->other) return 0; }
    if (q->other) { if (!q->buf) return a[100]; }
    return 0;
}
/* recursion */
int h_rec(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (n > 0) h_rec(s, a, n - 1);
    if (!s->buf) return a[100];
    return 0;
}
int h_rec2(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    rec(s, n);
    if (!s->buf) return a[100];
    return 0;
}
/* calls in loop conditions */
int h_while_call(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    while (ok(1)) {
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_while_call2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    while (cond(s)) { }
    if (!s->buf) return a[100];
    return 0;
}
int h_for_cond(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int i;
    if (!s->buf) return 0;
    for (i = 0; cond(s); i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_do_while(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    do {
        if (!s->buf) return a[100];
    } while (cond(s));
    return 0;
}
int h_for_incr(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i += ok(i)) {
#pragma cereal invariant i >= 0
        if (!s->buf) return a[100];
    }
    return 0;
}
/* ?: arms */
int h_cond_arm(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int r;
    if (!s->buf) return 0;
    r = c ? cond(s) : 0;
    if (!s->buf) return a[100];
    return r;
}
int h_cond_arm2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int r;
    if (!s->buf) return 0;
    r = c ? 0 : cond(s);
    if (!s->buf) return a[100];
    return r;
}
int h_cond_test(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int r;
    if (!s->buf) return 0;
    r = cond(s) ? 1 : 2;
    if (!s->buf) return a[100];
    return r;
}
int h_cond_inner(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    return c ? (cond(s) ? 1 : (!s->buf ? a[100] : 0)) : 0;
}
int h_cond_inner2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    return c ? (cond(s), !s->buf ? a[100] : 0) : 0;
}
/* && || right operands */
int h_and_r(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c && cond(s)) { }
    if (!s->buf) return a[100];
    return 0;
}
int h_or_r(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c || cond(s)) { }
    if (!s->buf) return a[100];
    return 0;
}
int h_and_same(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (cond(s) && !s->buf) return a[100];
    return 0;
}
int h_or_same(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (!cond(s) || !s->buf) return a[100];
    return 0;
}
int h_and_left_call(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (cond(s) && s->buf) return 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_or_chain(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf && (cond(s), !s->buf)) return a[100];
    return 0;
}
int h_call_in_arg(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    other(cond(s));
    if (!s->buf) return a[100];
    return 0;
}
int h_call_eval_order(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    return (s->buf ? 1 : 0) + cond(s) + (s->buf ? 1 : a[100]);
}
int h_call_eval_order2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    return cond(s) + (s->buf ? 1 : a[100]);
}
int h_call_eval_order3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    return (s->buf ? 1 : a[100]) + cond(s);
}
int h_arg_after_call(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    other(cond(s) + (!s->buf ? a[100] : 0));
    return 0;
}
/* spec contracts with calls */
#pragma cereal ensures $result == 0 || s->buf != 0
int ctr(struct S *s);
int h_ensures_s(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (ctr(s) == 0) return 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_ensures_s2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (ctr(s) == 0) return 0;
    if (!s->buf) return a[100];
    return 0;
}
#pragma cereal ensures s->buf == 0
void nullit(struct S *s);
int h_ensures_null(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    nullit(s);
    if (!s->buf) return a[100];
    return 0;
}
#pragma cereal requires s->buf != 0
void needs_buf(struct S *s);
int h_req_buf(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    other(1);
    needs_buf(s);
    return a[100];
}
int h_req_buf2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    needs_buf(s);
    return a[100];
}
#pragma cereal requires $len(a) >= 4 && s->buf != 0
int h_requires_buf(struct S *s, int *a)
{
    other(1);
    if (!s->buf) return a[100];
    return 0;
}
int h_requires_buf2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf != 0
    if (!s->buf) return a[100];
    return 0;
}
int h_requires_buf3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4 && s->buf == 0
    if (s->buf) return a[100];
    return 0;
}
#pragma cereal ensures $result != 0
int *retnn(void);
int h_ret_nn(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = retnn();
    if (!p) return a[100];
    return 0;
}
/* ---- merges ---- */
int h_ifelse(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) other(1); else other(2);
    if (!s->buf) return a[100];
    return 0;
}
int h_ifelse_mixed(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) { } else { init(s); }
    if (!s->buf) return a[100];
    return 0;
}
int h_ifelse_both_guard(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) { if (!s->buf) return 0; } else { if (!s->buf) return 0; init(s); }
    if (!s->buf) return a[100];
    return 0;
}
int h_ifelse_guard_one(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) { if (!s->buf) return 0; } else { other(1); }
    if (c && !s->buf) return a[100];
    return 0;
}
int h_join_guard_other(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) { if (!s->buf) return 0; }
    if (!c && !s->buf) return a[100];
    return 0;
}
int h_switch(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    switch (c) {
    case 0: break;
    case 1: init(s); break;
    default: break;
    }
    if (!s->buf) return a[100];
    return 0;
}
int h_switch_fall(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    switch (c) {
    case 0: other(1);
    case 1: break;
    case 2: init(s);
    default: break;
    }
    if (!s->buf) return a[100];
    return 0;
}
int h_switch_guard(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    switch (c) {
    case 0: if (!s->buf) return 0; break;
    case 1: init(s); break;
    }
    if (c == 0 && !s->buf) return a[100];
    return 0;
}
int h_switch_guard2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    switch (c) {
    case 0: if (!s->buf) return 0; break;
    case 1: init(s); break;
    default: break;
    }
    if (!s->buf) return a[100];
    return 0;
}
int h_goto_back(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (n > 0) goto L;
    if (!s->buf) return a[100];
    return 0;
L:
    init(s);
    if (!s->buf) return a[100];
    return 0;
}
int h_goto_fwd(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (n > 0) goto L;
    init(s);
L:
    if (!s->buf) return a[100];
    return 0;
}
int h_goto_out(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf) {
        if (n) goto out;
        init(s);
    }
    if (!s->buf) return a[100];
out:
    return 0;
}
int h_goto_cleanup(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int r = 0;
    if (!s->buf) goto out;
    if (n) { init(s); goto out; }
    r = 1;
out:
    if (r == 0 && n && !s->buf) return a[100];
    if (r == 0 && n) { if (s->buf) return 0; return a[100]; }
    return r;
}
int h_early_ret(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) { init(s); return 1; }
    if (!s->buf) return a[100];
    return 0;
}
int h_early_ret2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) { init(s); }
    else return 5;
    if (!s->buf) return a[100];
    return 0;
}
int h_noreturn(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) { clear(s); die(); }
    if (!s->buf) return a[100];
    return 0;
}
int h_noreturn2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (s->buf) { if (c) die(); }
    if (!s->buf) { other(1); }
    if (!s->buf) return a[100];
    return 0;
}
int h_noreturn3(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    die();
    if (!s->buf) return a[100];
    return 0;
}
int h_noreturn4(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) { clear(s); if (s->buf) die(); }
    return a[100];
}
/* ---- loops ---- */
int h_loop_break(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (i == 2) { init(s); break; }
    }
    if (!s->buf) return a[100];
    return 0;
}
int h_loop_break2(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (i == 2) break;
        init(s);
    }
    if (!s->buf) return a[100];
    return 0;
}
int h_loop_cont(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (i == 1) continue;
        init(s);
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_loop_cont2(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) continue;
        init(s);
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_loop_end_call(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) return 0;
        if (i > 0 && !s->buf) return a[100];
        init(s);
    }
    return 0;
}
int h_loop_top_test(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    int seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && seen >= 0
        if (!s->buf) { if (seen) return a[100]; return 0; }
        seen = 1;
        clear(s);
    }
    return 0;
}
int h_loop_guard_before_nocall(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) return a[100];
    }
    other(1);
    return 0;
}
int h_loop_call_before(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    init(s);
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_loop_nested_in(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i, j;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
            if (j == 1) init(s);
        }
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_loop_nested_in2(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
            if (!s->buf) return a[100];
            init(s);
        }
    }
    return 0;
}
int h_loop_nested_guard_inner(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && j <= n
            if (!s->buf) return 0;
        }
        init(s);
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_loop_while1(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    while (1) {
        if (!s->buf) return a[100];
        clear(s);
    }
}
int h_loop_after_loop_test(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
    }
    clear(s);
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
int h_loop_nocall_fn_test(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
    }
    if (!s->buf) return a[100];
    return 0;
}
/* ---- aliases and pointer locals ---- */
int h_alias(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = s;
    if (!t->buf) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
int h_alias2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = s;
    if (!t->buf) return 0;
    if (!s->buf) return 0;
    clear(t);
    if (!s->buf) return a[100];
    return 0;
}
int h_local_bound(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *b = s->buf;
    if (!b) return 0;
    other(2);
    if (!s->buf) return a[100];
    return 0;
}
int h_local_bound2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *b = s->buf;
    if (!s->buf) return 0;
    other(2);
    if (!b) return a[100];
    return 0;
}
int h_local_bound3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    int *b = s->buf;
    clear(s);
    if (!b) return a[100];
    return 0;
}
int h_local_bound4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clear(s);
    int *b = s->buf;
    if (!b) return a[100];
    return 0;
}
int h_local_bound5(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *b = s->buf;
    if (!b) return 0;
    clear(s);
    int *c = s->buf;
    if (!c) return a[100];
    return 0;
}
int h_local_struct(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = w->s;
    if (!t->buf) return 0;
    clr_w(w);
    if (!t->buf) return a[100];
    return 0;
}
int h_local_struct2(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = w->s;
    if (!t) return 0;
    clr_w(w);
    if (!w->s) return a[100];
    return 0;
}
int h_local_struct3(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = w->s;
    if (!t) return 0;
    other(1);
    if (!t) return a[100];
    return 0;
}
int h_local_struct4(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    struct S *t = w->s;
    clr_w(w);
    if (!t) return a[100];
    return 0;
}
int h_field_of_field_alias(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *in = &t->in;
    if (!in->buf) return 0;
    clr_t(t);
    if (!t->in.buf) return a[100];
    return 0;
}
int h_field_of_field_alias2(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *in = &t->in;
    if (!t->in.buf) return 0;
    clear(in);
    if (!t->in.buf) return a[100];
    return 0;
}
int h_field_of_field_alias3(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *in = &t->in;
    if (!t->in.buf) return 0;
    clear(in);
    if (!in->buf) return a[100];
    return 0;
}
/* ---- arrays of structs, pointer fields ---- */
int h_arr_two(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p->arr[0].buf) return 0;
    if (!p->arr[1].buf) return a[100];
    return 0;
}
int h_arr_two_b(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p->arr[0].buf) { if (!p->arr[1].buf) return a[100]; }
    return 0;
}
int h_arr_var(struct P *p, int *a, int i, int j)
{
#pragma cereal requires $len(a) >= 4
    if (!p->arr[i].buf) return 0;
    if (!p->arr[j].buf) return a[100];
    return 0;
}
int h_arr_var_call(struct P *p, int *a, int i)
{
#pragma cereal requires $len(a) >= 4
    if (!p->arr[i].buf) return 0;
    clr_p(p);
    if (!p->arr[i].buf) return a[100];
    return 0;
}
int h_arr_var_call2(struct P *p, int *a, int i)
{
#pragma cereal requires $len(a) >= 4
    if (!p->arr[i].buf) return 0;
    clear(&p->arr[i + 1]);
    if (!p->arr[i].buf) return a[100];
    return 0;
}
int h_arr_ptr_elem(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *e = &p->arr[1];
    if (!p->arr[0].buf) return 0;
    if (!e->buf) return a[100];
    return 0;
}
int h_arr_ptr_elem2(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *e = p->arr + 1;
    if (!p->arr->buf) return 0;
    if (!e->buf) return a[100];
    return 0;
}
int h_arr_ptr_elem3(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *e = p->arr + 1;
    if (!e->buf) return 0;
    clear(p->arr);
    if (!e->buf) return a[100];
    return 0;
}
int h_arr_inl(struct A *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->e[0].buf) return 0;
    if (!q->e[1].buf) return a[100];
    return 0;
}
int h_arr_inl2(struct A *q, int *a, int i)
{
#pragma cereal requires $len(a) >= 4 && i >= 0 && i < 3
    if (!q->e[0].buf) return 0;
    if (!q->e[i].buf) return a[100];
    return 0;
}
int h_arr_inl3(struct A *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->e[2].buf) return 0;
    clr_a(q);
    if (!q->e[2].buf) return a[100];
    return 0;
}
int h_arr_inl4(struct A *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q->e[2].buf) return 0;
    clear(&q->e[1]);
    if (!q->e[2].buf) return a[100];
    return 0;
}
int h_arr_inl5(struct A *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (q->e[0].buf && q->e[1].buf && !q->e[2].buf) return a[100];
    return 0;
}
int h_arr_loop(struct P *p, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!p->arr[i].buf) return 0;
    }
    if (!p->arr[0].buf) return a[100];
    return 0;
}
int h_arr_loop2(struct P *p, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2
    int i;
    if (!p->arr[0].buf) return 0;
    for (i = 1; i < n; i++) {
#pragma cereal invariant i >= 1 && i <= n
        if (!p->arr[i].buf) return a[100];
    }
    return 0;
}
int h_arr_loop3(struct P *p, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!p->arr[i].buf) { if (i > 0) return a[100]; return 0; }
    }
    return 0;
}
int h_arr_loop4(struct P *p, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (p->arr[i].buf) continue;
        if (i > 0 && p->arr[i - 1].buf) return a[100];
    }
    return 0;
}
/* linked structures */
int h_list(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->d) return 0;
    if (!l->next->d) return a[100];
    return 0;
}
int h_list2(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return a[100];
    return 0;
}
int h_list3(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    clr_l(l);
    if (!l->next) return a[100];
    return 0;
}
int h_list4(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->d) return 0;
    clr_l(l->next);
    if (!l->next->d) return a[100];
    return 0;
}
int h_list5(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return 0;
    if (!l->next->next->d) return a[100];
    return 0;
}
int h_list6(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!l->next) return 0;
    if (!l->next->next) return 0;
    clr_l(l);
    if (!l->next || !l->next->next) return a[100];
    return 0;
}
int h_list_walk(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *p = l;
    if (!p->next) return 0;
    p = p->next;
    if (!p->next) return a[100];
    return 0;
}
int h_list_walk2(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *p = l->next;
    if (!p) return 0;
    if (!l->next) return a[100];
    return 0;
}
int h_list_walk3(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *p = l->next;
    if (!p) return 0;
    p = p->next;
    if (!l->next->next) return a[100];
    return 0;
}
/* ---- param_rec vs path ---- */
int h_param_field_struct(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return a[100];
    return 0;
}
int h_param_field_struct2(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (w->s) return 0;
    return a[100];
}
int h_param_field_struct3(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    if (!w->s) return a[100];
    clr_w(w);
    if (!w->s) return a[100];
    return 0;
}
int h_param_field_struct4(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w) return a[100];
    if (!w->s) return a[100];
    return 0;
}
int h_param_passes_field(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    clr_w(w);
    if (w->s) return 0;
    return a[100];
}
int h_param_struct_ptr(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s) return 0;
    return a[100];
}
int h_param_struct_ptr_cmp(struct S *s, struct S *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (s == t) return 0;
    return a[100];
}
int h_param_int_ptr(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p) return 0;
    return a[100];
}
int h_param_int_ptr_call(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    clr_ip(&p);
    if (!p) return a[100];
    return 0;
}
int h_param_int_ptr_call2(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    other(1);
    if (!p) return a[100];
    return 0;
}
int h_param_nn_use(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    need(p);
    if (!p) return a[100];
    return 0;
}
int h_param_nn_use2(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p) need(p);
    else return a[100];
    return 0;
}
int h_param_rec_arg(struct S *s, struct S *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf || !t->buf) return 0;
    clear(s);
    if (!s->buf || !t->buf) return a[100];
    return 0;
}
/* ---- V_NULL ---- */
int h_vnull_cmp(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == 0) return 0;
    if (0 == p) return a[100];
    return 0;
}
int h_vnull_cmp2(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p != 0) return 0;
    if (p != 0) return a[100];
    return 0;
}
int h_vnull_cmp3(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == 0) { if (p != 0) return a[100]; }
    return a[100];
}
int h_vnull_nn(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (0 == 0) return a[100];
    return 0;
}
int h_vnull_cmp_self(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == 0 || p != 0) return a[100];
    return 0;
}
int h_vnull_cmp_self2(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p != 0 && p == 0) return a[100];
    return 0;
}
int h_vnull_plus(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p + 1 == 0) return a[100];
    return 0;
}
int h_vnull_plus2(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == 0) return 0;
    if (p + 1 == 0) return a[100];
    return 0;
}
int h_vnull_plus3(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p + 1 != 0) return 0;
    return a[100];
}
int h_vnull_plus4(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    if (p + 1) return 0;
    return a[100];
}
int h_vnull_cast(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((char *)p == 0) return 0;
    if (!p) return a[100];
    return 0;
}
int h_vnull_cast2(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((long)p == 0) return 0;
    return a[100];
}
int h_vnull_cast3(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!(void *)p) return 0;
    if (!p) return a[100];
    return 0;
}
int h_vnull_cast4(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if ((_Bool)p) return 0;
    return a[100];
}
int *h_ret_null(int *p, int c) { if (c) return p; return 0; }
int h_ret_null_use(int *p, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *r = h_ret_null(p, c);
    if (c && !r) return a[100];
    return 0;
}
int h_ret_null_use2(int *p, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *r = h_ret_null(p, c);
    if (!c && r) return a[100];
    return 0;
}
int h_ret_null_use3(int *p, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    int *r = h_ret_null(p, c);
    if (!r) return a[100];
    return 0;
}
int h_ret_null_use4(int *p, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    int *r = h_ret_null(p, c);
    if (!c && !r) return 0;
    if (!c && r) return a[100];
    return 0;
}
int h_arg_null(int *a)
{
#pragma cereal requires $len(a) >= 4
    need(0);
    return a[100];
}
int h_arg_null2(int *a, int *q)
{
#pragma cereal requires $len(a) >= 4
    use(0);
    if (q) return 0;
    return a[100];
}
int h_arg_null3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    clear(0);
    return a[100];
}
int h_arg_null4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    use(s->buf ? s->buf : 0);
    return a[100];
}
int h_arg_null5(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(0);
    return a[100];
}
int h_arg_null6(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = 0;
    use(q);
    return a[100];
}
int h_arg_null7(int *a)
{
#pragma cereal requires $len(a) >= 4
    need((int *)0);
    return a[100];
}
int h_arg_null8(int *a)
{
#pragma cereal requires $len(a) >= 4
    need((void *)0);
    return a[100];
}
int h_arg_null9(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    need(c ? a : 0);
    return a[100];
}
int h_null_len(int *a)
{
#pragma cereal requires $len(a) >= 4
    use(0);
    return $len(0) >= 4 ? 0 : a[100];
}
/* ---- ev_call record vs non-record pointee ---- */
int h_rec_pointee(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    use(s->buf);
    if (!s->buf) return a[100];
    return 0;
}
int h_rec_pointee2(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) return 0;
    clear(w->s);
    if (!w->s) return a[100];
    return 0;
}
int h_rec_pointee3(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s) { clear(w->s); return a[100]; }
    return 0;
}
int h_rec_pointee4(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (w->s) return 0;
    clear(w->s);
    return a[100];
}
int h_rec_pointee5(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p->arr) return 0;
    clear(p->arr);
    return a[100];
}
int h_rec_pointee6(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p->arr) return 0;
    clear(p->arr);
    if (!p->arr) return a[100];
    return 0;
}
/* ---- call result struct ---- */
int h_cres1(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t) return 0;
    if (!t) return a[100];
    return 0;
}
int h_cres2(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (t) return 0;
    return a[100];
}
int h_cres3(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t) return 0;
    other(1);
    if (!t) return a[100];
    return 0;
}
int h_cres4(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    struct S *u = mk();
    if (!t) return 0;
    if (!u) return a[100];
    return 0;
}
int h_cres5(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t->buf) return 0;
    struct S *u = mk();
    if (!u->buf) return a[100];
    return 0;
}
int h_cres6(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 4
    int i;
    int seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        int *p = lookup(i);
        if (p) seen = 1;
        else if (seen) return a[100];
    }
    return 0;
}
int h_cres7(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 4
    int i;
    int seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        if (lookup(i)) seen = 1;
        else if (seen) return a[100];
    }
    return 0;
}
int h_cres8(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 4
    int i;
    int seen = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && seen >= 0 && seen <= 1
        struct S *t = mk();
        if (t && t->buf) seen = 1;
        else if (seen) return a[100];
    }
    return 0;
}
int h_cres9(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (lookup(1)) { if (!lookup(1)) return a[100]; }
    return 0;
}
int h_cres10(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (lookup(1) && !lookup(1)) return a[100];
    return 0;
}
int h_cres11(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!lookup(1) && lookup(1)) return a[100];
    return 0;
}
int h_cres12(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (lookup(1) == lookup(1)) return 0;
    return a[100];
}
int h_cres13(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (lookup(1) == 0 && lookup(2) != 0) return a[100];
    return 0;
}
int h_cres14(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *p = lookup(c);
    if (!p) { p = lookup(c); }
    if (!p) return a[100];
    return 0;
}
/* ---- asm and builtins ---- */
int h_builtin(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_memset(s, 0, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_trap();
}
int h_builtin3(struct S *s, int *a, struct S *t)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_memcpy(s, t, sizeof *s);
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_unreachable();
}
int h_builtin5(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_expect(1, 1);
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin6(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __asm__ volatile("" ::: "memory");
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin7(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __asm__ volatile("" : "+m"(*s));
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin8(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    __builtin_free(s->buf);
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin9(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    s->buf = 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin10(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    *s = *(struct S *)a;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin11(struct S *s, int *a, struct S *t)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    *s = *t;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin12(struct S *s, int *a, struct S *t)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    s->buf = t->buf;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin13(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    s->buf = a;
    s->buf = 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin14(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    int **pp = &s->buf;
    *pp = 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin15(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    ((int **)s)[0] = 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin16(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    ((char *)s)[0] = 0;
    if (!s->buf) return a[100];
    return 0;
}
int h_builtin17(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    s->x = 3;
    if (!s->buf) return a[100];
    return 0;
}
