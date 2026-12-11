struct L { char *p; char *end; int n; };
int peek(struct L *l) { return l->p[0]; }
int bump(struct L *l) { l->p = l->p + 1; return l->p[0]; }
int bump_req(struct L *l)
{
#pragma cereal requires $len(l->p) >= 2
    l->p = l->p + 1;
    return l->p[0];
}
int bump2(struct L *l)
{
#pragma cereal requires $len(l->p) >= 2
    l->p = l->p + 1;
    l->p = l->p + 1;
    return l->p[0];
}
void seek(struct L *l, long k) { l->p = l->p + k; }
int loop(struct L *l, int n)
{
    int s = 0;
    for (int i = 0; i < n; i++) { s += l->p[0]; l->p = l->p + 1; }
    return s;
}
int inc(struct L *l) { l->p++; return l->p[0]; }
int other(struct L *l) { l->p = l->end; return l->p[0]; }
int nul(struct L *l) { l->p = 0; return l->n; }
