/* A leaf or an element the integer width does not divide is refused when a call result shares its width's array (the index is in units of the width):
 * a field packed by attribute, an aligned(1) typedef, #pragma pack, and an array of packed records (a window's stride).  A packed struct is refused
 * earlier (fa), a naturally aligned record is not (ok). */
int *mk(void);
struct __attribute__((packed)) PA { char c; int i; };
struct PB { char c; int i __attribute__((packed)); };
typedef int __attribute__((aligned(1))) ia1;
struct PD { char c; ia1 i; };
#pragma pack(push, 1)
struct PF { char c; int i; };
struct PG { int i; char c; };
#pragma pack(pop)
struct PJ { struct PG g[2]; int k; };
struct OK { char c; int i; };
int fa(struct PA *s) { int *p = mk(); return s->i + *p; }
int fb(struct PB *s) { int *p = mk(); return s->i + *p; }
int fd(struct PD *s) { int *p = mk(); return s->i + *p; }
int ff(struct PF *s) { int *p = mk(); return s->i + *p; }
int fg(struct PG *s) { int *p = mk(); return s->i + *p; }
int fj(struct PJ *s) { int *p = mk(); return s->g[1].i + *p; }
int ok(struct OK *s) { int *p = mk(); return s->i + *p; }
/* A pointee type aligned below its width (an aligned(1) typedef, or a record packed by #pragma pack) is refused too: the object may start mid-unit of another
 * allocation's, which an index per unit cannot express.  fk: the same-width call result may be s + 2 bytes (gcc, s = (char *)buf + 2: returns 0, claim 1);
 * fl: the same with the packed record.  ok_alone: no call result, so no class, and the aligned(1) pointee is not refused; ok_int: a natural pointee. */
#pragma pack(push, 1)
struct PL { int i; };
#pragma pack(pop)
int fk(ia1 *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    int *p = mk();
    *s = 5;
    p[0] = 7;
    return (*s == 7 || *s == 5) && 1;
}
int fl(struct PL *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    int *p = mk();
    s->i = 5;
    p[0] = 7;
    return (s->i == 7 || s->i == 5) && 1;
}
int ok_alone(ia1 *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    *s = 5;
    return (*s == 5) && 1;
}
int ok_int(int *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    int *p = mk();
    *s = 5;
    p[0] = 7;
    return (*s == 7 || *s == 5) && 1;
}
