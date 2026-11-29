#include "h2.h"
struct R *rec(struct R *n){
#pragma cereal requires $len(n) >= 1
 return rec(n->nx); }
int r2(struct R *n){
#pragma cereal requires $len(n) >= 1
 return getr()->k + n->k; }
int r3(struct R *n, int i){
#pragma cereal requires $len(n) >= 1
 switch (getbuf()[0]) { case 1: return 1; default: return 2; } }
int r4(struct R *n, int i){
 while (getbuf()[0] < i) { i--; } return i; }
int r5(struct R *n, int i){
 do { i--; } while (getbuf()[0] < i); return i; }
int r6(struct R *n, int i){
 for (; getbuf()[i] < 3; i++) { } return i; }
int r7(void){ return (*getbuf)()[0]; }
int r8(void){ return (&getbuf)()[0]; }
int r9(void){ int *(*fp)(void) = getbuf; return fp()[0]; }
int r10(void){ return sizeof(getbuf()[0]); }
int r11(void){ return sizeof(*getbuf()); }
#define L getbuf()[0] + 0
int r12(void){ int a = L; int b = L; return a + b; }
int r13(int n){ int s = 0; while (n-- > 0) s += getbuf()[0]; return s; }
