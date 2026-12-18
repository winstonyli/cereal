/* ensures-based probes */
int d01_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
#pragma cereal ensures return > 0
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        ;
    }
    for (j = 0; j < n; j++) ;
    return k;
}
int d01_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
#pragma cereal ensures return > 0
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        ;
    }
    for (j = 0; j < n; j++) k = k - 1;
    return k;
}
int d02_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
#pragma cereal ensures return > 0
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        ;
    }
    for (j = 0; j < n; j++) { if (c == 9) return -1; }
    return k;
}
int d03_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
#pragma cereal ensures return > 0
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        if (i == 3) { k = 0; break; }
    }
    return k;
}
/* the exit value of i is n */
int d04_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
#pragma cereal ensures return < n
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        ;
    }
    return i;
}
int d04_ok(int n)
{
#pragma cereal requires n >= 1 && n < 20
#pragma cereal ensures return == n
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        ;
    }
    return i;
}
/* nested: ensures on the value after the outer loop; the inner loop stores */
int d05_bad(int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20
#pragma cereal ensures return == 0
    int i, j, c = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c == 0 && i >= 0
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0
            c = 1;
        }
        c = 0;
        if (i == 5) { c = 1; break; }
    }
    return c;
}
int d05_ok(int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20
#pragma cereal ensures return == 0
    int i, j, c = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c == 0 && i >= 0
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0
            c = 1;
        }
        c = 0;
    }
    return c;
}
/* returns inside the inner loop with the outer cell changed */
int d06_bad(int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20
#pragma cereal ensures return == 0
    int i, j, c = 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c == 0 && i >= 0
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0
            c = 1;
            if (j == 2) return c;
        }
        c = 0;
    }
    return c;
}
/* unsigned wrap in the exit value */
int d07_bad(unsigned n)
{
#pragma cereal requires n >= 1 && n < 20
#pragma cereal ensures return == 0
    unsigned i;
    for (i = 0; i < n; i += 1) {
#pragma cereal invariant i <= n
        ;
    }
    return (int)(n - i + 1);
}
