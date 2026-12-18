/* rows 331 391: local objects */
struct V { int len; int cap; };
void nop(void);
int z0(int *b) {
#pragma cereal requires $len(b) >= 1
    struct V v = {0}; return b[v.len]; }
int z1(int *b) {
#pragma cereal requires $len(b) >= 1
    struct V v; v.len = 0; nop(); return b[v.len]; }
