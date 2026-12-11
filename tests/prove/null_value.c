/* NULL as a value and a comparison operand (docs/PROVE_NULL_PLAN.md, N3).  NULL is a 64-bit zero of pointer type; == and != against it
 * is the pointer's own nullness test; a pointer-to-pointer compare is built in tests/prove/array_member.c; the rest keep their refusal. */
#include <stddef.h>
struct S { int *buf; int x; };
struct N { int k; struct N *next; };
struct N *lookup(struct S *s);
int *getp(struct S *s);

int eq_zero(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == 0) return a[0];
    return a[1];
}
int zero_ne(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (0 != p) return a[0];
    return a[1];
}
int null_null(int *a)
{
#pragma cereal requires $len(a) >= 4
    if (NULL == NULL) return a[0];
    return a[100];
}
int *ret_null_int(int x) { if (x) return 0; return NULL; }
struct N *ret_null_struct(int x) { if (x) return NULL; return 0; }
int call_eq(struct S *s) { return lookup(s) == 0; }
int field_eq(struct N *n, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (n->next == NULL) return a[0];
    return a[1];
}
/* the comparisons that stay refused (== and != between two pointers are built: tests/prove/array_member.c) */
int ptr_rel(int *p, int *q) { return p < q; }
int ptr_int(int *p) { return p == (int *)5; }
/* a spec: ensures about NULL of a returned pointer (ens_nonzero is not proved: p may be NULL) */
int *ens_zero(int x)
{
#pragma cereal ensures return == 0
    return 0;
}
int *ens_nonzero(int *p)
{
#pragma cereal ensures return != 0
    return p;
}
/* a callee whose retained contract is the only NULL */
int nn(int *q)
{
#pragma cereal requires q != 0
    return 1;
}
int nn_unknown(int *q) { return nn(q); }
int nn_guarded(int *q) { if (!q) return 0; return nn(q); }
int nn_local(void) { int b[4]; return nn(b); }
int nn_struct(struct N *s)
{
#pragma cereal requires s == 0
    return 0;
}
