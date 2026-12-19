/* p4: loops with invariants, contracts on variadic callees, defined variadics */
int printf(const char *fmt, ...);
int vp(const char *fmt, ...);
int vq();
int g();
_Noreturn void die(const char *f, ...);

/* invariants about memory, with a call in the body */
int l01_inv_mem_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 10
    int i;
    a[0] = 5;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && a[0] == 5
        vp("%p", (void *)a);
    }
    return 10 / a[0];
}
int l02_inv_mem_unpassed_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 10
    int i;
    a[0] = 5;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && a[0] == 5
        printf("x");
    }
    return 10 / a[0];
}
int l03_inv_result_bad(int n)
{
#pragma cereal requires n >= 1 && n < 10
    int i, r = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n && r == 1
        r = vp("x");
    }
    return 10 / r;
}
int l04_result_bound_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i, n = vp("x");
    int s = 0;
    for (i = 0; i < n; i++)
        s += a[i];
    return s;
}
int l05_result_store_ok(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < 4; i++)
        a[i] = vp("x");
    return 0;
}
int l06_inv_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n <= 4
    int i, s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s = vp("%d", i);
    }
    return a[n - 1 < 0 ? 0 : n - 1] + s - s;
}
int l07_while_call_cond_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i = 0;
    while (vp("x"))
        i++;
    return a[i];
}
int l08_break_after_call_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < 100; i++) {
        if (vp("x"))
            break;
    }
    return a[i];
}
int l09_break_guard_ok(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i;
    for (i = 0; i < 3; i++) {
        if (vp("x"))
            break;
    }
    return a[i];
}
int l10_die_in_loop_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n <= 4
    int i, s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (vp("x") < 0)
            die("neg %d", i);
        s = 1;
    }
    return 10 / (s + n);
}
int l11_die_in_loop_bad(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n <= 4
    int i, s = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (vp("x") < 0)
            printf("neg %d", i);
        s = 1;
    }
    return 10 / (s + n - 1);
}
/* contracts on variadic callees */
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures a[0] == 5
int fill(int *a, ...);
int m01_fill_ok(int *a)
{
#pragma cereal requires $len(a) >= 1
    fill(a);
    return 10 / a[0];
}
int m02_fill_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    fill(a);
    return 10 / (a[0] - 5);
}
int m03_fill_noreq_bad(int *a)
{
    fill(a);
    return 0;
}
int m04_fill_two_arrays_bad(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
    b[0] = 3;
    fill(a);
    return 10 / (b[0] - 3);
}
int m05_fill_two_arrays_ok(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
    b[0] = 3;
    fill(a);
    return 10 / (b[0] - 2);
}
int m06_fill_extra_ptr_bad(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
    fill(a, b);
    return 10 / (b[0] - 5);
}
int m07_fill_extra_int_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    fill(a, 1);
    return 10 / a[0];
}
int m08_fill_same_ptr_ok(int *a)
{
#pragma cereal requires $len(a) >= 2
    fill(a + 1);
    return 10 / (a[1] - 5 + 1);
}
int m09_fill_same_ptr_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    fill(a + 1);
    return 10 / (a[1] - 5);
}
#pragma cereal ensures return >= 0 && return <= 3
int pick(int sel, ...);
int m10_pick_ok(int *a, int x)
{
#pragma cereal requires $len(a) >= 4
    return a[pick(x)];
}
int m11_pick_two_calls_bad(int *a, int x)
{
#pragma cereal requires $len(a) >= 4
    return 10 / (pick(x) - pick(x));
}
#pragma cereal ensures return == sel
int ident(int sel, ...);
int m12_ident_ok(int x)
{
#pragma cereal requires x > 0
    return 10 / ident(x);
}
int m13_ident_char_arg_ok(char c)
{
#pragma cereal requires c > 0
    return 10 / ident(c);
}
int m14_ident_trunc_bad(int x)
{
#pragma cereal requires x > 0
    return 10 / (char)ident(x);
}
#pragma cereal ensures return == sel
unsigned char identc(unsigned char sel, ...);
int m15_identc_bad(int x)
{
#pragma cereal requires x > 0 && x < 1000
    return 10 / identc(x);
}
int m16_identc_ok(int x)
{
#pragma cereal requires x > 0 && x < 256
    return 10 / identc(x);
}
#pragma cereal requires n >= 0
#pragma cereal ensures return == 0
_Noreturn void dien(int n, ...);
int m17_noret_contract_ok(int x)
{
    if (x < 0)
        dien(x);
    return 10 / (x + 1);
}
int m18_noret_requires_bad(int x)
{
    dien(x);
}
/* a defined variadic with va_arg */
int sumv(int n, ...)
{
#pragma cereal requires n >= 0
#pragma cereal ensures return >= 0
    __builtin_va_list ap;
    int i, s = 0;
    __builtin_va_start(ap, n);
    for (i = 0; i < n; i++)
        s += __builtin_va_arg(ap, int);
    __builtin_va_end(ap);
    return s;
}
int m19_sumv_caller_bad(void)
{
    return 10 / sumv(2, 1, 2);
}
/* unprototyped defined with prototype ensures: caller before definition cannot use it */
int n01_defined_variadic_noreq_bad(int x)
{
    return 10 / (sumv(0) + 1 - 1);
}
