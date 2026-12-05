/* A noreturn call's reach (r2, s3): its kill is one more cell in the sibling sets (prove_pois.c), so it excuses the goals of what
 * is sequenced after it, under the path it ran on, and none of a sibling's that may run before it (seq_dead).  The full expression's
 * end still ends its path (seq_kill). */
_Noreturn void die0(void);
_Noreturn void die1(void);
_Noreturn int dief(int);
#pragma cereal requires k > 0
int needpos(int k);
int needpos2(int a, int b);
#pragma cereal ensures n < 10
int h(int n);

/* proved: the kill is sequenced before the goal */
int k_chain(int n) { return ({ if (n == 0) die0(); 10 / n; }); }
int k_comma2(int n) { return (n == 0 ? dief(n) : 0, 10 / n); }
int k_arg(int n) { return needpos(n > 0 ? n : dief(n)); }
int k_div(int n) { return 10 / (n ? n : dief(n)); }
int k_and(int n) { return (n || dief(n)) && 10 / n; }
int nested(int c, int n) { return ({ if (n == 0) die0(); (c ? 10 / n : 0); }); }
int two_kills(int n, int m) { return ({ if (n == 0) die0(); ({ if (m == 0) die1(); 10 / n + 10 / m; }); }); }
int loop_kill(int n, int m) { return ({ while (m > 0) m--; if (n == 0) die0(); 10 / n; }); }

/* not proved: a sibling may run before the kill */
int k_sib(int n) { return ({ if (n == 0) die0(); 1; }) + 10 / n; }
int nr_arm(int c, int n) { return (c ? dief(n) : 0) + 10 / n; }
int elvis_kill(int n) { return (dief(n) ?: 0) + 10 / n; }
int arg_kill(int n) { return needpos2(dief(n), 10 / n); }
/* the pair n++ / n: a kill under the operation may run after one of its operands, so it excuses no pair (opord); the read itself
 * follows its index, so its bounds goal is excused where c != 0 */
int idx_pair(int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 100
    return a[n++ + (c ? dief(n) : n)];
}
/* an ensures over the arguments is excused at the call like a requires, so what it assumes after the call is excused alike: b[n] may
 * run before the kill, and does not get n < 10 */
int ens_kill(int *b, int n)
{
#pragma cereal requires $len(b) == 10
    return ({ if (n >= 10) die0(); h(n); 1; }) + b[n];
}
