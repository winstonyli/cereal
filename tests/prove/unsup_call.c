/* Two calls in one expression are unsequenced: refused (a call is otherwise modelled by its contract). */
int f(int);
int g(int x)
{
#pragma cereal ensures return == 0
    return f(x) - f(x);
}
