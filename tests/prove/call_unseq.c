/* Operands of one operation with a call in one and an effect in another translate: a sibling a call may write is poisoned (x1 T2). */
int f(int);
int g(int);
int h(int, int);
struct S { int x; };
int two_calls(int a, int b) { return f(a) + g(b); }
int call_and_field(struct S *p) { return p->x + f(p->x); }
int nested(int x, int y) { return h(f(x), g(y)); }
int store_index(int *a) {
#pragma cereal requires $len(a) >= 1
    a[a[0]] = f(a[0]);
    return 0;
}
int local_fine(int x) { int y = x; return y + f(x); }
int one_effect_alone(int x) { return h(f(x), x); }
