/* p2: results, ranges, aliasing results, sequencing */
int printf(const char *fmt, ...);
int vp(const char *fmt, ...);
int vq();
int g();
char gc();
short gs16();
unsigned char guc();
unsigned short gus();
signed char gsc();
unsigned gu();
long gl();
unsigned long gul();
long long gll();
unsigned long long gull();
_Bool gb();
enum E { E0, E1, E2 };
enum E ge();
char vc(const char *f, ...);
short vs(const char *f, ...);
unsigned char vuc(const char *f, ...);
unsigned vu(const char *f, ...);
unsigned long vul(const char *f, ...);
_Bool vb(const char *f, ...);
enum E ve(const char *f, ...);
char *fmt(const char *f, ...);
int *ip(int *a, ...);
int *ipq();
struct S { int a[4]; int n; int *p; struct S *next; };
struct S *sp(struct S *s, ...);

/* ranges of results: the _ok ones are true; the _bad ones are not provable */
int b01_char_ok(void) { return 10 / (gc() + 129); }
int b02_char_bad(void) { return 10 / (gc() + 128); }
int b03_short_ok(void) { return 10 / (gs16() + 32769); }
int b04_short_bad(void) { return 10 / (gs16() + 32768); }
int b05_uchar_ok(void) { return 10 / (guc() + 1); }
int b06_uchar_bad(void) { return 10 / guc(); }
int b07_uchar_neg_bad(void) { return 10 / (guc() - 255); }
int b08_ushort_ok(void) { return 10 / (gus() + 1); }
int b09_schar_ok(void) { return 10 / (gsc() + 129); }
int b10_schar_bad(void) { return 10 / (gsc() + 128); }
int b11_uint_wrap_bad(void) { return 10 / (int)(gu() + 1u); }
int b12_ulong_bad(void) { unsigned long x = gul(); return 10 / (int)(x + 1); }
int b13_long_trunc_bad(void) { long x = gl(); return 10 / (int)x; }
int b14_llong_bad(void) { return (int)(10 / (gll() + 1)); }
int b15_bool_ok(void) { return 10 / (gb() + 1); }
int b16_bool_bad(void) { return 10 / gb(); }
int b17_enum_bad(void) { return 10 / ge(); }
int b18_vchar_ok(void) { return 10 / (vc("x") + 129); }
int b19_vchar_bad(void) { return 10 / (vc("x") + 128); }
int b20_vuchar_ok(void) { return 10 / (vuc("x") + 1); }
int b21_vuchar_bad(void) { return 10 / vuc("x"); }
int b22_vshort_bad(void) { return 10 / (vs("x") + 32768); }
int b23_vuint_bad(void) { return 10 / (int)(vu("x") + 1u); }
int b24_vulong_bad(void) { return 10 / (int)(vul("x") + 1); }
int b25_vbool_ok(void) { return 10 / (vb("x") + 1); }
int b26_vbool_bad(void) { return 10 / vb("x"); }
int b27_venum_bad(void) { return 10 / ve("x"); }
/* char result compared with unsigned: a signed char result in unsigned comparison */
int b28_char_sign_bad(void) { char c = vc("x"); if ((unsigned char)c == 200) return 10 / ((int)c + 56); return 1; }
int b29_char_sign_ok(void) { char c = vc("x"); if ((unsigned char)c == 200) return 10 / ((int)c + 57); return 1; }
/* a result stored to a narrower type */
int b30_trunc_bad(void) { unsigned char c = (unsigned char)vp("x"); return 10 / c; }
int b31_trunc_ok(void) { unsigned char c = (unsigned char)vp("x"); return 10 / (c + 1); }
int b32_trunc_char_ok(void) { char c = (char)vp("x"); return 10 / (c + 129); }

/* pointer results */
int c01_fresh_ne_param_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ip(a);
    return 10 / (p == a ? 0 : 1);
}
int c02_fresh_eq_param_ok(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ip(a);
    return 10 / (p != a ? 0 : 1);
}
int c03_two_results_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ip(a);
    int *q = ip(a);
    return 10 / (p == q ? 0 : 1);
}
int c04_result_null_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ip(a);
    return 10 / (p == 0 ? 0 : 1);
}
int c05_result_null_deref_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ip(a);
    return *p;
}
/* aliasing of result and parameter: the write through the result changes a[0] when callee returns a */
int c06_alias_write_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ip(a);
    a[0] = 5;
    if (p != 0)
        *p = 0;
    return 10 / a[0];
}
int c07_alias_write_unprot_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = ipq(a);
    a[0] = 5;
    if (p)
        *p = 0;
    return 10 / a[0];
}
/* struct pointer result, aliasing the param */
int c08_struct_result_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    struct S *t = sp(s);
    s->n = 5;
    t->n = 0;
    return 10 / s->n;
}
/* result pointer points into the param: p = a+1 */
int c09_result_inside_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    int *p = ip(a);
    a[1] = 5;
    p[0] = 0;
    return 10 / a[1];
}
/* result is then passed to another variadic */
int c10_chain_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    vp("%p", (void *)ip(a));
    return 10 / a[0];
}
/* result's length from a contract */
#pragma cereal ensures $len(return) >= 2
int *cp(int *a, ...);
int c11_contract_len_ok(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *p = cp(a);
    p[1] = 7;
    return p[1];
}
int c12_contract_alias_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    int *p = cp(a);
    a[1] = 5;
    p[1] = 0;
    return 10 / a[1];
}
/* result that is compared and then indexed */
int c13_result_idx_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int i = vp("x");
    return a[i];
}
int c14_result_idx_guard_ok(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i = vp("x");
    if (i < 0 || i >= 4)
        return 0;
    return a[i];
}
/* the same call twice returns the same value? no */
int c15_two_calls_bad(void)
{
    int x = vp("x");
    int y = vp("x");
    return 10 / (x - y + (x == y ? 0 : 1));
}
int c16_two_calls_same_bad(void)
{
    int x = vp("x");
    int y = vp("x");
    if (x == y)
        return 10 / (x - y);
    return 0;
}
int c17_two_calls_diff_bad(void)
{
    int x = g();
    int y = g();
    if (x != y)
        return 0;
    return 10 / (x - y + 1);
}
/* sequencing in arguments */
int d01_unseq_incr_bad(int x)
{
    return vp("%d %d", x, x++);
}
int d02_unseq_assign_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    int i = 0;
    return vp("%d %d", a[i], a[i++]);
}
int d03_call_in_args_reads_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    return vp("%d %d", vp("%p", (void *)a), 10 / a[0]);
}
int d04_arg_order_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    return vp("%d %d", 10 / a[0], vp("%p", (void *)a));
}
int d05_arg_order_reg_bad(int x)
{
    return vp("%d %d", (x = 0), 10 / (x + 1));
}
int d06_arg_assign_then_use_ok(int x)
{
    x = 3;
    return vp("%d", 10 / x);
}
int d07_two_calls_args_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    return vp("%d %d", vp("a"), vp("b")) + 10 / a[0];
}
/* call in a division operand of the same expression */
int d08_call_and_div_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    return 10 / a[0] + vp("%p", (void *)a);
}
int d09_div_then_call_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    return vp("%p", (void *)a) + 10 / a[0];
}
/* argument that traps */
int d10_arg_div_zero_bad(int x)
{
    return vp("%d", 10 / x);
}
int d11_arg_div_guard_ok(int x)
{
    if (x == 0)
        return 0;
    return vp("%d", 10 / x);
}
int d12_arg_oob_bad(int *a, int i)
{
#pragma cereal requires $len(a) >= 4
    return vp("%d", a[i]);
}
int d13_unproto_arg_oob_bad(int *a, int i)
{
#pragma cereal requires $len(a) >= 4
    return g(a[i]);
}
int d14_arg_overflow_bad(int x)
{
    return vp("%d", x + 1);
}
int d15_unproto_overflow_bad(int x)
{
    return g(x + 1);
}
int d16_vararg_cond_bad(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
    return vp("%d", c ? a[0] : a[1]);
}
