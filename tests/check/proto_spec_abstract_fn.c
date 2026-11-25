#pragma cereal requires sizeof(int(int)) > 0
int f(int n);
#pragma cereal requires n > 0
int g(int n);
int x = sizeof(int(int));
#pragma cereal requires n > 0
int h(int n) [[nodiscard]];
