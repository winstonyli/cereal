/* p5: side effects in arguments, builtins, libc variadics, misc */
int printf(const char *fmt, ...);
int sprintf(char *s, const char *fmt, ...);
int snprintf(char *s, unsigned long n, const char *fmt, ...);
int sscanf(const char *s, const char *fmt, ...);
int vp(const char *fmt, ...);
int g();
char *strcpy(char *d, const char *s);
void *memset(void *p, int c, unsigned long n);

/* side effects of the arguments */
int o01_arg_assign_bad(void)
{
    int x = 5;
    vp("%d", x = 0);
    return 10 / x;
}
int o02_arg_assign_unproto_bad(void)
{
    int x = 5;
    g(x = 0);
    return 10 / x;
}
int o03_arg_cond_assign_bad(int c)
{
    int x = 5;
    vp("%d", c ? (x = 0) : 1);
    return 10 / x;
}
int o04_arg_comma_bad(void)
{
    int x = 5;
    vp("%d", (x = 0, 1));
    return 10 / x;
}
int o05_arg_incr_bad(int x)
{
#pragma cereal requires x == 1
    vp("%d", --x);
    return 10 / x;
}
int o06_arg_post_incr_ok(int x)
{
#pragma cereal requires x == 0
    vp("%d", x++);
    return 10 / x;
}
int o07_arg_store_array_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    vp("%d", a[0] = 0);
    return 10 / a[0];
}
int o08_arg_store_array_ok(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    vp("%d", a[0] = 2);
    return 10 / a[0] - 5 * 0;
}
int o09_arg_store_then_call_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    return vp("%d", a[0] = 2) + 10 / (a[0] - 2);
}
int o10_arg_short_circuit_bad(int x)
{
    int y = 5;
    vp("%d", x && (y = 0));
    return 10 / y;
}
int o11_arg_short_circuit_ok(int x)
{
    int y = 5;
    vp("%d", 0 && (y = 0));
    return 10 / y;
}
int o12_arg_assign_ptr_bad(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
    int *p = a;
    vp("%p", (void *)(p = b));
    return p[0] + a[0];
}
int o13_arg_ptr_incr_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = a;
    vp("%p", (void *)p++);
    return *p;
}
/* libc variadics */
int p01_snprintf_bad(char *buf, int n)
{
#pragma cereal requires $len(buf) >= 8
    buf[0] = 5;
    snprintf(buf, 8, "%d", n);
    return 10 / buf[0];
}
int p02_sprintf_unpassed_bad(char *buf, char *o)
{
#pragma cereal requires $len(buf) >= 8 && $len(o) >= 1
    o[0] = 5;
    sprintf(buf, "%d", 1);
    return 10 / o[0];
}
int p03_sscanf_bad(char *buf, int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    sscanf(buf, "%d", a);
    return 10 / a[0];
}
int p04_sscanf_result_bad(char *buf, int *a)
{
#pragma cereal requires $len(a) >= 1
    int r = sscanf(buf, "%d", a);
    return 10 / r;
}
int p05_builtin_printf_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    __builtin_printf("%d", 1);
    return 10 / a[0];
}
int p06_builtin_snprintf_bad(char *buf)
{
#pragma cereal requires $len(buf) >= 8
    buf[0] = 5;
    __builtin_snprintf(buf, 8, "%d", 1);
    return 10 / buf[0];
}
int p07_builtin_sprintf_bad(char *buf)
{
#pragma cereal requires $len(buf) >= 8
    buf[0] = 5;
    __builtin_sprintf(buf, "%d", 1);
    return 10 / buf[0];
}
int p08_builtin_memset_bad(char *buf)
{
#pragma cereal requires $len(buf) >= 8
    buf[0] = 5;
    __builtin_memset(buf, 0, 8);
    return 10 / buf[0];
}
int p09_memset_bad(char *buf)
{
#pragma cereal requires $len(buf) >= 8
    buf[0] = 5;
    memset(buf, 0, 8);
    return 10 / buf[0];
}
int p10_strcpy_result_bad(char *buf)
{
#pragma cereal requires $len(buf) >= 8
    buf[0] = 5;
    strcpy(buf, "");
    return 10 / buf[0];
}
int p11_builtin_expect_ok(int x)
{
    if (__builtin_expect(x == 0, 0))
        return 0;
    return 10 / x;
}
int p12_builtin_trap_ok(int x)
{
    if (x == 0)
        __builtin_trap();
    return 10 / x;
}
int p13_builtin_unreachable_ok(int x)
{
    if (x == 0)
        __builtin_unreachable();
    return 10 / x;
}
int p14_builtin_abort_ok(int x)
{
    if (x == 0)
        __builtin_abort();
    return 10 / x;
}
int p15_builtin_exit_ok(int x)
{
    if (x == 0)
        __builtin_exit(1);
    return 10 / x;
}
/* varargs with va_list forwarded */
int q01_vprintf_bad(int *a, __builtin_va_list ap)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    __builtin_vprintf("%d", ap);
    return 10 / a[0];
}
/* the call as a statement-expression value and a cast to void */
int r01_void_cast_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    (void)vp("%p", (void *)a);
    return 10 / a[0];
}
int r02_discarded_result_ok(int x)
{
    (void)vp("%d", x);
    if (x == 0)
        return 0;
    return 10 / x;
}
int r03_result_unsigned_cmp_bad(void)
{
    unsigned u = vp("x");
    return 10 / (int)(u / 2);
}
int r04_result_neg_ok(void)
{
    int r = vp("x");
    if (r < 0)
        return 10 / (r - 1 > 0 ? 1 : r - 1 + 1 - r + 1);
    return 0;
}
int r05_result_neg_bad(void)
{
    int r = vp("x");
    if (r < 0)
        return 10 / (r + 1);
    return 0;
}
int r06_result_cmp_chain_ok(void)
{
    int r = vp("x");
    int q = vp("y");
    if (r > 0 && q > r)
        return 10 / (q - r);
    return 0;
}
int r07_result_cmp_chain_bad(void)
{
    int r = vp("x");
    int q = vp("y");
    if (r > 0 && q >= r)
        return 10 / (q - r);
    return 0;
}
