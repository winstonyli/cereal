/* A spec before something that is not a function declaration: an error at the pragma, for a variable, a typedef and a function
   pointer alike. */
#pragma cereal requires 1
int x;

#pragma cereal requires 1
typedef int T;

#pragma cereal ensures return >= 0
int (*fp)(int);
