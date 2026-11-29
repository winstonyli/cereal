/* A NULL given to a callee (docs/PROVE_NULL_PLAN.md, N3).  A struct or array pointee is refused (the callee assumes one element); an
 * integer, char or void pointee is taken, unless the contract uses its length or an ensures names it (the path would be vacuous). */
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
