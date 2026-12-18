/* row 380 returns_twice, 353 contract after call, 375 $len(return) null */
int myj(int *e) __attribute__((returns_twice));
int usej(int *e) { return myj(e); }
int *get(int *p) {
#pragma cereal ensures return == 0 || $len(return) >= 1
    return 0; }
int late(int *p) { return need(p); }
int need(int *p);
