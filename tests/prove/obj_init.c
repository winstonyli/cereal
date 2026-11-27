/* An initialiser owes its goals and its effects, referenced or not; the contents then stay free (L1). */
struct N { int *p; int d; };
struct S { int len; int cap; };
int g(int *p);
int zero_not_known(void)
{
#pragma cereal ensures return == 0
    struct S s = {0};
    return s.len;
}
int ptr_first(void)
{
    struct N n = {0};
    return n.d;
}
int unref_array(int *p)
{
#pragma cereal requires $len(p) >= 1
    int a[2] = {p[100], 0};
    return 0;
}
int unref_array_ok(int *p)
{
#pragma cereal requires $len(p) >= 1
    int a[2] = {p[0], 0};
    return 0;
}
int call_in_init(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 0
    p[0] = 0;
    int a[2] = {g(p), 0};
    return p[0];
}
int string_init(void)
{
    char b[4] = "ab";
    return b[1];
}
int call_and_read(int *p)
{
    int a[2] = {g(p), p[0]};
    return 0;
}
