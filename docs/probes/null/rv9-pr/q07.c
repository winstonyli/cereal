#include "h2.h"
int f(void){ return ((int *)gen())[0] + ((int*)gen())[1]; }
int f2(void){ int a = ((int *)gen())[0]; return a + ((struct M*)gen())->j; }
int f3(void){
#pragma cereal ensures return == 1
 ((int *)gen())[0] = 1; return ((int *)gen())[0]; }
int f4(void){ void *v = gen(); return ((int*)v)[0]; }
int f5(void){ void *v = gen(); return ((struct M*)v)->j + ((int*)v)[0]; }
int f6(void){ char *c = (char *)gen(); return c[0]; }
int f7(void){ int *c = (int *)(char *)gen(); return c[0]; }
int f8(void){ return ((int *)(char *)gen())[0]; }
int f9(void){ return ((char *)(int *)gen())[0]; }
int f10(void){ return *(int *)(void *)(char *)gen(); }
int f11(void){ struct M *m = gen(); return m->j; }
int f12(void){ struct M *m = malloc(sizeof *m); m->k = 1; return m->k; }
int f13(void){
#pragma cereal ensures return == 1
 struct M *m = malloc(sizeof *m); m->k = 1; return m->k; }
int f14(void){
#pragma cereal ensures return == 1
 int *m = malloc(8); int *n = malloc(8); m[0] = 1; n[0] = 2; return m[0]; }
int f15(void){ free(getbuf()); return 0; }
int f16(void){ memcpy(getbuf(), getbuf(), 4); return 0; }
