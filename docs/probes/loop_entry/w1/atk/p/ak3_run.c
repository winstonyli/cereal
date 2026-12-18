#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
long G = 2;
static long SG = 2;
int GA[8];
struct T { int x; int y; };
struct W { long k; int v[8]; };
/* gains: store one element, read another; the address uses a global */
int h01_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; G = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[G] = 0; G = 3; }
    return r;
}
int h02_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; SG = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[SG] = 0; SG = 3; }
    return r;
}
int h03_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; GA[0] = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[GA[0]] = 0; GA[0] = 3; }
    return r;
}
int h04_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; static long sl = 2; sl = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[sl] = 0; sl = 3; }
    return r;
}
int h05_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->k = 2;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->k] = 0; w->k = 3; }
    return r;
}
int h06_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->k = 2;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->k & 7] = 0; w->k++; }
    return r;
}
int h07_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->k = 2; struct W *u = w;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->k & 7] = 0; u->k = 3; }
    return r;
}
int h08_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->k = 2; long *pk = &w->k;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[*pk & 7] = 0; *pk = 3; }
    return r;
}
int h09_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->k = 2; long *pk = &w->k;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->k & 7] = 0; *pk = 3; }
    return r;
}
int h10_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->k = 2;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->k & 7] = 0; w->v[0] = 3; w->k = w->v[0]; }
    return r;
}
int h11_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->v[0] = 2;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->v[0] & 7] = 0; }
    return r;
}
int h12_bad(struct W *w, long n)
{
    int r = 0; long i; w->v[1] = 5; w->v[3] = 5; w->v[0] = 2; w->v[2] = 3;
    for (i = 0; i < n; i++) { r += 10 / w->v[1] + 10 / w->v[3]; w->v[w->v[w->v[0] - 2] & 7] = 0; }
    return r;
}
int h13_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; a[0] = 2; a[2] = 3;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[a[a[0] - 2] & 7] = 0; }
    return r;
}
/* local declared in the body */
int d01_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; long t = 2;
    for (i = 0; i < n; i++) { long u = t; r += 10 / a[1] + 10 / a[3]; a[u] = 0; t = 3; }
    return r;
}
int d02_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; long t = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; long u = t; a[u] = 0; t = 3; }
    return r;
}
int d03_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { int b[4] = {1, 1, 1, 1}; r += 10 / a[1] + 10 / a[3] + 10 / b[i & 3]; a[2 + (b[0] - 1)] = 0; b[0] = 0; a[3 - i * 0 - 0] = 0; }
    return r;
}
int d04_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; int b[4] = {2, 1, 1, 1}; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[0]] = 0; b[0] = 3; }
    return r;
}
int d05_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; int b[4] = {2, 1, 1, 1}; a[3] = 5; int *q = b;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[0]] = 0; q[0] = 3; }
    return r;
}
int d06_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; int b[4] = {2, 1, 1, 1}; a[3] = 5; int *q = b + 1;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[1]] = 0; q[0] = 3; }
    return r;
}
int d07_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; int b[4] = {2, 2, 2, 2}; a[3] = 5; int *q = b;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[i & 3]] = 0; q[(i + 1) & 3] = 3; }
    return r;
}
int d08_bad(int *a, long n)
{
    int r = 0; long i; a[1] = 5; int b[4] = {2, 2, 2, 2}; a[3] = 5; int *q = b;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[1]] = 0; q[i & 1] = 3; }
    return r;
}
/* sizes of ops */
int e01_bad(int *a, long n, unsigned char k)
{
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[k] = 0; k = k + 1; }
    return r;
}
int e02_bad(int *a, long n, unsigned char k)
{
    int r = 0; long i; a[1] = 5; a[3] = 5; unsigned char *pk = &k;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[k] = 0; (*pk)++; }
    return r;
}
int e03_bad(int *a, long n, int k)
{
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[k] = 0; k = k ^ 1; }
    return r;
}
int e04_bad(int *a, long n, int k)
{
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[k] = 0; k = (k + 1) & 3; }
    return r;
}

int main(void){ int a[32]; const char *nm[] = {"h01_bad","h02_bad","h03_bad","h04_bad","h13_bad","d01_bad","d02_bad","d03_bad","d04_bad","d05_bad","d06_bad","d07_bad","d08_bad"};
int (*fn[])(int*,long) = {h01_bad,h02_bad,h03_bad,h04_bad,h13_bad,d01_bad,d02_bad,d03_bad,d04_bad,d05_bad,d06_bad,d07_bad,d08_bad};
for (int i = 0; i < 13; i++) { for (long n = 3; n <= 9; n += 3) { fflush(stdout); pid_t p = fork(); if (!p) { memset(a, 0, sizeof a); fn[i](a, n); _exit(0); } int st; waitpid(p, &st, 0); if (WIFSIGNALED(st)) { printf("%s n=%ld CRASH sig %d; ", nm[i], n, WTERMSIG(st)); break; } if (n == 9) printf("%s clean; ", nm[i]); } } return 0; }