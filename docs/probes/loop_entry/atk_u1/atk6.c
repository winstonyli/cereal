/* nested do-whiles sharing one head block */
int f01_bad(int k, int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20 && k > 0 && k < 100
    int s = 0, i = 0, j, l;
    do {
#pragma cereal invariant k > 0 && i >= 0
        j = 0;
        do {
#pragma cereal invariant j >= 0 && k > 0
            j++;
            if (j == 3) { k = 0; break; }
        } while (j < m);
        i++;
        k = 1;
    } while (i < n);
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
int f02_bad(int k, int n, int m)
{
#pragma cereal requires n >= 1 && n < 20 && m >= 1 && m < 20 && k > 0 && k < 100
    int s = 0, i = 0, j = 0, l;
    do {
#pragma cereal invariant k > 0
        do {
#pragma cereal invariant j >= 0 && j <= m + 5
            j++;
            s += 1;
        } while (j < m);
        i++;
    } while (i < n);
    k = k - j;
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* same with while(1) and breaks */
int f03_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0, l;
    for (;;) {
#pragma cereal invariant k > 0 && i >= 0
        for (;;) {
#pragma cereal invariant k > 0
            i++;
            if (i > 3) { k = 0; break; }
        }
        if (i >= n) break;
        k = 1;
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
int f03_ok(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i = 0, l;
    for (;;) {
#pragma cereal invariant k > 0 && i >= 0
        for (;;) {
#pragma cereal invariant k > 0
            i++;
            if (i > 3) break;
        }
        if (i >= n) break;
    }
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
