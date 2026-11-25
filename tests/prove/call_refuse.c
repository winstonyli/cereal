int noproto();
int vari(int, ...);
int *ptr(int);
float flt(int);
struct R { int a; };
struct R rec(int);
int no_proto(int x) { return noproto(x); }
int variadic(int x) { return vari(x); }
int ptr_result(int x) { return *ptr(x); }
int flt_result(int x) { return (int)flt(x); }
