/* An initialiser owes its goals whether or not the local is read (an unreferenced local has no slot, and its initialiser was skipped). */
int unref_oob(int *p)
{
#pragma cereal requires $len(p) >= 1
    int x = p[100];
    return 0;
}
int unref_div(int k)
{
    int y = 10 / k;
    return 0;
}
int unref_ok(int *p)
{
#pragma cereal requires $len(p) >= 1
    int x = p[0];
    return 0;
}
