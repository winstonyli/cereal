int vp(const char *, ...);
int dv(int n, ...);
int dn(int n);
int caller_before_v_bad(int x) { return 10 / (dv(1) - 1); }
int caller_before_n_bad(int x) { return 10 / (dn(1) - 1); }
int dv(int n, ...)
{
#pragma cereal requires n >= 0
#pragma cereal ensures return == n + 1
    return n + 1;
}
int dn(int n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures return == n + 1
    return n + 1;
}
int caller_after_v_ok(int x) { return 10 / (dv(1) - 1 + 1); }
int caller_after_v_zero_bad(int x) { return 10 / (dv(1) - 2); }
int caller_after_v_req_bad(int x) { return dv(-1); }
int caller_after_n_ok(int x) { return 10 / (dn(1) - 1 + 1); }
int caller_after_v_extra_bad(int x) { return 10 / (dv(1, 2) - 2); }
/* unprototyped first, prototype+contract second, call after */
int h5();
#pragma cereal requires n >= 0
#pragma cereal ensures return == n + 1
int h5(int n);
int caller_h5_ok(int x) { return 10 / (h5(1) - 1 + 1); }
int caller_h5_bad(int x) { return 10 / (h5(1) - 2); }
int caller_h5_req_bad(int x) { return h5(-1); }
/* variadic: prototype, call, contract redeclaration */
int hv(int n, ...);
int caller_hv_before_bad(int x) { return 10 / (hv(1) - 2); }
#pragma cereal ensures return == n + 1
int hv(int n, ...);
int caller_hv_after_bad(int x) { return 10 / (hv(1) - 2); }
int caller_hv_after_ok(int x) { return 10 / (hv(1) - 1 + 1); }
/* recursion through a variadic with a contract */
int rv(int n, ...)
{
#pragma cereal requires n >= 0 && n < 50
#pragma cereal ensures return == 0
    if (n == 0)
        return 0;
    return rv(n - 1);
}
int rv2(int n, ...)
{
#pragma cereal requires n >= 0 && n < 50
#pragma cereal ensures return == 0
    if (n == 0)
        return 0;
    return rv2(n - 1, 7);
}
