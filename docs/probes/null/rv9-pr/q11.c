#include "h2.h"
#pragma cereal ensures return->k == 5
struct M *gm5(void);
#pragma cereal ensures $len(return) >= 1
struct M *gml(void);
#pragma cereal ensures $len(return) >= 4 && $len(return) <= 4
int *gl4(void);
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures $len(return) == $len(a)
int *same_len(int *a);
int f(void){
#pragma cereal ensures return == 5
 return gm5()->k; }
int g(void){
#pragma cereal ensures return == 5
 struct M *a = gm5(); struct M *b = gm5(); b->k = 6; return a->k; }
int h(void){ return gml()->k; }
int h2(void){ return gl4()[3]; }
int h3(void){ return gl4()[4]; }
int h4(int *p){
#pragma cereal requires $len(p) >= 2
 return same_len(p)[1]; }
int h5(int *p){
#pragma cereal requires $len(p) >= 2
 return same_len(p)[2]; }
int h6(void){ int *p = gl4(); int *q = gl4(); return p[3] + q[3]; }
int h7(void){ int *p = gl4(); return p[3]; }
