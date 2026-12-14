/* Sequencing through the lowering's registers (x1 T3, docs/PROVE_UNSEQ_PLAN.md): a ?:, &&, ||, a valued split comma and a statement
 * expression run their operands in blocks of their own, ahead of the operation that loads their register; each root they leave is
 * tagged with that register, and its accesses join the operand that loads it (unsequenced access, 6.5p2) and its marks (poison). */
struct S2 { int x, y; };
int gp(int *);
int *lookup(int);
_Noreturn int dief(int);
void f(void);
void g(void);
void h(void);
#pragma cereal requires p->x == 0
int fp0(struct S2 *p);
#pragma cereal ensures p->x == 5
int fq(struct S2 *p);

/* not proved: an unsequenced pair through a register, or a read a sibling may write */
int cond_reg(int *a, int c, int n)
{
#pragma cereal requires n == 1 && $len(a) >= 3
    return a[n++ + (c ? n : 0) - 1];
}
int cond_cond(int *a, int n)
{
#pragma cereal requires n == 1 && $len(a) >= 3
    return a[n++ + (n ? 1 : 0)];
}
int and_first(int *a, int i, int j)
{
#pragma cereal requires i == 0 && $len(a) >= 2
    return a[i++ + (i && j)];
}
int spill(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 3
    return b[(a[0] = 1) + (c ? a[0] : 0)];
}
int elvis_reg(int *a, int n)
{
#pragma cereal requires n == 1 && $len(a) >= 4
    return a[n++ + (n ?: 1)];
}
int comma_reg(int *a, int c, int n)
{
    return n + ((c ? n++ : 0), 0);
}
int sx_reg(int *a, int n)
{
    return n++ + ({ int t = n; t; });
}
int arm_self(int *a, int c, int n)
{
    n = c ? n++ : 0;
    return n;
}
int and_rhs(int *a, int c, int n)
{
    n = (c && n++);
    return n;
}
int or_rhs(int *a, int c, int n)
{
    n = (c || (n = 1));
    return n;
}
int and_arm(int *a, int c, int d, int n)
{
    n = (c && (d ? n++ : 0));
    return n;
}
int and_load(int *a, int c)
{
#pragma cereal requires $len(a) >= 2
    return a[!(c && (a[0] = 1))];
}
int sx_loop(int *a, int m, int n)
{
    return n + ({ while (m > 0) { n++; m--; } 1; });
}
int call_reg(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 2
    a[0] = 1;
    return b[gp(a) * 0 + (c ? a[0] : 0)];
}
int arm_store(int *a, struct S2 *p, int c)
{
    p->x = 0;
    return fp0(p) + (c ? (p->x = 1) : 0);
}
int init_reg(int *a, int *b, int c, int n)
{
#pragma cereal requires n == 0 && $len(b) == 1
    struct S2 s = { b[n], c ? n++ : 0 };
    return n;
}
int comma_store(int *a, int c, int n)
{
    return n++ + (n = (c ? 1 : 1), 0);
}
int comma_call(int *a, struct S2 *p, int *b, int c)
{
#pragma cereal requires $len(b) == 10
    p->x = 100;
    return (fq(p), c ? 1 : 1) + b[p->x];
}
int nr_arm(int c, int n)
{
#pragma cereal requires c != 0
    return (c ? dief(n) : 0) + 10 / n;
}
/* a GNU ?: at the top of an operand: a kill in its first operand waits for the root that uses the value, past its branch */
int elvis_kill(int *a, int n)
{
    return (dief(n) ?: 0) + 10 / n;
}
/* an initializer that is not an integer and only loads the register: the roots' store makes it evaluated (effects through registers) */
int init_ptr(int *a, int c, int n)
{
    int *q = a + (n + (c ? n++ : 0));
    return 0;
}
int init_ptr_mem(int *a, int c)
{
#pragma cereal requires $len(a) >= 2
    int *q = a + (a[0] + (c ? (a[0] = 1) : 0));
    return 0;
}

/* proved or none owed */
int cond_reg_off(int *a, int c, int n)
{
#pragma cereal requires n == 1 && $len(a) >= 3 && c == 0
    return a[n++ + (c ? n : 0) - 1];
}
int cond_seq(int *a, int n)
{
    n = n++ ? 1 : 2;
    return n;
}
int and_lhs(int *a, int c, int n)
{
    n = (n++ && c);
    return n;
}
int and_cond(int *a, int c, int n)
{
    n = (c && n++) ? 1 : 2;
    return n;
}
int rejoin(int *a, int c, int k, int m)
{
#pragma cereal requires $len(a) >= 2
    if (k) {
        while (m)
            m--;
    }
    return a[0] + (c ? (a[1] = 2) : 0);
}
int elvis_seq(int *a, int n)
{
    n = n++ ?: 1;
    return n;
}
int sx_seq(int *a, int n)
{
    n = ({ n++; });
    return n;
}
int comma_void(int *a, int c)
{
    c ? f() : g(), h();
    return 0;
}
int sx_ptr(int *a, int n)
{
#pragma cereal requires $len(a) >= 2
    int *p = ({ n++; a + 1; });
    return p[0];
}
int comma_ptr(int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 2
    int *p = ((c ? n++ : 0), a + 1);
    return p[0];
}
int call_reg_off(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 2 && c == 0
    a[0] = 1;
    return b[gp(a) * 0 + (c ? a[0] : 0)];
}
int call_slot(int *a, int c, int n)
{
    return gp(a) + (c ? n : 0);
}
/* a GNU ?: loads its register twice: each access is kept once, so 30 levels stay linear (they doubled per level) */
int elvis_deep(int *a, int n)
{
#pragma cereal requires $len(a) >= 1
    return n + ((((((((((((((((((((((((((((((a[0] ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1)
        ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1) ?: 1);
}
/* an element that is not an integer, filled through a register that stores: its goals are owed (ev_drop) */
struct P2 { double p; int k; };
int init_elem(int *a, int c, int n)
{
    struct P2 s = { (double)(n + (c ? n++ : 0)), 0 };
    return 0;
}

/* not proved: a bounds goal with no invariant (no sequencing goal) */
int loop_reg(int *a, int c, int n)
{
#pragma cereal requires $len(a) >= n
    int s = 0;
    for (int i = 0; i < n; i++)
        s += c ? a[i] : 0;
    return s;
}

/* false alarms, parked (PARKED.md): a write replayed from a loop body is wild (any cell); poison ignores the path condition (the
 * call does not run at c == 0) */
int wild_loop(int *a, int m)
{
#pragma cereal requires $len(a) >= 2
    return a[0] + ({ while (m > 0) { a[1] = 2; m--; } 1; });
}
int excl_arms(int *a, int *b, int c)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 2
    a[0] = 1;
    return (c ? gp(a) * 0 : 0) + b[c ? 0 : a[0]];
}

/* a call node the lowering clones (the original is overwritten with a no-op, so the copy has the one allocation): a pointer local binds it,
 * and so does a direct use; both reads are not proved (lookup has no contract) */
int clone_call(int *a, int c)
{
    int *p = lookup(c ? 1 : 2);
    return p[0];
}
int clone_assign(int *a, int c)
{
    int *p;
    p = lookup(c ? 1 : 2);
    return p[0];
}
int clone_direct(int *a, int c)
{
    return lookup(c && 1)[1];
}

/* KNOWN FALSE PROOFS of banner entry 7, "the object a call returns is a new object each time the call runs" (docs/PROVE_STRUCT_COPY_PLAN.md,
 * p1): every function below is proved, and each claim is false when the callee returns the same array twice (one returns one array
 * every time, pick one of two), as the stores through p and q then overlap.  r0f is proved before the overwrite of unplaced nodes;
 * r1f to r4f put control flow in an argument, which the lowering rebuilds, and were refused while the original stayed behind as a node
 * that never runs.  They pin the documented assumption, not a feature. */
#pragma cereal ensures $len(return) >= 4
int *one(unsigned c);
#pragma cereal ensures $len(return) >= 4
int *pick(unsigned c);
int r0f(unsigned x)
{
#pragma cereal requires x < 4
#pragma cereal ensures return == 1
    int *p = one(1);
    int *q = one(1);
    p[1] = 3;
    q[1] = 4;
    return (p[1] == 3) && 1;
}
int r1f(unsigned x)
{
#pragma cereal requires x < 4
#pragma cereal ensures return == 1
    int *p = one(x ? 1 : 2);
    int *q = one(x ? 1 : 2);
    p[1] = 3;
    q[1] = 4;
    return (p[1] == 3) && 1;
}
int r2f(unsigned x)
{
#pragma cereal requires x < 4
#pragma cereal ensures return == 1
    int *p = one(x ? 1 : 2);
    int *q = one(x && 1);
    p[1] = 3;
    q[1] = 4;
    return (p[1] == 3) && 1;
}
int r3f(unsigned x, unsigned y)
{
#pragma cereal requires x < 4 && y < 4
#pragma cereal ensures return == 1
    int *p;
    int *q;
    p = one(x || y);
    q = pick(x ? 1 : 0);
    p[1] = 3;
    q[1] = 4;
    return (p[1] == 3) && 1;
}
int r4f(unsigned x, unsigned y)
{
#pragma cereal requires x < 4 && y < 4
#pragma cereal ensures return == 1
    int *p = pick(x ? 1 : 0);
    int *q = pick(y ? 1 : 0);
    p[2] = 3;
    q[2] = 4;
    return (p[2] == 3) && 1;
}
