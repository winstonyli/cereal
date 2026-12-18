void ext(int *q);

int c01_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { if (c == 3) { k = 0; break; } }
    return s + 10 / k;
}

int c02_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; (j < n) && (k = 0, 1); j++) s += 1;
    return s + 10 / k;
}

int c03_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { if (c == 3) break; } if (j < n) k = 0;
    return s + 10 / k;
}

int c04_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    j = 0; while (j < n) { j++; s += (k = 0) + 1; }
    return s + 10 / k;
}

int c05_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) k <<= 1;
    return s + 10 / k;
}

int c06_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) k -= k;
    return s + 10 / k;
}

int c07_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { k = c ? 0 : k; }
    return s + 10 / k;
}

int c08_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { if (j == 7) goto done; } goto fin; done: k = 0; fin: ;
    return s + 10 / k;
}

int c09_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { s += 1; if (s > 5) { k = 0; return s; } }
    return s + 10 / k;
}

int c10_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    do { k = 0; } while (0);
    return s + 10 / k;
}

int c11_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { int t = k; k = 0; k = t; if (c == 5) k = 0; }
    return s + 10 / k;
}

int c12_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { k = k * 0 + (c == 2 ? 0 : 1); }
    return s + 10 / k;
}

int c13_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { if (c == 4) { for (;;) { k = 0; break; } } }
    return s + 10 / k;
}

int c14_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { switch (c) { case 1: k = 0; break; default: break; } }
    return s + 10 / k;
}

int c15_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { k = (short)(k + 65536 - k); }
    return s + 10 / k;
}

int c16_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    for (j = 0; j < n; j++) { k = k >> 8; }
    return s + 10 / k;
}
