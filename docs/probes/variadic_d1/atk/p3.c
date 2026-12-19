/* p3: K&R definitions, contracts, noreturn, setjmp-like, function pointers, records */
int printf(const char *fmt, ...);
int vp(const char *fmt, ...);
int vq();
int g();
typedef long jb_t[8];
int setjmp();
int _setjmp(jb_t, ...);
int sigsetjmp();
int __sigsetjmp();
int __builtin_setjmp();
int swapcontext();
int mysetjmp();
int fork();
_Noreturn void longjmp(jb_t, int);
void helper(jb_t);
_Noreturn void die(const char *f, ...);
_Noreturn void dieq();

/* K&R definitions */
int kr1(c, s, f)
char c;
short s;
float f;
{
    return c + s;
}
int e01_kr_call_bad(int x)
{
    return 10 / kr1(x, x, 1.0);
}
int e02_kr_call_ok(int x)
{
    int r = kr1(x, x, 1.0);
    return r - r;
}
int kr2(a, n)
int *a;
int n;
{
    return n;
}
int e03_kr_ptr_arg_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    kr2(a, 1);
    return 10 / a[0];
}
int e04_kr_wrongcount_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    kr2(a);
    return 10 / a[0];
}
int e05_kr_toomany_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    kr2(a, 1, 2, 3);
    return 10 / a[0];
}
/* prototype with a contract placed after a K&R definition of a compatible type */
int kr3(c)
char c;
{
    return 7;
}
#pragma cereal ensures return == 5
int kr3(int c);
int e06_kr_later_contract_bad(void)
{
    return 10 / (kr3(1) - 5);
}
/* prototype with a contract placed before a K&R definition */
#pragma cereal ensures return == 5
int kr4(int c);
int kr4(c)
char c;
{
    return 7;
}
int e07_kr_earlier_contract_bad(void)
{
    return 10 / (kr4(1) - 5);
}
/* contract about the char param, passed an int that does not fit */
#pragma cereal requires c >= 0 && c < 100
#pragma cereal ensures return == c
int kr5(int c);
int kr5(c)
char c;
{
    return c;
}
int e08_kr_truncate_bad(void)
{
    return 10 / (kr5(256 + 1) - 1);
}
/* a prototyped definition (no K&R) with an ensures that is false is rejected itself */
#pragma cereal ensures return == 5
int pd1(int c)
{
    return 7;
}
int e09_pd_caller_bad(void)
{
    return 10 / (pd1(1) - 5);
}
/* unprototyped decl, defined later with prototype+contract */
int late(int n);
int e10_late_contract_bad(void)
{
    return 10 / (late(1) - 5);
}
#pragma cereal ensures return == 5
int late(int n)
{
    return 5;
}

/* setjmp-like */
int f01_setjmp_bad(jb_t env)
{
    int x = 5;
    if (setjmp(env) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f02__setjmp_bad(jb_t env)
{
    int x = 5;
    if (_setjmp(env, 1) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f03_sigsetjmp_bad(jb_t env)
{
    int x = 5;
    if (sigsetjmp(env, 1) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f04___sigsetjmp_bad(jb_t env)
{
    int x = 5;
    if (__sigsetjmp(env, 1) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f05_builtin_setjmp_bad(jb_t env)
{
    int x = 5;
    if (__builtin_setjmp(env) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f06_mysetjmp_bad(jb_t env)
{
    int x = 5;
    if (mysetjmp(env) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f07_swapcontext_bad(jb_t env)
{
    int x = 5;
    if (swapcontext(env, env) == 0) {
        x = 0;
        helper(env);
        return 0;
    }
    return 10 / x;
}
int f08_fork_ok(void)
{
    int x = 5;
    if (fork() == 0) {
        x = 0;
        return x;
    }
    return 10 / x;
}
/* noreturn */
int h01_die_ok(int x)
{
    if (x == 0)
        die("zero %d", x);
    return 10 / x;
}
int h02_dieq_ok(int x)
{
    if (x == 0)
        dieq(x);
    return 10 / x;
}
int h03_die_in_branch_bad(int x, int c)
{
    if (c)
        die("c");
    return 10 / x;
}
int h04_noret_in_loop_ok(int *a, int n)
{
#pragma cereal requires $len(a) >= 1 && n >= 0 && n < 4
    int i;
    for (i = 0; i < n; i++)
        if (a[0] == 0)
            die("%d", i);
    return a[0] == 0 ? 0 : 10 / a[0];
}
/* longjmp (noreturn, non-variadic) */
int h05_longjmp_ok(jb_t env, int x)
{
    if (x == 0)
        longjmp(env, 1);
    return 10 / x;
}
/* function pointers */
int (*fp)(const char *, ...);
int i01_fp_call_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    fp("%p", (void *)a);
    return 10 / a[0];
}
int i02_fp_param_bad(int (*f)(const char *, ...), int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    f("%p", (void *)a);
    return 10 / a[0];
}
int i03_fp_unproto_bad(int (*f)(), int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    f(a);
    return 10 / a[0];
}
/* records */
struct S { int a[4]; int n; };
union U { int i; float f; };
int j01_struct_arg_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    return vp("%d", *s);
}
int j02_union_arg_bad(union U *u)
{
#pragma cereal requires $len(u) >= 1
    return vp("%d", *u);
}
int j03_struct_local_arg_bad(void)
{
    struct S l;
    l.n = 1;
    return vp("%d", l);
}
struct S mk(int, ...);
int j04_struct_result_bad(struct S *d)
{
#pragma cereal requires $len(d) >= 1
    *d = mk(1, 2);
    return d->n;
}
int j05_struct_result_field_bad(void)
{
    return 10 / mk(1, 2).n;
}
int j06_float_arg_bad(float f)
{
    return vp("%f", f);
}
int j07_double_arg_bad(double d)
{
    return vp("%f", d);
}
int j08_int_to_double_bad(int x)
{
    return vp("%f", (double)x);
}
int j09_ldouble_arg_bad(long double d)
{
    return vp("%Lf", d);
}
int j10_unproto_float_bad(float f)
{
    return g(f);
}
int j11_unproto_struct_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    return g(*s);
}
/* uninitialised local passed and then read */
int k01_uninit_read_bad(void)
{
    int b[2];
    return b[0];
}
int k02_init_by_callee_ok(void)
{
    int b[2];
    vp("%n", b);
    return b[0] - b[0];
}
