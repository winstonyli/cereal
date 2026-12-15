/* A callee returns p - 1 (the base is below the fixed slot's start, mod 2^64): r[1] is p[0], so the claim is false (gcc -DTRUTH prints 0) and is not proved.  The old model proved it. */
#include <stdio.h>
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures $len(return) >= 2
int *back1(int *p);
#ifdef TRUTH
int *back1(int *p) { return p - 1; }
#endif
int fb(int *p) {
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
  int *r = back1(p);
  p[0] = 5; r[1] = 7;
  return (p[0] == 5) && 1;
}
#ifdef TRUTH
int main(void) { static int buf[4]; printf("fb %d\n", fb(buf + 1)); return 0; }
#endif
