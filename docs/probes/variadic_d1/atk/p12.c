typedef long jb_t[8];
int mysetjmp(jb_t);
int swapcontext(jb_t, jb_t);
void helper(jb_t);
int f06_proto_bad(jb_t env)
{
    int x = 5;
    if (mysetjmp(env) == 0) { x = 0; helper(env); return 0; }
    return 10 / x;
}
int f07_proto_bad(jb_t env)
{
    int x = 5;
    if (swapcontext(env, env) == 0) { x = 0; helper(env); return 0; }
    return 10 / x;
}
int f09_proto_setjmp_bad(jb_t env);
int setjmp(jb_t);
int f10_proto_setjmp_bad(jb_t env)
{
    int x = 5;
    if (setjmp(env) == 0) { x = 0; helper(env); return 0; }
    return 10 / x;
}
