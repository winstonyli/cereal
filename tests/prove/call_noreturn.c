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
/* KNOWN FALSE PROOF (2026-12-02, PARKED "A noreturn call in an unsequenced operand"): the evaluator assumes false right
 * after die4 returns, but C lets 10 / n run first (6.5.2.2p10), so the divisor goal is owed and fails at n == 0.  This
 * golden flips when the kill is deferred to the end of the full expression (x1, docs/PROVE_UNSEQ_PLAN.md). */
_Noreturn int die4(int);
int order(int n)
{
    return die4(n) + 10 / n;
}
