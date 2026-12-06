/* A value gcc folds to a constant still owes the goals of what it evaluates (x2 of r2 stage 3; since c1 the checker's EF_KEEP):
 * the typed tree folds a value only when nothing it drops varies, so each of these owes its divisor or bounds goal. */
int comma_div(int n) { return (10 / n, 1); }
int comma_store(int n) { int x; return (x = 10 / n, 1); }
int div_mul(int n) { return 10 / n * 0; }
int div_and(int n) { return (10 / n) & 0; }
int index_mul(int *p, int n)
{
#pragma cereal requires $len(p) == 4
    return p[n] * 0;
}
int comma_flt(int n) { return (10 / n, 1.0) > 0; }      /* unfolded, then refused: floating values are outside the subset */
int comma_ok(int n)
{
#pragma cereal requires n != 0
    return (10 / n, 1);
}

/* (c1) a constant gcc folds keeps what it drops when that varies, whatever the operation, and an undefined operation on
 * constants alone stays an expression (b1), so each owes its goal or is refused */
int shl_c(void) { return 1 << 40; }
int shl_neg(void) { return 0 << -1; }
int div0_comma(void) { return (10 / 0, 1); }
int comma_ice(int n) { return (10 / n, 5) + 1; }
int expect_arg(int n) { return __builtin_expect(10 / n * 0, 0); }
int expect_val(int n) { return __builtin_expect(1, 10 / n); }
int popcount_arg(int n) { return __builtin_popcount(10 / n * 0); }
int clz0(void) { return __builtin_clz(0); }
int clz_trunc(void) { return __builtin_clz(4294967296L); }     /* converts to 0: undefined as clz0 */
int null_mul(void) { return *(int *)0 * 0; }
unsigned umul0(unsigned x, int n) { return x * 0 + 10 / n; }
int abs_min(void) { return __builtin_abs(-2147483647 - 1); }   /* signed overflow: the banner's, as -INT_MIN; folds, owes nothing */
int cplx_comma(void) { return (1.0 + 2.0i, 5); }       /* a complex constant does not vary: folds to 5 */

/* owe nothing: the operand is never evaluated */
int and_dead(int n) { return 0 && 10 / n; }
int cond_dead(int n) { return 1 ? 2 : 10 / n; }
int cond_dead_ub(void) { return 1 ? 2 : 1 << 40; }      /* the arm not picked keeps nothing: folds to 2 */
