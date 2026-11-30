/* A NULL given to a callee (docs/PROVE_NULL_PLAN.md, N3).  A struct or array pointee is refused (the callee assumes one element); an
 * integer, char or void pointee is taken, unless the contract uses its length.  An ensures conjunct over the arguments alone is owed
 * at the call like a requires ("ensures of f at its arguments"): the callee's own post-hypothesis would otherwise be false for a
 * violating argument and every later read would prove silently. */
struct S { int *buf; int x; };
void take_int(int *p);
void take_char(char *p);
void take_void(void *p);
void take_req(int *p);
#pragma cereal requires p != 0
void take_req(int *p);
void take_len(int *p);
#pragma cereal requires $len(p) >= 1
void take_len(int *p);
void fill(int *p);
#pragma cereal ensures p != 0
void fill(int *p);
void fill_s(struct S *s);
struct S *get(struct S *s);
void take_arr(int (*p)[4]);

void a_int(void) { take_int(0); }
void a_char(void) { take_char((char *)0); }
void a_void(void) { take_void(0); }
void a_req(void) { take_req(0); }
void a_len(void) { take_len(0); }
void a_ens(int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(0);
    a[100] = 1;
}
void a_ens_field(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    fill(s->buf);
    if (!s->buf) a[100] = 1;
}
void a_struct(void) { get(0); }
void a_arr(void) { take_arr(0); }
void fill2(int *p, int *q);
#pragma cereal ensures q != 0
void fill2(int *p, int *q);
/* the parameter an ensures names is the second one: a NULL there is refused, a NULL in the first is taken */
void a_ens_second(int *a)
{
#pragma cereal requires $len(a) >= 4
    fill2(a, 0);
    a[100] = 1;
}
void a_ens_other(int *a)
{
#pragma cereal requires $len(a) >= 4
    fill2(0, a);
    a[100] = 1;
}
/* a runtime-null path: the ensures is owed and fails */
void a_ens_guard(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p) fill(p);
    a[100] = 1;
}
/* a pointer the caller knows is non-null owes nothing */
void a_ens_ok(int *p, int *a)
{
#pragma cereal requires p != 0
#pragma cereal requires $len(a) >= 4
    fill(p);
    a[100] = 1;
}
/* the integer analogue */
int chk(int n);
#pragma cereal ensures n != 0
int chk(int n);
int a_chk_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    chk(0);
    return a[100];
}
int a_chk_ok(int *a)
{
#pragma cereal requires $len(a) >= 4
    chk(3);
    return a[100];
}
/* a null-tolerant contract holds of NULL when n is 0 */
void tol(int *p, int n);
#pragma cereal ensures n == 0 || p != 0
void tol(int *p, int n);
void a_tol(int *a)
{
#pragma cereal requires $len(a) >= 4
    tol(0, 0);
    a[100] = 1;
}
/* an argument-only conjunct beside a return one is still owed */
int mix(int *p);
#pragma cereal ensures p != 0 && return == 0
int mix(int *p);
int a_mix(int *a)
{
#pragma cereal requires $len(a) >= 4
    mix(0);
    return a[100];
}
/* an ensures naming no parameter owes nothing */
int zero(void);
#pragma cereal ensures return == 0
int zero(void);
int a_zero(int *a)
{
#pragma cereal requires $len(a) >= 4
    zero();
    return a[100];
}
