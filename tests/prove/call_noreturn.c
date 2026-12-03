/* A noreturn callee ends its path, also when the attribute is on the prototype only. */
void die(void) __attribute__((noreturn));
_Noreturn void die2(void);
void die3(void);
void die3(void) __attribute__((noreturn));
int f(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    die();
    return 0;
}
int g(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    die2();
    return 0;
}
int h(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    die3();
    return 0;
}
void ret(void);
int not_noreturn(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    ret();
    return 0;
}
/* order: C lets 10 / n run before die4 (6.5.2.2p10), so the divisor goal is owed and fails at n == 0: the path ends only at the
 * end of the full expression (x1 T1, docs/PROVE_UNSEQ_PLAN.md).  Before T1 the evaluator assumed false right after the call
 * and printed proved. */
_Noreturn int die4(int);
int order(int n)
{
    return die4(n) + 10 / n;
}
/* The kill waits for the end of the full expression (x1 T1): nothing follows die4 in ret_die and br_die, so they prove; in
 * die_ens, init_die and local_die the divisor may run first (6.5.2.2p10, 6.7.9p23), and die5's ensures is not assumed. */
int ret_die(int n)
{
#pragma cereal ensures return == 1
    return die4(n);
}
int br_die(int n)
{
#pragma cereal ensures return == 1
    if (die4(n) > 0) return 1;
    return 1;
}
#pragma cereal ensures return == 1
_Noreturn int die5(int);
int die_ens(int n)
{
    return die5(n) + 10 / n;
}
int join_die(int k, int n)
{
    int x = 0;
    if (k) x = die4(n) + 0;
    return 10 / n + x;
}
struct S2 { int x, y; };
int init_die(int n)
{
    struct S2 s = { die4(n), 10 / n };
    return s.x;
}
int local_die(int n)
{
    int t = die4(n) + 10 / n;
    return t;
}
/* dief_pair: needpos may run before dief (6.5.2.2p10), so its requires is owed on the path before the kill (x1 T2). */
_Noreturn int dief(int);
#pragma cereal requires n > 0
int needpos(int n);
int dief_pair(int n)
{
    return dief(n) + needpos(n);
}
