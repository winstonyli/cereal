/* A callee's contract is proved under banner entry 0 (its pointer parameters are distinct allocations), so a call passing two pointers must show them
 * distinct: two of parameters, local objects and string literals are (the caller's own entry 0); one that is a call result or a held object may be
 * any of the others, of any width (an int * and a char * over the same bytes), and the call is refused.  Controls: ok_*; false twins: bad_*. */
struct HD { char *c; int n; };
#pragma cereal ensures $len(return) >= 4
char *cone(void);
#pragma cereal ensures $len(return) >= 4
int *ione(void);
#pragma cereal requires $len(p) >= 1 && $len(q) >= 4
#pragma cereal ensures return == 1
int f_ic(int *p, char *q);
#pragma cereal requires $len(p) >= 1 && $len(q) >= 4
#pragma cereal ensures return == 1
int f_ii(int *p, int *q);
#pragma cereal requires $len(q) >= 4
#pragma cereal ensures return == 1
int f_c(char *q);
int ok_params(int *a, char *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 4
#pragma cereal ensures return == 1
    return f_ic(a, b);
}
int ok_local(int *a)
{
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 1
    char t[4];
    return f_ic(a, t);
}
int ok_one_result(void)
{
#pragma cereal ensures return == 1
    return f_c(cone());
}
int bad_result(int *a)
{
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 1
    char *r = cone();
    return f_ic(a, r);
}
int bad_result_same_width(int *a)
{
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 1
    int *r = ione();
    return f_ii(a, r);
}
int bad_two_results(void)
{
#pragma cereal ensures return == 1
    int *x = ione();
    int *y = ione();
    return f_ii(x, y);
}
int bad_field(int *a, struct HD *h)
{
#pragma cereal requires $len(a) >= 1 && $len(h) >= 1 && $len(h->c) >= 4
#pragma cereal ensures return == 1
    return f_ic(a, h->c);
}
