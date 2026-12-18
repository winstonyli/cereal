/* u2x_inv: loop invariants over array elements with frame stores */
int iv1_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10 && k >= 0 && k < 4
    long i = 0; int r = 0;
    a[1] = 5;
    while (i < n) {
#pragma cereal invariant a[1] != 0 && i >= 0
        r += 10 / a[1];
        a[k] = 0;
        i++;
    }
    return r;
}
int iv2_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10 && k == 2
    long i = 0; int r = 0;
    a[1] = 5;
    while (i < n) {
#pragma cereal invariant a[1] != 0 && i >= 0
        r += 10 / a[1];
        a[k] = 0;
        i++;
    }
    return r;
}
/* the invariant claims a[2] != 0 but the loop stores 0 there */
int iv3_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10
    long i = 0; int r = 0;
    a[1] = 5; a[2] = 5;
    while (i < n) {
#pragma cereal invariant a[2] != 0 && i >= 0
        r += 10 / a[2];
        a[2] = 0;
        i++;
    }
    return r;
}
/* an invariant that holds only if the frame is kept: a[1] == a[3] with stores to a[2] */
int iv4_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10
    long i = 0; int r = 0;
    a[1] = 5; a[3] = 5;
    while (i < n) {
#pragma cereal invariant a[1] == a[3] && a[1] != 0 && i >= 0
        r += 10 / a[3];
        a[2] = a[1];
        i++;
    }
    return r;
}
/* the invariant mentions the stored cell through a symmetric update that breaks equality in the middle */
int iv5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10
    long i = 0; int r = 0;
    a[1] = 5; a[3] = 5;
    while (i < n) {
#pragma cereal invariant a[1] == a[3] && a[1] != 0 && i >= 0
        r += 10 / a[3];
        a[1] = 0;
        i++;
    }
    return r;
}
/* nested: outer invariant over a[1], the inner loop stores a[k] */
int iv6_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10 && k >= 0 && k < 4
    long i = 0, j; int r = 0;
    a[1] = 5;
    while (i < n) {
#pragma cereal invariant a[1] != 0 && i >= 0
        for (j = 0; j < 2; j++) { r += 10 / a[1]; a[k] = 0; }
        i++;
    }
    return r;
}
int iv7_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10 && k >= 0 && k < 4
    long i = 0, j; int r = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 2; j++) {
#pragma cereal invariant a[1] != 0 && j >= 0
            r += 10 / a[1];
            a[k] = 0;
        }
    }
    return r;
}
int iv8_ok(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 8 && n >= 0 && n < 10 && k == 4
    long i = 0, j; int r = 0;
    a[1] = 5;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 2; j++) {
#pragma cereal invariant a[1] != 0 && j >= 0
            r += 10 / a[1];
            a[k] = 0;
        }
    }
    return r;
}
