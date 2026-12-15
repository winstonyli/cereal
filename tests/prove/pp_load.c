/* L (docs/PROVE_POINTEE_C1_PLAN.md): a pointer to pointers is an allocation of pointer elements; an element is loaded as the object
 * of its load site, and the holder owes the bounds goal. */
struct S { char **names; long n; };
char **mk(void);
int elem(char **pp, long i, long j) { return pp[i][j]; }
int elem_ok(char **pp)
{
#pragma cereal requires $len(pp) >= 2
    char *s = pp[1];
    return s[0];
}
int deref(int **pp) { return **pp; }
int field(struct S *s, long i) { return s->names[i][0]; }
int result(void) { return mk()[0][0]; }
int deep(int ***p) { return p[0][0][0]; }
int loop(char **pp, long n)
{
#pragma cereal requires n >= 0 && $len(pp) >= (unsigned long)n
    int s = 0;
    for (long i = 0; i < n; i++)
        s += pp[i][0] != 0;
    return s;
}

/* what stays refused */
long as_long(int **pp) { return *(long *)pp; }
#pragma cereal requires $len(pp) >= 1
void take(char **pp);
void pass(char **pp) { take(pp); }
int in_spec(char **pp)
{
#pragma cereal requires $len(pp) >= 1 && $len(pp[0]) >= 1
    return pp[0][0];
}

/* an element loaded twice is one object that may be any int array, so x and y may be one: both divisors are 0 then, and neither is proved */
int twice(int **pp) { int *x = *pp; int *y = *pp; x[0] = 1; y[0] = 0; return 10 / x[0]; }
int twice_copy(int **pp) { int **q = pp; int *x = q[0]; int *y = pp[0]; x[0] = 1; y[0] = 0; return 10 / x[0]; }
