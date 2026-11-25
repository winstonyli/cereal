/* A call's result is a fresh value per call; a void call has none; a callee's ensures constrain it. */
int f(int);
void v(int);
_Bool b(int);
int same_call_twice(int x)
{
#pragma cereal ensures return == 0
    int a = f(x);
    int c = f(x);
    return a - c;
}
int one_call_twice_used(int x)
{
#pragma cereal ensures return == 0
    int a = f(x);
    return a - a;
}
void void_call(int x)
{
    v(x);
}
int bool_result(int x)
{
#pragma cereal ensures return <= 1
    return b(x);
}
