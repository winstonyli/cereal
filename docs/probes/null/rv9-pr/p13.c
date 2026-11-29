#include "h.h"
int f(void){ int *p = getself(p); return *p; }
int g(void){ int *p = getself(p); return 0; }
int h(int n){ int *p = getself(p+n); return 0; }
int h2(void){
#pragma cereal ensures return == 1
 int *p = identi(p) ; p[0]=1; return p[0]; }
int h3(void){
#pragma cereal ensures return == 1
 int x; int *p = identi(&x); *p = 1; x = 2; return *p; }
int h4(void){
#pragma cereal ensures return == 2
 int x = 0; int *p = identi(&x); *p = 1; x = 2; return *p; }
int h5(void){
#pragma cereal ensures return == 1
 int x = 0; int *p = identi(&x); *p = 1; x = 2; return x; }
