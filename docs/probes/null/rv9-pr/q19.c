#include "h2.h"
struct M *getmi(int k);
int g2(int a, int b);
#pragma cereal ensures return == 1
int one(void);
int bump(struct M *m);
int f1(struct M *p){ return g2(p->k, bump(p)); }
int f2(void){ return g2(getmi(1)->k, one()); }
int f3(void){ return g2(one(), getmi(1)->k); }
int f4(void){ return g2(getmi(1)->k, getmi(2)->k); }
int f5(void){ struct M *a = getmi(1); return g2(a->k, bump(a)); }
int f6(void){ return g2(bump(getmi(1)), getmi(1)->k); }
int f7(struct M *p){
#pragma cereal requires $len(p) >= 1
 return g2(bump(p), p->k); }
void tw(struct M *a, struct M *b);
int f8(void){ tw(getmi(1), getmi(2)); return 0; }
int f9(struct M *p){
#pragma cereal requires $len(p) >= 1
 tw(getmi(1), p); return 0; }
int f10(struct M *p){
#pragma cereal requires $len(p) >= 1
 tw(p, p); return 0; }
int f11(void){ int j = 3; lbl: getmi(1)->k = 1; if (j--) goto lbl; return getmi(1)->k; }
