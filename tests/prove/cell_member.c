/* A pointer cell is keyed by a record and the offset in it, not by an object, when a free object may hold that record: a free
 * struct R may be the member r of a struct Q (win), and a free struct Q may hold a parameter's struct R (winrev), so a store through
 * one makes a load through the other stale.  Without such a free object the cells stay per object (two), and a free object of a record
 * that holds no struct R shares nothing (unrel).  The record that names a cell is the innermost one that is some object's own: k->e (a
 * struct E) cannot lie in or around *k, so its struct V member is not k's (sib), until a struct V object exists that may be either (sibv). */
struct R { int *ptr; };
struct Q { int k; struct R r; };
struct U { int v; int *w; };
#pragma cereal ensures $len(return) >= 1
struct R *get(void);
#pragma cereal ensures $len(return) >= 1
struct Q *getq(void);
#pragma cereal ensures $len(return) >= 1
struct U *getu(void);
int win(struct Q *q, int *p2)
{
#pragma cereal requires $len(p2) >= 1
#pragma cereal ensures return == 1
    struct R *rp = get();
    int *a = rp->ptr;
    q->r.ptr = p2;
    int *b = rp->ptr;
    if (a == b) return 1;
    return 0;
}
int winrev(struct R *rr, int *p2)
{
#pragma cereal requires $len(p2) >= 1
#pragma cereal ensures return == 1
    struct Q *qp = getq();
    int *a = qp->r.ptr;
    rr->ptr = p2;
    int *b = qp->r.ptr;
    if (a == b) return 1;
    return 0;
}
int two(struct Q *q1, struct Q *q2, int *p2)
{
#pragma cereal requires $len(p2) >= 1
#pragma cereal ensures return == 1
    int *a = q2->r.ptr;
    q1->r.ptr = p2;
    int *b = q2->r.ptr;
    if (a == b) return 1;
    return 0;
}
int unrel(struct Q *q1, struct Q *q2, int *p2)
{
#pragma cereal requires $len(p2) >= 1
#pragma cereal ensures return == 1
    struct U *u = getu();
    int *a = q2->r.ptr;
    q1->r.ptr = p2;
    u->v = 1;
    int *b = q2->r.ptr;
    if (a == b) return 1;
    return 0;
}
struct V { int *data; };
struct E { struct V kids; };
struct K { struct E *e; struct V req; };
int sib(struct K *k, int *p2)
{
#pragma cereal requires $len(p2) >= 1 && $len(k->e) >= 1
#pragma cereal ensures return == 1
    int *a = k->req.data;
    k->e->kids.data = p2;
    int *b = k->req.data;
    if (a == b) return 1;
    return 0;
}
#pragma cereal ensures $len(return) >= 1
struct V *getv(void);
int sibv(struct K *k, int *p2)
{
#pragma cereal requires $len(p2) >= 1 && $len(k->e) >= 1
#pragma cereal ensures return == 1
    struct V *v = getv();
    int *a = k->req.data;
    v->data = p2;
    int *b = k->req.data;
    if (a == b) return 1;
    return 0;
}
struct QA { int k; struct { struct R r; int z; }; };
int anon(struct QA *q, int *p2)         /* the member lies in an unnamed struct: the walk goes through it */
{
#pragma cereal requires $len(p2) >= 1
#pragma cereal ensures return == 1
    struct R *rp = get();
    int *a = rp->ptr;
    q->r.ptr = p2;
    int *b = rp->ptr;
    if (a == b) return 1;
    return 0;
}
