#include "h2.h"
int r4(int *c, int i){ int j = i;
 while (getbuf()[0] < j) { j--; } return j; }
int r5(int i){ int j = i; do { j--; } while (getbuf()[0] < j); return j; }
int r6(int i){ int j = i; for (; getbuf()[j] < 3; j++) { } return j; }
int r13(int n){ int s = 0; int j = n; while (j-- > 0) s += getbuf()[0]; return s; }
int r14(int n){
#pragma cereal requires 0 <= n
 int s = 0, j; for (j = 0; j < n; j++) { s += getbuf()[j]; getbuf()[j] = 0; } return s; }
int r15(int n){
#pragma cereal requires 0 <= n
#pragma cereal ensures return == 0
 int s = 0, j; for (j = 0; j < n; j++) { getbuf()[j] = 0; } return s; }
int r16(int n){
#pragma cereal requires 1 <= n
#pragma cereal ensures return == 0
 int j; for (j = 0; j < n; j++) { getbuf()[0] = 0; } return getbuf()[0]; }
int r17(struct M *m, int n){
#pragma cereal requires 1 <= n && $len(m) >= 1
#pragma cereal ensures return == 0
 int j; for (j = 0; j < n; j++) { getm()->k = 0; } return 0; }
