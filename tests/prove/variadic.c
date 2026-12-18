/* Calls of variadic and unprototyped functions (d1, 2026-12-18; PARKED "String literals as read-only allocations, and variadic or
 * no-prototype calls").  Such a call is an ordinary call: its arguments are evaluated and sequenced, the callee may store to any
 * memory (a pointer argument or a field array reaches, and a call forgets every memory object, passed or not), and the result is a
 * fresh value (a pointer result is a fresh allocation).  _bad: some goal stays not proved, because the callee may write what the
 * goal reads or the result is unknown; none is fully proved.  _ok: every goal is proved, including the checks of the arguments' own
 * accesses and, for a callee with a contract, its requires and ensures (ptr_result_ok has no goal: it only checks that the call and
 * its pointer result are not refused).  _refused: the call stays unsupported: a contract's extra arguments through `...`, and an
 * argument given to an unprototyped `int f()` definition that carries a contract (a record or floating argument through `...`
 * refuses in call_refuse.c and struct_call.c). */
int printf(const char *fmt, ...);
int vp(const char *fmt, ...);
int vq();
int g();
struct S { int a[4]; int n; };

/* 1 an int and a literal: the call changes no register and no length */
int int_arg_ok(int *a, int x)
{
#pragma cereal requires $len(a) >= 1
    int d = 5;
    printf("%d\n", x);
    return 10 / d + a[0] * 0;
}
/* 2 an int array parameter that is not passed is forgotten too (a local object likewise, case 6) */
int unpassed_bad(int *a, int x)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    printf("%d\n", x);
    return 10 / a[0];
}
/* 3 the same array passed: the callee may write a[0] */
int passed_bad(int *a, int x)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    vp("%d", a);
    return 10 / a[0];
}
/* 4 a pointer parameter's own access is checked, the callee's write is not known */
int ptr_param_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    a[1] = 3;
    printf("%p", (void *)a);
    return 100 / a[1];
}
/* 5 a local array passed, then read */
int local_arr_bad(int x)
{
    int b[4];
    b[2] = 7;
    vp("%d", b);
    return 10 / b[2];
}
/* 6 a local array not passed is forgotten (PARKED "Local object call-forget") */
int local_arr_unpassed_bad(int x)
{
    int b[4];
    b[2] = 7;
    printf("%d", x);
    return 10 / b[2];
}
/* 7 &s->a given to the callee: the field array is fresh afterwards */
int field_addr_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    s->a[1] = 4;
    vp("%d", &s->a[0]);
    return 10 / s->a[1];
}
/* 8 a struct pointer given to the callee: any field may change */
int struct_ptr_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    s->a[0] = 4;
    vp("%p", (void *)s);
    return 10 / s->a[0];
}
/* 9 a field array of a struct that was not passed is fresh too */
int field_unpassed_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    s->a[0] = 4;
    printf("hi");
    return 10 / s->a[0];
}
/* 10 a %n-style write: an extern variadic given the address of a field array's element */
int pct_n_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    s->a[2] = 1;
    printf("ab%n", &s->a[2]);
    return 10 / s->a[2];
}
/* 11 the result is unknown */
int result_bad(int x)
{
    int r = printf("%d", x);
    return 10 / r;
}
/* 12 the result is unknown, and a guard on it is used */
int result_guard_ok(int x)
{
    int r = printf("%d", x);
    if (r == 0)
        return 0;
    return 10 / r;
}
/* 13 a _Bool result is 0 or 1 */
int bool_result_ok(int x)
{
    _Bool b = vp("%d", x);
    return 10 / (b + 1);
}
int bool_result_bad(int x)
{
    _Bool b = vp("%d", x);
    return 10 / b;
}
/* 15 an unprototyped call: the argument is evaluated, the access after it is checked */
int unproto_ok(int *a, int x)
{
#pragma cereal requires $len(a) >= 1
    g(x);
    return a[0];
}
int unproto_bad(int x)
{
    int r = g(x);
    return 10 / r;
}
/* 17 an unprototyped call with no arguments forgets the field arrays */
int unproto0_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    s->a[3] = 2;
    vq();
    return 10 / s->a[3];
}
/* 18 a variadic callee with a contract on its fixed parameter: requires checked, ensures used */
#pragma cereal requires n >= 0
#pragma cereal ensures return == n + 1
int cv(int n, ...);
int cv_ok(int x)
{
#pragma cereal requires x >= 0 && x < 100
    return 10 / (cv(x) - x);
}
int cv_req_bad(int x)
{
    return cv(x);
}
/* 19 the ensures says nothing more than it says */
int cv_ens_bad(int x)
{
#pragma cereal requires x >= 0 && x < 100
    return 10 / (cv(x) - x - 1);
}
/* 20 an extra argument beyond the contract's parameters refuses the call (the contract does not describe it) */
int cv_extra_refused(int x)
{
#pragma cereal requires x >= 0 && x < 100
    return cv(x, 1);
}
/* 21 a pointer result is a fresh allocation: a read through it is not proved (its length is unknown), and no access is no goal */
char *fmt(const char *f, ...);
int ptr_result_bad(int x)
{
    char *p = fmt("%d", x);
    return p[0];
}
int ptr_result_ok(int x)
{
    char *p = fmt("%d", x);
    return p == p;
}
/* 23 a store through a pointer result: its length is unknown; the read after the store is the same cell */
int ptr_result_store_bad(int x)
{
    char *p = fmt("%d", x);
    p[0] = 1;
    return 10 / p[0];
}
/* 24 unsequenced side effects among the arguments are still reported */
int unseq_bad(int *a, int i)
{
#pragma cereal requires $len(a) >= 4 && i >= 0 && i < 4
    return printf("%d %d", a[i] = 1, a[i]);
}
int seq_ok(int *a, int i)
{
#pragma cereal requires $len(a) >= 4 && i >= 0 && i < 4
    a[i] = 1;
    return printf("%d %d", a[i], a[0]);
}
/* 26 a call in a loop frees the field arrays at the loop head */
int loop_bad(struct S *s, int n)
{
#pragma cereal requires $len(s) >= 1 && n >= 0 && n < 10
    int i, r = 0;
    s->a[0] = 3;
    for (i = 0; i < n; i++) {
        r += 10 / s->a[0];
        printf("%d", i);
    }
    return r;
}
int loop_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 10
    int i, r = 0;
    for (i = 0; i < n; i++) {
        printf("%d", i);
        r += a[0];
    }
    return r;
}
/* 28 a noreturn variadic: nothing follows it */
_Noreturn void die(const char *f, ...);
int die_ok(int x)
{
    if (x == 0)
        die("zero %d", x);
    return 10 / x;
}
int die_bad(int x)
{
    if (x == 0)
        printf("zero");
    return 10 / x;
}
/* 30 an unprototyped redeclaration after a prototype: the callee is prototyped, so its contract is used (the front end rejects
 * `int h4(char); int h4();`, and a contract declared after the call is not seen) */
#pragma cereal requires n >= 0
#pragma cereal ensures return == n + 1
int h3(int n);
int h3();
int h3_ok(int x)
{
#pragma cereal requires x >= 0 && x < 100
    return 10 / (h3(x) - x);
}
int h2();
int h2_unseen_bad(int x)
{
    return 10 / (h2(x) - x);
}
#pragma cereal requires n >= 0
#pragma cereal ensures return == n + 1
int h2(int n);
/* 32 a record or a double through `...` refuses: the callee's copy of it is not modelled */
struct R { int a; };
int rec_arg_refused(struct R *r)
{
#pragma cereal requires $len(r) >= 1
    return vp("%d", *r);
}
int dbl_arg_refused(int x)
{
    return printf("%f", 1.5);
}
/* 33 an unprototyped definition `int f()` accepts a contract: it has no parameters, so only the call with no arguments uses it; the
 * count check (k->psym.len != na) refuses f(1), whose argument the default promotions would change and no check models */
int f0()
{
#pragma cereal ensures return == 3
    return 3;
}
int f0_ok(void)
{
    return 10 / (f0() - 3 + 1);
}
int f0_bad(void)
{
    return 10 / (f0() - 3);
}
int f0_arg_refused(void)
{
    return f0(1);
}
