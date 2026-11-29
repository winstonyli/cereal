#include "h2.h"
int *getbuf2(int *c);
int l1(int *c, int n){
#pragma cereal requires $len(c) >= 1 && 0 <= n
#pragma cereal ensures return == 0
 int i, s = 0;
 for (i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && s == 0
 int *p = getbuf2(c); int *q = getbuf2(c); p[0] = 1; q[0] = 2; s += p[0] - 2; } return s; }
int l2(int *c, int n){
#pragma cereal requires $len(c) >= 1 && 0 <= n
#pragma cereal ensures return == 0
 int i, s = 0;
 for (i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && s == 0
 int *p = getbuf2(c); p[0] = 1; s += p[0] - 1; } return s; }
int l3(int *c, int n){
#pragma cereal requires $len(c) >= 1 && 0 <= n
#pragma cereal ensures return == 0
 int i, s = 0;
 for (i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && s == 0
 getbuf2(c)[0] = 1; s += getbuf2(c)[0] - 1; } return s; }
int l4(int *c, int n){
#pragma cereal requires $len(c) >= 1 && 0 <= n
#pragma cereal ensures return == 0
 int i, s = 0;
 for (i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && s == 0
 int *p = getbuf2(c); p[0] = 1; getbuf2(c); s += p[0] - 1; } return s; }
int l5(int *c, int n){
#pragma cereal requires $len(c) >= 1 && 0 <= n
#pragma cereal ensures return == 0
 int i = 0, s = 0;
 int *p = getbuf2(c);
 for (i = 0; i < n; i++) {
#pragma cereal invariant 0 <= i && s == 0
 p[0] = 1; int *q = getbuf2(c); q[0] = 2; s += 0; } return p[0] - 2 + s; }
int l6(int *c, int n){
#pragma cereal requires $len(c) >= 2 && 0 <= n
 int i = 0, s = 0;
 for (i = 0; i < n; i++) {
 int *q = getbuf2(c); s += q[i]; } return s; }
