#include <stddef.h>
#include <stdint.h>
uint64_t h1(const char *s, size_t n){ uint64_t h=1; while(n--) h=(h^(unsigned char)*s++)*3u; return h; }
uint64_t h2(const char *s, size_t n){ uint64_t h=1; size_t i; for(i=0;i<n;i++) h=(h^(unsigned char)s[i])*3u; return h; }
uint64_t h3(const char *s){ uint64_t h=1; while(*s) h=(h^(unsigned char)*s++)*3u; return h; }
uint64_t h4(const char *s){ uint64_t h=1; size_t i=0; while(s[i]) { h=(h^(unsigned char)s[i])*3u; i++; } return h; }
