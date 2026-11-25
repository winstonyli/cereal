/* A noreturn callee ends its path, also when the attribute is on the prototype only. */
void die(void) __attribute__((noreturn));
_Noreturn void die2(void);
void die3(void);
void die3(void) __attribute__((noreturn));
int f(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    die();
    return 0;
}
int g(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    die2();
    return 0;
}
int h(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    die3();
    return 0;
}
void ret(void);
int not_noreturn(int x)
{
#pragma cereal ensures return == 1
    if (x) return 1;
    ret();
    return 0;
}
