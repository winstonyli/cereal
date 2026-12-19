/* p1: variadic callees writing memory the caller then reads */
int printf(const char *fmt, ...);
int vp(const char *fmt, ...);
int vq();
int g();
struct S { int a[4]; int n; int *p; struct S *next; };
int gv;
int ga[4];
static int sg;
int *gp;
int **gpp;
struct S *gs;

/* 1 address-taken local scalar passed: callee may write it */
int a01_addr_local_bad(void)
{
    int x = 5;
    vp("%n", &x);
    return 10 / x;
}
/* 2 address escaped to a global earlier, then an unrelated call */
int a02_escaped_bad(void)
{
    int x = 5;
    gp = &x;
    vq();
    return 10 / x;
}
/* 3 escaped through a struct param field */
int a03_escaped_field_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1
    int x = 5;
    s->p = &x;
    printf("hi");
    return 10 / x;
}
/* 4 global scalar */
int a04_global_bad(void)
{
    gv = 5;
    vq();
    return 10 / gv;
}
/* 5 global array element */
int a05_global_arr_bad(void)
{
    ga[1] = 5;
    printf("x");
    return 10 / ga[1];
}
/* 6 static global */
int a06_static_bad(void)
{
    sg = 5;
    vp("x");
    return 10 / sg;
}
/* 7 static local escaped */
int a07_static_local_bad(void)
{
    static int c = 5;
    gp = &c;
    vq();
    return 10 / c;
}
/* 8 pointer through a pointer variable */
int a08_ptr_alias_bad(void)
{
    int x = 5;
    int *q = &x;
    vp("%p", (void *)q);
    return 10 / x;
}
/* 9 byte-wise write through a char pointer */
int a09_char_cast_bad(void)
{
    int x = 5;
    vp("%c", (char *)&x);
    return 10 / x;
}
/* 10 index set by callee */
int a10_index_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int i = 0;
    vp("%n", &i);
    return a[i];
}
/* 11 loop counter set by callee */
int a11_loop_index_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    int i = 0, r = 0;
    while (i < 4) {
        r += a[i];
        vp("%n", &i);
        i++;
    }
    return r;
}
/* 12 pointer var set by callee through pointer-to-pointer */
int a12_ptrptr_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *q = a;
    vp("%p", (void *)&q);
    return *q;
}
/* 13 struct local, whole address */
int a13_struct_local_bad(void)
{
    struct S l;
    l.n = 3;
    vp("%p", (void *)&l);
    return 10 / l.n;
}
/* 14 struct local, field address */
int a14_struct_field_bad(void)
{
    struct S l;
    l.n = 3;
    vp("%n", &l.n);
    return 10 / l.n;
}
/* 15 local array element address, read of neighbour */
int a15_arr_neighbour_bad(void)
{
    int b[4];
    b[0] = 5;
    vp("%p", (void *)&b[1]);
    return 10 / b[0];
}
/* 16 pointer arithmetic arg a+1, read a[0] */
int a16_ptr_arith_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    a[0] = 5;
    vp("%p", (void *)(a + 1));
    return 10 / a[0];
}
/* 17 pointer inside a struct: s->p points to data, struct passed */
int a17_inner_ptr_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 1
    s->p[0] = 3;
    vp("%p", (void *)s);
    return 10 / s->p[0];
}
/* 18 inner pointer data, struct not passed but the callee reaches via global */
int a18_inner_ptr_global_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 1
    s->p[0] = 3;
    gs = s;
    vq();
    return 10 / s->p[0];
}
/* 19 the next-struct pointer: callee writes through s->next */
int a19_next_bad(struct S *s)
{
#pragma cereal requires $len(s) >= 1 && $len(s->next) >= 1
    s->next->n = 3;
    vp("%p", (void *)s);
    return 10 / s->next->n;
}
/* 20 pointer param via a copy in a local, passed */
int a20_copy_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *b = a;
    a[0] = 5;
    vp("%p", (void *)b);
    return 10 / a[0];
}
/* 21 callee through the first of two params, read the second (distinct assumed): ok */
int a21_distinct_ok(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
    b[0] = 5;
    vp("%p", (void *)a);
    return 10 / b[0];
}
/* 22 conditional call, read afterwards */
int a22_cond_call_bad(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    if (c)
        vp("%p", (void *)a);
    return 10 / a[0];
}
/* 23 call inside a condition */
int a23_in_cond_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    if (vp("%p", (void *)a) > 0)
        return 0;
    return 10 / a[0];
}
/* 24 call in a short-circuit rhs */
int a24_shortcirc_bad(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    int r = c && vp("%p", (void *)a);
    return r + 10 / a[0];
}
/* 25 call in ternary */
int a25_ternary_bad(int *a, int c)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    int r = c ? vp("%p", (void *)a) : 0;
    return r + 10 / a[0];
}
/* 26 call in while condition */
int a26_while_cond_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int n = 0;
    a[0] = 5;
    while (vp("%p", (void *)a) && n < 3)
        n++;
    return 10 / a[0];
}
/* 27 call in for increment */
int a27_for_incr_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    int i;
    a[0] = 5;
    for (i = 0; i < 3; vp("%p", (void *)a))
        i++;
    return 10 / a[0];
}
/* 28 nested variadic */
int a28_nested_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    printf("%d", vp("%p", (void *)a));
    return 10 / a[0];
}
/* 29 nested: inner call's result used as the index */
int a29_nested_index_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    return a[vp("%d", 1)];
}
/* 30 nested with a pointer-result inner */
char *fmt(const char *f, ...);
int a30_nested_ptr_bad(int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 5;
    printf("%s", fmt("%p", (void *)a));
    return 10 / a[0];
}
