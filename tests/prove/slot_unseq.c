/* Accesses of two fixed arrays at one index are two slots: a[0] read and b[0] written in one expression do not conflict, though a call result of the same width makes their arrays one class. */
#pragma cereal ensures $len(return) >= 4
int *mk(void);
int us(int *a, int *b) {
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
#pragma cereal ensures return == 1
  int *r = mk();
  r[0] = 0;
  return (a[0] + (b[0] = 1)) * 0 + 1;
}
