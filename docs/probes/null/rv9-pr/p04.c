#include "h.h"
int f(struct N *n){
#pragma cereal requires $len(n) >= 1 && n->k == 0
#pragma cereal ensures return == 1
 two_c(ident(n), n); return n->k; }
int f2(struct N *n){
#pragma cereal requires $len(n) >= 1 && n->k == 0
#pragma cereal ensures return == 1
 two_c(n, ident(n)); return n->k; }
int f3(struct N *n){
#pragma cereal requires $len(n) >= 1 && n->k == 0
#pragma cereal ensures return == 5
 two_c(ident(n), ident(n)); return 5; }
int f4(struct N *n){
#pragma cereal requires $len(n) >= 1 && n->k == 0
#pragma cereal ensures return == 1
 struct N *a = ident(n); two_c(a, n); return n->k; }
int f5(struct N *n){
#pragma cereal requires $len(n) >= 1 && n->k == 0
#pragma cereal ensures return == 1
 struct N *a = ident(n); two_c(n, a); return a->k + 0*n->k; }
