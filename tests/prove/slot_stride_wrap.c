/* Two elements of one array of int pairs (two units each) stay two indices: a[i].i and a[j].i, i != j, meet only if i * 2 wraps to j * 2 mod 2^64, which needs the length above 2^63.
 * The class assumes that an object's length times its element size in units is below 2^64 (class_fit, banner b2: an object fits the address space), so this is proved. */
struct R { int i; int j; };
#pragma cereal ensures $len(return) >= 1
int *one(void);
int f(struct R *a, unsigned long i, unsigned long j) {
#pragma cereal requires i < $len(a) && j < $len(a) && i != j
#pragma cereal ensures return == 1
 int *r = one(); r[0] = 0; a[i].i = 1; a[j].i = 2; return a[i].i; }
