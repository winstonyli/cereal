#pragma cereal ensures $len(return) >= 4
int *one(void);
int big(int *p0, int *p1, int *p2, int *p3, int *p4, int *p5, int *p6, int *p7) {
#pragma cereal requires $len(p0) >= 4 && $len(p1) >= 4 && $len(p2) >= 4 && $len(p3) >= 4 && $len(p4) >= 4 && $len(p5) >= 4 && $len(p6) >= 4 && $len(p7) >= 4
#pragma cereal ensures return == 1
 int *r0 = one(); p0[1] = 1; p1[1] = 2; p2[1] = 3; p3[1] = 4; p4[1] = 5; p5[1] = 6; p6[1] = 7; p7[1] = 8;  return (p0[1] == 1 && p7[1] == 8) && 1; }
