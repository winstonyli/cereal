/* rows 349 350: assigned ptr param, address of scalar local */
void put(int *q);
int pinc(const char *s, int n) { int k = 0; while (n > 0 && *s) { s++; n--; k++; } return k; }
int ploc(void) { int x = 1; put(&x); return x; }
