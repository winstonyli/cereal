/* A call result over an array of int pairs: r = (int *)a makes r[3] the field a[1].j, so the claim is false (gcc -DTRUTH prints 0) and is not proved.  The scaled index puts both at one unit. */
#include <stdio.h>
struct R { int i; int j; };
#pragma cereal ensures $len(return) >= 4
int *one(void);
#ifdef TRUTH
static int *g; int *one(void) { return g; }
#endif
int fs(struct R *a) {
#pragma cereal requires $len(a) >= 2
#pragma cereal ensures return == 1
  int *r = one();
  a[1].j = 5; r[3] = 7;
  return (a[1].j == 5) && 1;
}
#ifdef TRUTH
int main(void) { static struct R buf[4]; g = (int *)buf; printf("fs %d\n", fs(buf)); return 0; }
#endif
