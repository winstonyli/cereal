#pragma cereal requires n > 0
#pragma cereal ensures return == n
int f(int n);
int f(int) { return -1; }
