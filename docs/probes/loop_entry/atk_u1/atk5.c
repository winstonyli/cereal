int e01_ok(int k, int n)
{
#pragma cereal requires n >= 0 && n < 20 && k != 0
    int s = 0, i = 0, j;
top:
#pragma cereal invariant k != 0 && i >= 0
    if (i >= n) goto out;
    i++;
    goto top;
out:
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
int e01_bad(int k, int n, int c)
{
#pragma cereal requires n >= 0 && n < 20 && k != 0
    int s = 0, i = 0, j;
top:
#pragma cereal invariant k != 0 && i >= 0
    if (i >= n) goto out;
    if (c == i) { k = 0; goto out; }
    i++;
    goto top;
out:
    for (j = 0; j < n; j++) s += 10 / k;
    return s;
}
/* two gotos-loops sharing an exit label, the second loop's invariant allows zero */
int e02_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k >= 0 && k < 100
    int s = 0, i = 0, j = 0, l;
    if (c) goto B;
A:
#pragma cereal invariant k > 0 && i >= 0
    if (i >= n) goto out;
    i++;
    goto A;
B:
#pragma cereal invariant k >= 0 && j >= 0
    if (j >= n) goto out;
    j++;
    goto B;
out:
    for (l = 0; l < n; l++) s += 10 / k;
    return s;
}
/* goto-loop inside a for loop, invariant of the inner mentions the outer cell, the outer body resets it after the inner exit */
int e03_bad(int n)
{
#pragma cereal requires n >= 1 && n < 20
    int s = 0, i, j, c = 1;
    for (i = 0; i < n; i++) {
#pragma cereal invariant c == 1 && i >= 0
        j = 0;
inner:
#pragma cereal invariant c == 1 && j >= 0
        if (j >= n) goto done;
        j++;
        goto inner;
done:
        s += 10 / (c - 1 + (j == 3 ? 0 : 1)) ;
        c = 1;
    }
    return s;
}
/* loop inside a goto loop: the goto edge re-enters loop 1 with k changed */
int e04_bad(int k, int n, int c)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, again = 0;
top:
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    s += 10 / k;
    k = k - 1;
    if (!again && c) { again = 1; goto top; }
    return s;
}
/* same with the entry goal failing the second time: this is the legit not proved */
int e05_bad(int k, int n)
{
#pragma cereal requires n >= 1 && n < 20 && k > 0 && k < 100
    int s = 0, i, again = 0;
top:
    for (i = 0; i < n; i++) {
#pragma cereal invariant k > 0 && i >= 0
        s += 1;
    }
    s += 10 / k;
    k = 0;
    if (!again) { again = 1; goto top; }
    return s;
}
