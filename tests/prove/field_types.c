/* Field widths and signs: short, signed and unsigned char, bool, an enum; a store truncates. */
enum E { A, B };
struct S { short s; signed char sc; unsigned char uc; _Bool b; enum E e; unsigned u; };

int sext(struct S *p)
{
#pragma cereal ensures return == -1
    p->s = -1;
    return p->s;
}

int narrow(struct S *p, int v)
{
#pragma cereal ensures return == 44
    p->uc = (unsigned char)300;
    return p->uc;
}

int signs(struct S *p)
{
#pragma cereal ensures return == 0
    p->sc = -1;
    return p->sc + 1;
}

unsigned wide(struct S *p)
{
#pragma cereal ensures return == 4294967295u
    p->u = 4294967295u;
    return p->u;
}

int enumv(struct S *p)
{
#pragma cereal ensures return >= 0
    return p->e;
}
