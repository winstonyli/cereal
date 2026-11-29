#include "h2.h"
struct I { int x; int y; };
struct A { int n; int arr[4]; struct I in; struct I ins[2]; int *heap; };
struct A *geta(void);
struct A *getai(int i);
int a1(void){ return geta()->arr[1]; }
int a2(void){ return geta()->in.y; }
int a3(void){ return geta()->ins[1].y; }
int a4(int i){
#pragma cereal requires 0 <= i && i < 4
 return geta()->arr[i]; }
int a5(void){ int *p = geta()->arr; return 0; }
int a6(void){ return (geta()->arr)[3]; }
int a7(void){ return geta()->heap[0]; }
int a8(int i){
#pragma cereal requires 0 <= i && i < 2
 return getai(i)->ins[i].x; }
int a9(void){ geta()->arr[0] = 1; return 0; }
int a10(void){ return &geta()->arr[2] != 0; }
int a11(void){ return *(geta()->arr + 2); }
int a12(void){ return (&geta()->in)->y; }
int a13(void){ struct I *q = &geta()->in; return q->y; }
int a14(void){ struct I *q = geta()->ins; return q[1].y; }
