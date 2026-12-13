/* An interior address as a call argument (`&p->m`, `&p[i].m`, `&local.f`, a decayed array field) is an ordinary pointer argument, a window on the
 * member (docs/PROVE_WINDOW_PLAN.md): a contract-free callee may write through it (every field array is havoced), and the call owes b1 on the
 * parent's element for a record pointee (an integer array member owes nothing). */
struct M { int a; int b; };
struct E { struct M m; int w[4]; struct E *nx; };
void use(int *q);
void use_m(struct M *q);
int field_after(struct E *p)
{
#pragma cereal ensures return == 0
    int before = p->m.a;
    use_m(&p->m);
    return p->m.a - before;
}
void elem(struct E *p, int i)
{
    use_m(&p[i].m);
}
void elem_in(struct E *p, int i)
{
#pragma cereal requires i >= 0 && i < $len(p)
    use_m(&p[i].m);
}
void next_without(struct E *p)
{
    use_m(&p->nx->m);
}
void next_with(struct E *p)
{
#pragma cereal requires $len(p->nx) >= 1
    use_m(&p->nx->m);
}
void decayed(struct E *p)
{
    use(p->w);
}
void scalar_field(struct E *p)
{
    use(&p->m.a);
}
void local_field(void)
{
    struct E e;
    use_m(&e.m);
}
void cast_arg(struct E *p)
{
    use((int *)&p->m);
}
