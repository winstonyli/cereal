/* A contract may name a returned pointer, and $len counts in its operand's static pointee size (docs/PROVE_STORED_LEN_PLAN.md, S1, S2). */
struct T12 { int a, b, c; };
struct Inc;
struct E0 { };
int *typed(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
void *alloc(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
void *alloc_eq(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) == n
    ;
}
int *nonnull(void)
{
#pragma cereal ensures return != 0
    ;
}

/* ---- a typed result: elements ---- */
int t_last(void) { int *p = typed(4); return p[3]; }            /* proved */
int t_past(void) { int *p = typed(4); return p[4]; }            /* not proved */

/* ---- a void * result: bytes, floored to elements ---- */
int v_int_last(void) { int *p = alloc(4 * sizeof(int)); return p[3]; }      /* proved */
int v_int_past(void) { int *p = alloc(4 * sizeof(int)); return p[4]; }      /* not proved */
int v_char(void) { char *p = alloc(4); return p[3]; }                       /* proved */
int v_char_past(void) { char *p = alloc(4); return p[4]; }                  /* not proved */
int v_long10(void) { long *p = alloc(10); return p[0]; }                    /* proved: 10 bytes hold one long */
int v_long10_past(void) { long *p = alloc(10); return p[1]; }               /* not proved: bytes 8..15 of 10 */
int v_int6_past(void) { int *p = alloc(6); return p[1]; }                   /* not proved */
int v_t12(void) { struct T12 *p = alloc(24); return p[1].c; }               /* proved */
int v_t12_past(void) { struct T12 *p = alloc(20); return p[1].c; }          /* not proved: bytes 20..23 of 20 */
int v_sym(unsigned n) { long *p = alloc(n); if (n >= 16) return p[1]; return 0; }       /* proved */
int v_sym_past(unsigned n) { long *p = alloc(n); if (n >= 15) return p[1]; return 0; }  /* not proved */

/* ---- an exact byte count that the element size does not divide leaves a model ---- */
int eq_exact(void) { char *p = alloc_eq(4); return p[3]; }                  /* proved */
int eq_floor(void) { int *p = alloc_eq(10); return p[1]; }                  /* proved: two ints */
int eq_floor_past(void) { int *p = alloc_eq(10); return p[2]; }             /* not proved */
int eq_not_vacuous(void) { long *p = alloc_eq(10); return 1 / (int)(p[0] - p[0]); }    /* the divisor is not proved: the path is alive */
int eq_prune(long n)
{
#pragma cereal requires n >= 0
    int *p = alloc_eq(n);
    return 10 / (n % 4 == 0);       /* not proved: n need not be a multiple of 4 */
}

/* ---- a cast in a spec ---- */
int c_char(int *q)
{
#pragma cereal requires $len((char *)q) >= 16
    return q[3];                    /* proved */
}
int c_char_past(int *q)
{
#pragma cereal requires $len((char *)q) >= 16
    return q[4];                    /* not proved */
}
int c_char15(int *q)
{
#pragma cereal requires $len((char *)q) >= 15
    return q[3];                    /* not proved: 15 bytes are three ints */
}
int c_void(int *q)
{
#pragma cereal requires $len((void *)q) >= 16
    return q[3] + q[4];             /* [3] proved, [4] not */
}
int c_short(int *q)
{
#pragma cereal requires $len((short *)q) >= 3
    return q[0] + q[1];             /* [0] proved, [1] not: six bytes */
}
int c_up(char *q)
{
#pragma cereal requires $len((long *)q) >= 2
    return q[15] + q[16];           /* [15] proved, [16] not */
}
int c_off(int *q)
{
#pragma cereal requires $len((char *)(q + 1)) >= 8
    return q[2] + q[3];             /* [2] proved, [3] not */
}
int c_inc(int *q)
{
#pragma cereal requires $len((struct Inc *)q) >= 1
    return q[0];                    /* refused: a pointee of unknown size */
}
int c_same(int *q)
{
#pragma cereal requires $len((unsigned *)q) >= 4
    return q[3];                    /* proved: the same size, unchanged */
}
int c_zero(struct E0 *e)
{
#pragma cereal requires $len(e) >= 2
    return 1;                       /* translates: the same (zero) size needs no scaling */
}
int c_zero_cast(int *q)
{
#pragma cereal requires $len((struct E0 *)q) >= 2
    return q[0];                    /* refused */
}

/* ---- the callee's own exit ---- */
int *own_len(int *p)
{
#pragma cereal requires $len(p) >= 4
#pragma cereal ensures $len(return) >= 4
    return p;                       /* proved */
}
int *own_len_off(int *p)
{
#pragma cereal requires $len(p) >= 4
#pragma cereal ensures $len(return) >= 4
    return p + 1;                   /* not proved */
}
int *own_cap(int *p)
{
#pragma cereal requires $len(p) >= 2
#pragma cereal ensures $len((char *)return) >= 8
    return p;                       /* proved, and only by the assumption that an object is under 2^64 bytes */
}
int *own_id(int *p)
{
#pragma cereal ensures return == p
    return p;                       /* proved */
}
int *own_id_bad(int *p)
{
#pragma cereal ensures return == p
    return p + 1;                   /* not proved */
}
int *own_nonnull(int *p)
{
#pragma cereal ensures return != 0
    return p;                       /* not proved: p may be NULL */
}
int *own_null(void)
{
#pragma cereal ensures return == 0
    return 0;                       /* proved */
}

/* ---- a pointer contract at a call ---- */
int *ident(int *p)
{
#pragma cereal ensures return == p
    return p;
}
int use_nonnull(void) { int *p = nonnull(); return p != 0 ? 1 : 1 / 0; }    /* the dead division is proved */
int use_ident(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *q = ident(a);
    return q[0];                    /* not proved: the result stays a new object, as the assumption line says */
}
int consume(int *q)
{
#pragma cereal requires $len(q) >= 4
    return q[3];
}
int pass_ok(void) { return consume(alloc(16)); }        /* requires of consume proved */
int pass_short(void) { return consume(alloc(15)); }     /* not proved: three ints */

/* ---- a cast of the result in the callee's contract ---- */
int *bytes(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len((char *)return) >= n
    ;
}
int use_bytes(void) { int *p = bytes(10); return p[1] + p[2]; }     /* [1] proved, [2] not: ten bytes */
int *maybe(void)
{
#pragma cereal ensures return == 0
    ;
}
int use_null(void) { int *p = maybe(); return p == 0 ? 1 : 1 / 0; }     /* the dead division is proved */
