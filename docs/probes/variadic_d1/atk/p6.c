/* p6: one call node executed many times (loops): its pointer result is one allocation per node in the model */
int vp(const char *fmt, ...);
int *ip(int *a, ...);
int *iq(int *a);
int *ir();
struct S { int a[4]; int n; int *p; struct S *next; };

#pragma cereal ensures $len(return) >= 1
int *cp(int *a, ...);
#pragma cereal ensures $len(return) >= 1
int *cq(int *a);

/* p from the same node in two iterations: two distinct objects, compared equal? */
int w01_loop_ptr_eq_bad(int *a, struct S *s)
{
#pragma cereal requires $len(a) >= 1 && $len(s) >= 1
    int i, r = 1;
    s->p = 0;
    for (i = 0; i < 2; i++) {
        int *p = ip(a);
        if (i == 1)
            r = (p == s->p);
        s->p = p;
    }
    return 10 / (r + 0);
}
int w02_loop_ptr_ne_bad(int *a, struct S *s)
{
#pragma cereal requires $len(a) >= 1 && $len(s) >= 1
    int i, r = 1;
    s->p = 0;
    for (i = 0; i < 2; i++) {
        int *p = ip(a);
        if (i == 1)
            r = (p != s->p);
        s->p = p;
    }
    return 10 / r;
}
/* same with the non-variadic prototype (base reference) */
int w03_loop_ptr_eq_nonvar_bad(int *a, struct S *s)
{
#pragma cereal requires $len(a) >= 1 && $len(s) >= 1
    int i, r = 1;
    s->p = 0;
    for (i = 0; i < 2; i++) {
        int *p = iq(a);
        if (i == 1)
            r = (p == s->p);
        s->p = p;
    }
    return 10 / (r + 0);
}
int w04_loop_ptr_ne_nonvar_bad(int *a, struct S *s)
{
#pragma cereal requires $len(a) >= 1 && $len(s) >= 1
    int i, r = 1;
    s->p = 0;
    for (i = 0; i < 2; i++) {
        int *p = iq(a);
        if (i == 1)
            r = (p != s->p);
        s->p = p;
    }
    return 10 / r;
}
/* two results of one node, written through: model one allocation, reality two */
int w05_loop_two_objects_bad(struct S *s, int n)
{
#pragma cereal requires $len(s) >= 1 && n >= 2 && n <= 3
    int i;
    for (i = 0; i < n; i++) {
        int *p = cp(s->a);
        p[0] = i;
        if (i == 0)
            s->p = p;
    }
    return 10 / (s->p[0] + 1 - 1 + 0 * n);
}
int w06_loop_two_objects_nonvar_bad(struct S *s, int n)
{
#pragma cereal requires $len(s) >= 1 && n >= 2 && n <= 3
    int i;
    for (i = 0; i < n; i++) {
        int *p = cq(s->a);
        p[0] = i;
        if (i == 0)
            s->p = p;
    }
    return 10 / (s->p[0] + 1 - 1 + 0 * n);
}
/* stale pointer from an earlier iteration is read after a second call: its object is not forgotten? */
int w07_loop_stale_bad(int *a, struct S *s, int n)
{
#pragma cereal requires $len(a) >= 1 && $len(s) >= 1 && n >= 2 && n <= 3
    int i;
    s->p = 0;
    for (i = 0; i < n; i++) {
        int *p = cp(a);
        if (i == 0) {
            p[0] = 5;
            s->p = p;
        } else {
            s->p[0] = 0;
        }
    }
    return 0;
}
int w08_loop_stale_nonvar_bad(int *a, struct S *s, int n)
{
#pragma cereal requires $len(a) >= 1 && $len(s) >= 1 && n >= 2 && n <= 3
    int i;
    s->p = 0;
    for (i = 0; i < n; i++) {
        int *p = cq(a);
        if (i == 0) {
            p[0] = 5;
            s->p = p;
        } else {
            s->p[0] = 0;
        }
    }
    return 0;
}
/* two nodes returning pointers, assumed distinct? */
int w09_two_nodes_eq_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = cp(a);
    int *q = cp(a);
    return 10 / (p == q ? 1 : 0) + 0 * a[0];
}
int w10_two_nodes_ne_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = cp(a);
    int *q = cp(a);
    return 10 / (p != q ? 1 : 0) + 0 * a[0];
}
int w11_two_nodes_write_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = cp(a);
    int *q = cp(a);
    p[0] = 5;
    q[0] = 0;
    return 10 / p[0];
}
int w12_two_nodes_write_nonvar_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = cq(a);
    int *q = cq(a);
    p[0] = 5;
    q[0] = 0;
    return 10 / p[0];
}
/* a result and a held pointer field element */
int w13_result_vs_field_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 1
    int *p = cp(s->p);
    s->p[0] = 5;
    p[0] = 0;
    return 10 / s->p[0];
}
int w14_result_vs_field_nonvar_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 1
    int *p = cq(s->p);
    s->p[0] = 5;
    p[0] = 0;
    return 10 / s->p[0];
}
int w15_result_vs_next_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1 && $len(s->next) >= 1 && $len(s->p) >= 1
    int *p = cp(s->p);
    s->next->n = 5;
    p[0] = 0;
    return 10 / s->next->n;
}
/* a result vs a param, with a call between */
int w16_result_vs_param_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = cp(a);
    a[0] = 5;
    vp("x");
    p[0] = 0;
    return 10 / a[0];
}
