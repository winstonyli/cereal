#include "h2.h"
int f(int *a, int n){
#pragma cereal requires $len(a) >= 2 && 0 <= n
#pragma cereal ensures return >= 0
 int s = 0; int i;
#pragma cereal invariant 0 <= i && 0 <= s
 for (i = 0; i < n; i++) { int *p = getbuf(); s += (p[0] > 0 ? 0 : 0); } return s; }
int g(int n){
#pragma cereal requires 0 <= n
#pragma cereal ensures return == 0
 int s = 0; int i;
#pragma cereal invariant s == 0 && 0 <= i
 for (i = 0; i < n; i++) { getbuf()[0] = 3; s = getbuf()[0] - 3; } return s; }
int h(int n){
#pragma cereal requires 1 <= n
#pragma cereal ensures return == 3
 int s = 0; int i;
#pragma cereal invariant 0 <= i
 for (i = 0; i < n; i++) { getbuf()[0] = 3; } return 3; }
