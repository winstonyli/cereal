import re, sys
src = open(sys.argv[1]).read()
names = re.findall(r'^int (\w+_(?:bad|ok))\(int \*a, long n\)', src, re.M)
out = ['#include <stdio.h>', '#include <stdlib.h>', '#include <unistd.h>', '#include <sys/wait.h>', '#include <string.h>']
body = re.sub(r'#pragma cereal[^\n]*\n', '', src)
body = body.replace('void ext(int *q);', 'void ext(int *q){ q[0]=0; q[1]=0; q[2]=0; q[3]=0; }')
out.append(body)
out.append('int main(void){ int a[32]; const char *nm[] = {' + ','.join('"%s"' % n for n in names) + '};')
out.append('int (*fn[])(int*,long) = {' + ','.join(names) + '};')
out.append('for (int i = 0; i < %d; i++) { for (long n = 3; n <= 9; n += 3) { fflush(stdout); pid_t p = fork(); if (!p) { memset(a, 0, sizeof a); fn[i](a, n); _exit(0); } int st; waitpid(p, &st, 0); if (WIFSIGNALED(st)) { printf("%%s n=%%ld CRASH sig %%d; ", nm[i], n, WTERMSIG(st)); break; } if (n == 9) printf("%%s clean; ", nm[i]); } } return 0; }' % len(names))
open(sys.argv[2], 'w').write('\n'.join(out))
