#ifndef UTIL_H
#define UTIL_H

char *util_fpr(const char *x);
void util_ftk(char **t, int n);
int util_rl(int fd, char **ln);
char *util_sdup(const char *s);
int util_sicmp(const char *a, const char *b);
#endif
