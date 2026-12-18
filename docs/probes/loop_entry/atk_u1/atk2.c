void ext(int *q);
void ext1(int v);
struct T { int x; int y; };
int g;
long gl;

/* b01: a store through a pointer into the array, element 0 reached by negative index */
int b01_bad(int *a, const int *b, unsigned long n)
{
#pragma cereal requires n >= 1 && n < 20 && $len(a) >= 2 && $len(b) >= 2 && a[0:1] == b[0:1]
#pragma cereal ensures a[0:1] == b[0:1]
    unsigned long i, j;
    int s = 0;
    int *q = a + 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && a[0:1] == b[0:1]
        a[0] = b[0];
    }
    for (j = 0; j < n; j++) q[-1] = b[0] + 1;
    return s;
}
/* b02: struct field via pointer parameter */
int b02_bad(struct T *t, int n)
{
#pragma cereal requires n >= 1 && n < 20 && t->x != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant t->x != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) t->x = t->y;
    return s + 10 / t->x;
}
int b02_ok(struct T *t, int n)
{
#pragma cereal requires n >= 1 && n < 20 && t->x != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant t->x != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) t->y = j;
    return s + 10 / t->x;
}
/* b03: global */
int b03_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20 && g != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant g != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) ext1(j);
    return s + 10 / g;
}
int b03b_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20 && g != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant g != 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) g = 0;
    return s + 10 / g;
}
/* b04: loop 2 conditionally stores the field through the same pointer on one arm of an if, loop 3 divides */
int b04_bad(struct T *t, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && t->x != 0
    int s = 0, i, j, l;
    for (i = 0; i < n; i++) {
#pragma cereal invariant t->x != 0 && i >= 0
        s += 1;
    }
    if (c) {
        for (j = 0; j < n; j++) t->x = 0;
    }
    for (l = 0; l < n; l++) s += 10 / t->x;
    return s;
}
/* b05: copy of the invariant's cell into another struct field and a later store through the copy source */
int b05_bad(struct T *t, int n)
{
#pragma cereal requires n >= 1 && n < 20 && t->x > 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant t->x > 0 && i >= 0
        s += 1;
    }
    t->x = t->x - 1;
    for (j = 0; j < n; j++) s += 1;
    return s + 10 / t->x;
}
/* b06: the loop 2 stores an unsigned long cell, the invariant over a long global */
int b06_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20 && gl > 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant gl > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) gl = gl - 1;
    return s + (int)(10 / gl);
}
/* b07: nested: inner loop is conditional on the outer counter, stores a field */
int b07_bad(struct T *t, int n)
{
#pragma cereal requires n >= 2 && n < 20 && t->x != 0
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        for (j = 0; j < n; j++) {
#pragma cereal invariant j >= 0 && t->x != 0 || i == 1
            if (i == 1) t->x = 0;
            s += 1;
        }
    }
    return s + 10 / t->x;
}
