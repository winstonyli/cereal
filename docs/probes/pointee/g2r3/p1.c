struct S { int *tab[4]; };
struct T { int k; };
int *mk(void);
int mkn(int *p);

/* site-keyed path alloc carried across iterations through an alias */
int sitekey(struct S *s, int n)
{
    int r = 0;
    int *prev = 0;
    for (int i = 0; i < 4; i++) {
        int *p = s->tab[i];
        p[5] = 1;
        if (i) r += prev[3];
        prev = p;
    }
    return r;
}
/* today's loop pin */
int pin(int n, int *a)
{
#pragma cereal requires $len(a) >= 1
    int s = 0;
    for (int i = 0; i < n; i++) {
        int *p = mk();
        for (int j = 0; j < n; j++) s += p[j];
    }
    return s;
}
/* reassigned call-result local in loop today */
int reasgn(int n)
{
    int s = 0;
    int *p = mk();
    for (int i = 0; i < n; i++) {
        p = mk();
        s += p[0];
    }
    return s;
}
int callres_plain(void)
{
    int *p = mk();
    return p[0];
}
