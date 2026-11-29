struct Z { struct Z *next; };
#pragma cereal requires q != 0
int needz2(struct Z *q);
#pragma cereal ensures p != 0
int fillz(struct Z *p);
void clrz(struct Z *z);
int zlz(struct Z *z);
int zls(struct S *s);
int clr(struct S *s);
int oks(struct S *s);
#pragma cereal ensures return == x
int first(int x, int y);
#pragma cereal ensures return == y
int second(int x, int y);
