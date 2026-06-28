#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
#include "builtins.h"
#include "util.h"

static int isbi(const char *x) {
    return !strcmp(x,"cd") ||
           !strcmp(x,"pwd") ||
           !strcmp(x,"which") ||
           !strcmp(x,"exit") ||
           !strcmp(x,"die");
}

int bi_is(const char *x) {
    return isbi(x);
}

static int bi_cd(scmd_t *s) {
    if (!s->av[1] || s->av[2]) {
        if (write(2, "cd: invalid arguments\n", 22) < 0) {}
        return -1;
    }
    if (chdir(s->av[1]) < 0) {
        if (write(2, "cd: No such file or directory\n", 30) < 0) {}
        return -1;
    }
    return 0;
}

static int bi_pwd(scmd_t *s) {
    (void)s;
    char *p = getcwd(NULL, 0);
    if (!p) return -1;
    if (write(1, p, strlen(p)) < 0) {}
    free(p);
    if (write(1, "\n", 1) < 0) {}
    return 0;
}

static int bi_which(scmd_t *s) {
    if (!s->av[1] || s->av[2]) {
        if (write(2, "which: invalid arguments\n", 25) < 0) {}
        return -1;
    }
    if (isbi(s->av[1])) {
        if (write(2, "which: built-in command\n", 25) < 0) {}
        return -1;
    }
    char *p = util_fpr(s->av[1]);
    if (!p) {
        if (write(2, "which: not found\n", 17) < 0) {}
        return -1;
    }
    if (write(1, p, strlen(p)) < 0) {}
    if (write(1, "\n", 1) < 0) {}
    free(p);
    return 0;
}

static int bi_exit(scmd_t *s) {
    (void)s;
    return 2;
}

static int bi_die(scmd_t *s) {
    int i = 1;
    while (s->av[i]) {
        if (write(1, s->av[i], strlen(s->av[i])) < 0) {}
        if (s->av[i+1]) {
            if (write(1, " ", 1) < 0) {}
        }
        i++;
    }
    if (i > 1) {
        if (write(1, "\n", 1) < 0) {}
    }
    return 3;
}

int bi_run(scmd_t *s) {
    if (!strcmp(s->av[0],"cd")) return bi_cd(s) == 0 ? 0 : -1;
    if (!strcmp(s->av[0],"pwd")) return bi_pwd(s);
    if (!strcmp(s->av[0],"which")) return bi_which(s);
    if (!strcmp(s->av[0],"exit")) return bi_exit(s);
    if (!strcmp(s->av[0],"die")) return bi_die(s);
    return -1;
}
