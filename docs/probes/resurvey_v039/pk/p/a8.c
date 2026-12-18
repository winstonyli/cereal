/* spec rows: bitwise/shift/div/?:/old */
int sb(int x) {
#pragma cereal requires (x & 7) <= 7
    return 0; }
int ss(unsigned x) {
#pragma cereal requires (x << 1) >= 0
    return 0; }
int sd(unsigned x) {
#pragma cereal requires x / 2 <= x
    return 0; }
int sq(int x) {
#pragma cereal requires (x > 0 ? x : 1) > 0
    return 0; }
int so(int n) {
#pragma cereal ensures return == n
    n++; return n; }
