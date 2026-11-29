#include "h2.h"
int *geti(int k);
int a1(int a){ int *b = geti(0); if (a) b[0] = 1; return b[0]; }
int a2(int n){
#pragma cereal requires 0 <= n
 int *b = geti(0); int i; for (i = 0; i < n; i++) { b[0] = 1; } return b[0]; }
int a3(int a){ int *b = geti(0); if (a) { b[3] = 1; } else { b[0] = 2; } return b[3]; }
int a4(int a){ int *b = geti(0); if (a) { b[0] = 1; } return b[0] + b[0]; }
int a5(int a){ int *b = geti(0); if (a > 0) { b[a] = 1; } return b[a]; }
int a6(int a){ int *b = geti(0); if (a > 0) { b[a] = 1; } return b[a - 1]; }
int a7(int a){ int *b = geti(0); int i; for (i = 0; i < a; i++) { b[i] = 1; } return b[0]; }
