/* A callee defined after its caller has no contract at the call: not applied, and the report says so. */
int callee(int x);
int caller(int x)
{
#pragma cereal ensures return == 0
    return callee(x);
}
int callee(int x)
{
#pragma cereal requires x > 0
#pragma cereal ensures return == 0
    return 0;
}
