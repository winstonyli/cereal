struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct T3 { struct T t; int j; };
struct W { struct S *s; int k; };
struct P { struct S *arr; int n; };
struct A { struct S e[3]; int k; };
struct L { struct L *next; int *d; int v; };
struct Q { int *buf; int *other; };
void init(struct S *s);
void clear(struct S *s);
void other(int k);
int ok(int k);
int cond(struct S *s);
struct S *mk(void);
struct S *pick(struct S *s);
int **addr(struct S *s);
int *getb(struct S *s);
void clr_ip(int **pp);
void clr_t(struct T *t);
void clr_t3(struct T3 *t);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_q(struct Q *q);
void clr_a(struct A *q);
void clr_p(struct P *q);
void die(void) __attribute__((noreturn));
int rec(struct S *s, int n);
int *lookup(int c);
void use(int *p);
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);
int g_046_sbn_loopcont_orsep_g2(struct S *s, int *a, int c, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 6
    int i = 0, j = 0;
    if (s->buf == 0) return 0;
    for (i = 0; i < n; i++) {
    #pragma cereal invariant i >= 0 && i <= n
        if (i == 1) continue;
        clear(s);
    }
    if (!s->buf || c > 100) return a[100];
    return 0;
}
