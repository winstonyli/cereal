#include "h2.h"
int f(int n){ int s = 0, i; for (i = 0; i < n; i++) { int *p = identi(&s); s += p[0]; } return s; }
int g(int *a, int n){
#pragma cereal requires 0 <= n && $len(a) >= n
 int s = 0, i; for (i = 0; i < n; i++) { int *p = identi(a + i); p[0] = 1; a[i] = 2; } return a[0]; }
int h(int *a, int n){
#pragma cereal requires 1 <= n && $len(a) >= n
#pragma cereal ensures return == 1
 int i; for (i = 0; i < n; i++) { int *p = identi(a + i); p[0] = 1; a[i] = 2; } return 1; }
int k(int *a, int n){
#pragma cereal requires 1 <= n && $len(a) >= n
#pragma cereal ensures return == 1
 int *p = identi(a); a[0] = 2; p[0] = 1; return a[0]; }
