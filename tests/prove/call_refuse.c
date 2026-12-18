/* Calls at the edge of the subset: no prototype and variadic calls are translated (variadic.c), a pointer result has unknown length, a floating result is refused. */
int noproto();
int vari(int, ...);
int *ptr(int);
float flt(int);
struct R { int a; };
struct R rec(int);
int no_proto_call(int x) { return noproto(x); }
int variadic_call(int x) { return vari(x); }
int ptr_result(int x) { return *ptr(x); }
int flt_result(int x) { return (int)flt(x); }
