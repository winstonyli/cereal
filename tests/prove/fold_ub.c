/* A value gcc folds to a constant still owes the goals of what it evaluates (x2 of r2 stage 3): the typed tree folds a value
 * only when nothing evaluated under it can be undefined, so each of these owes its divisor or bounds goal. */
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

/* owe nothing: the operand is never evaluated */
int and_dead(int n) { return 0 && 10 / n; }
int cond_dead(int n) { return 1 ? 2 : 10 / n; }
