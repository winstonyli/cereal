/* A write that never takes effect hides nothing from a sibling and leaves the state alone (prove_pois.c, unseen). */
struct S { char *buf; long n; char *p; };
int add2(int a, int b);
int add3(int a, int b, int c);
long get(struct S *s);
_Noreturn void my_exit(int);
void may_return(int);

int need9(struct S *s)
{
#pragma cereal requires $len(s->p) >= 9
    return s->p[8];
}

int needn(struct S *s)
{
#pragma cereal requires s->n >= 9
    return 0;
}

/* proved: the store is sequenced after the kill */
int dead_p(struct S *s, char *a)
{
#pragma cereal requires $len(s->p) >= 9
    return add2(need9(s), (my_exit(1), (s->p = a)[0]));
}

int dead_n(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (my_exit(1), (int)(s->n = 0)));
}

/* proved: a noreturn sibling's own writes are never seen */
int exit_n(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (my_exit(1), 0));
}

/* proved: a call behind the kill writes nothing a sibling sees */
int dead_call(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (my_exit(1), (int)get(s)));
}

/* proved: the kill is deeper in the comma's left operand */
int deep_kill(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (add2(1, (my_exit(1), 2)), (int)(s->n = 0)));
}

/* proved: the kill is an operand of the store itself */
int kill_value(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (int)(s->n = (my_exit(1), 0)));
}

/* proved: a read beside the kill and a dead call keeps its value */
long dead_read(struct S *s, char *b)
{
#pragma cereal requires s->n == 2 && $len(b) >= 3
    return b[s->n] + (my_exit(1), get(s));
}

/* not proved: the store may run before the call, the kill after both */
int after_store(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), ((int)(s->n = 0), my_exit(1), 0));
}

/* refused: the same with a pointer field */
int after_store_p(struct S *s, char *a)
{
#pragma cereal requires $len(s->p) >= 9
    return add2(need9(s), ((s->p = a)[0], my_exit(1), 0));
}

/* not proved: the kill and the store are unsequenced arguments */
int beside(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add3(needn(s), (my_exit(1), 0), (int)(s->n = 0));
}

/* not proved: the kill and the store are operands of one + */
int plus(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (my_exit(1), 0) + (int)(s->n = 0));
}

/* not proved: the kill runs on one branch only */
int half(struct S *s, int c)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), ((c ? my_exit(1) : (void)0), (int)(s->n = 0)));
}

/* not proved: the callee may return */
int returns(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (may_return(1), (int)(s->n = 0)));
}

/* not proved: the kill is in the comma's right operand, the store in its left */
int kill_right(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), ((int)(s->n = 0), (my_exit(1), 0)));
}

/* not proved: the walk meets the store first (the call may still run before it; left as is) */
int dead_first(struct S *s)
{
#pragma cereal requires s->n >= 9
    return add2((my_exit(1), (int)(s->n = 0)), needn(s));
}

/* not proved: the bounds goal of a read after the call is owed where the call returned */
int still_owed(struct S *s, char *b)
{
#pragma cereal requires s->n >= 9
    return add2(needn(s), (my_exit(1), 0)) + b[0];
}

/* not proved: an initializer's elements run in any order, so the second may read before the first's kill; the dead store's
 * value must not reach it */
int init_slot(int x)
{
    int t[2] = { (my_exit(1), (x = 1)), 100 / x };
    return t[0];
}

int init_field(struct S *s)
{
    int t[2] = { (my_exit(1), (int)(s->n = 1)), 100 / (int)s->n };
    return t[0];
}

int init_own(struct S *s)
{
    int t[2] = { (int)(s->n = (my_exit(1), 1)), 100 / (int)s->n };
    return t[0];
}

int init_bounds(struct S *s, char *b)
{
#pragma cereal requires $len(b) >= 1
    int t[2] = { (my_exit(1), (int)(s->n = 0)), b[s->n] };
    return t[0];
}

/* not proved: both arms die, and the call may run before either */
int both(struct S *s, int c)
{
    return add2(needn(s), c ? (my_exit(1), (int)(s->n = 100)) : (my_exit(2), (int)(s->n = 200)));
}

int first100(struct S *s)
{
    return add2((my_exit(1), (int)(s->n = 100)), needn(s));
}
