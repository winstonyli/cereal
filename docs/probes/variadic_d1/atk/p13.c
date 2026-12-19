__int128 v128(const char *f, ...);
unsigned __int128 vu128(const char *f, ...);
_Complex int vci(const char *f, ...);
float vf(const char *f, ...);
long double vld(const char *f, ...);
int z1_bad(void) { return 10 / (int)(v128("x") + 1); }
int z2_bad(void) { return 10 / (int)(vu128("x") + 1); }
int z3_bad(void) { return 10 / (int)(v128("x") >> 100); }
int z4_bad(void) { return 10 / (int)__imag__ vci("x"); }
int z5_bad(void) { return 10 / (int)vf("x"); }
int z6_bad(void) { return 10 / (int)vld("x"); }
