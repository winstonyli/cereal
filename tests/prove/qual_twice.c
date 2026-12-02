/* Reads the prover cannot give one term per value, and calls that return twice (r1, p1 probe round 6).  Each refuses; the last two
 * functions are the safe neighbours that stay proved. */
struct jbt { long x[25]; };
typedef struct jbt jb[1];
int setjmp(jb);
int _setjmp(jb);
int __sigsetjmp(jb, int);
void longjmp(jb, int) __attribute__((noreturn));

/* vol_ptr: a volatile pointee may change between the check and the index */
int vol_ptr(volatile int *a)
{
#pragma cereal requires $len(a) == 10
    if (a[0] < 0 || a[0] >= 10) return 0;
    return a[a[0]];
}

/* vol_cast: the same through a volatile view of a plain parameter */
int vol_cast(int *p)
{
#pragma cereal requires $len(p) == 10
    volatile int *v = p;
    if (v[0] < 0 || v[0] >= 10) return 0;
    return p[v[0]];
}

/* vol_store: a store through a volatile lvalue */
void vol_store(volatile int *a)
{
#pragma cereal requires $len(a) == 10
    a[0] = 1;
}

/* atom_ptr: an atomic pointee may change under another thread */
int atom_ptr(_Atomic int *a)
{
#pragma cereal requires $len(a) == 10
    if (a[0] < 0 || a[0] >= 10) return 0;
    return a[a[0]];
}

/* atom_field: an atomic field */
struct A { _Atomic int n; };
int atom_field(struct A *w, int *a)
{
#pragma cereal requires $len(a) == 10
    if (w->n < 0 || w->n >= 10) return 0;
    return a[w->n];
}

/* vol_struct: a field of a volatile struct (already refused as a volatile field) */
struct W { int n; };
int vol_struct(volatile struct W *w, int *a)
{
#pragma cereal requires $len(a) == 10
    if (w->n < 0 || w->n >= 10) return 0;
    return a[w->n];
}

/* twice: setjmp returns a second time after longjmp, with k == 100 */
int twice(int *a, struct jbt *env)
{
#pragma cereal requires $len(a) == 10
    volatile int k = 0;
    if (setjmp(env) == 0) {
        k = 100;
        longjmp(env, 1);
    }
    return a[k];
}

/* twice_glibc: glibc's setjmp macro calls _setjmp */
int twice_glibc(int *a, struct jbt *env)
{
#pragma cereal requires $len(a) == 10
    volatile int k = 0;
    if (_setjmp(env) == 0) {
        k = 100;
        longjmp(env, 1);
    }
    return a[k];
}

/* twice_sig: sigsetjmp's glibc name */
int twice_sig(int *a, struct jbt *env)
{
#pragma cereal requires $len(a) == 10
    int k = 0;
    if (__sigsetjmp(env, 0) == 0)
        k = 100;
    return a[k];
}

/* vol_local: a volatile local whose address is never taken keeps its value (proved) */
int vol_local(int *a)
{
#pragma cereal requires $len(a) == 10
    volatile int k = 3;
    return a[k];
}

/* jump_only: a function that only longjmps out is fine (proved) */
int jump_only(int *a, struct jbt *env, int i)
{
#pragma cereal requires $len(a) == 10
    if (i < 0 || i >= 10)
        longjmp(env, 1);
    return a[i];
}

/* e4 probe (2026-12-02): the vol_local rule reaches every object whose address the prover never lets escape (& of a local or
 * parameter refuses): a volatile or atomic parameter, a pointer that is itself volatile or atomic, an atomic local.  Each check-then-
 * use is proved; they flip if the rule changes to a fresh value per read. */
int vol_param(volatile int i, int *a)
{
#pragma cereal requires $len(a) == 10
    if (i < 0 || i >= 10) return 0;
    return a[i];
}

int vol_ptr_self(int *volatile p)
{
#pragma cereal requires $len(p) == 10
    if (p[0] < 0 || p[0] >= 10) return 0;
    return p[p[0]];
}

int atom_local(int *a, int n)
{
#pragma cereal requires $len(a) == 10
    _Atomic int i = n;
    if (i >= 0 && i < 10) return a[i];
    return 0;
}

/* cast_drop: a read through a plain lvalue is plain: if the object is defined volatile, that read is undefined (C11 6.7.3p6), and if
 * it is not, another thread's write is a data race (5.1.2.4p25) (proved) */
int cast_drop(volatile int *a, int *b)
{
#pragma cereal requires $len(a) == 1 && $len(b) == 10
    int *p = (int *)a;
    if (p[0] < 0 || p[0] >= 10) return 0;
    return b[p[0]];
}
