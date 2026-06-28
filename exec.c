#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/wait.h>
#include "exec.h"
#include "builtins.h"
#include "util.h"
static void pr_fileerr() {
    if (write(2, "mysh: cannot open file\n", 23) < 0) {}
}
static void pr_pipeerr() {
    if (write(2, "mysh: pipe error\n", 17) < 0) {}
}
static int is_parent_builtin(const char *x) {
    if (!strcmp(x,"cd")) return 1;
    if (!strcmp(x,"exit")) return 1;
    if (!strcmp(x,"die")) return 1;
    return 0;
}
static int run_parent_builtin(scmd_t *s) {
    int sin = -1;
    int sout = -1;
    int fin = -1;
    int fout = -1;
    if (s->in_f) {
        sin = dup(0);
        if (sin < 0) return 1;
        fin = open(s->in_f, O_RDONLY);
        if (fin < 0) {
            pr_fileerr();
            if (dup2(sin, 0) < 0) {}
            close(sin);
            return 1;
        }
        if (dup2(fin, 0) < 0) {}
    }
    if (s->out_f) {
        sout = dup(1);
        if (sout < 0) {
            if (s->in_f) {
                if (dup2(sin, 0) < 0) {}
                close(sin);
                close(fin);
            }
            return 1;
        }
        fout = open(s->out_f, O_WRONLY | O_CREAT | O_TRUNC, 0640);
        if (fout < 0) {
            pr_fileerr();
            if (s->in_f) {
                if (dup2(sin, 0) < 0) {}
                close(sin);
                close(fin);
            }
            if (dup2(sout, 1) < 0) {}
            close(sout);
            return 1;
        }
        if (dup2(fout, 1) < 0) {}
    }
    int r = bi_run(s);
    if (s->in_f) {
        if (dup2(sin, 0) < 0) {}
        close(sin);
        close(fin);
    }
    if (s->out_f) {
        if (dup2(sout, 1) < 0) {}
        close(sout);
        close(fout);
    }
    if (r == 2) return 10000;
    if (r == 3) return 10001;
    return r == 0 ? 0 : 1;
}
static int run_child_builtin(scmd_t *s, int in_fd, int out_fd, int isnontty) {
    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) {
        if (isnontty) {
            int dn = open("/dev/null", O_RDONLY);
            if (dn >= 0) {
                if (dup2(dn, 0) < 0) {}
            }
        }
        if (s->in_f) {
            int f = open(s->in_f, O_RDONLY);
            if (f < 0) { pr_fileerr(); exit(1); }
            if (dup2(f, 0) < 0) {}
        } else if (in_fd != 0) {
            if (dup2(in_fd, 0) < 0) {}
        }
        if (s->out_f) {
            int f = open(s->out_f, O_WRONLY | O_CREAT | O_TRUNC, 0640);
            if (f < 0) { pr_fileerr(); exit(1); }
            if (dup2(f, 1) < 0) {}
        } else if (out_fd != 1) {
            if (dup2(out_fd, 1) < 0) {}
        }
        for (int i = 3; i < 256; i++) close(i);
        int r = bi_run(s);
        exit(r == 0 ? 0 : 1);
    }
    int st = 0;
    if (waitpid(pid, &st, 0) < 0) return 1;
    return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : 1;
}
static int run_sc(scmd_t *s, int in_fd, int out_fd, int isnontty) {
    if (bi_is(s->av[0])) {
        if (is_parent_builtin(s->av[0])) return run_parent_builtin(s);
        return run_child_builtin(s, in_fd, out_fd, isnontty);
    }
    char *p = 0;
    if (strchr(s->av[0],'/')) p = util_sdup(s->av[0]);
    else p = util_fpr(s->av[0]);
    if (!p) return 1;
    pid_t pid = fork();
    if (pid < 0) {
        free(p);
        return 1;
    }
    if (pid == 0) {
        if (isnontty) {
            int dn = open("/dev/null", O_RDONLY);
            if (dn >= 0) {
                if (dup2(dn, 0) < 0) {}
            }
        }
        if (s->in_f) {
            int f = open(s->in_f, O_RDONLY);
            if (f < 0) { pr_fileerr(); exit(1); }
            if (dup2(f, 0) < 0) {}
        } else if (in_fd != 0) {
            if (dup2(in_fd, 0) < 0) {}
        }
        if (s->out_f) {
            int f = open(s->out_f, O_WRONLY | O_CREAT | O_TRUNC, 0640);
            if (f < 0) { pr_fileerr(); exit(1); }
            if (dup2(f, 1) < 0) {}
        } else if (out_fd != 1) {
            if (dup2(out_fd, 1) < 0) {}
        }
        for (int i = 3; i < 256; i++) close(i);
        execv(p, s->av);
        exit(1);
    }
    free(p);
    int st = 0;
    if (waitpid(pid, &st, 0) < 0) return 1;
    return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : 1;
}
static int run_pl(cmd_t *c, int isnontty) {
    int n= c->scn;
    if (n== 1) return run_sc(&c->scv[0], 0, 1, isnontty);
    int (*pp)[2] = malloc(sizeof(int) * 2 * (n - 1));
    if (!pp) return 1;
    for (int i = 0; i < n - 1; i++) {
        if (pipe(pp[i]) < 0) {
            pr_pipeerr();
            free(pp);
            return 1;
        }
    }
    int *pids = malloc(sizeof(int) * n);
    if (!pids) {
        for (int i = 0; i < n - 1; i++) {
            close(pp[i][0]);
            close(pp[i][1]);
        }
        free(pp);
        return 1;
    }
    for (int i = 0; i < n; i++) pids[i] = 0;
    int special = -1;
    int stop = 0;
    for (int i = 0; i < n && !stop; i++) {
        int in_fd = 0;
        int out_fd = 1;
        if (i == 0) out_fd = pp[0][1];
        else if (i == n - 1) in_fd = pp[n - 2][0];
        else {
            in_fd = pp[i - 1][0];
            out_fd = pp[i][1];
        }
        if (bi_is(c->scv[i].av[0]) && is_parent_builtin(c->scv[i].av[0])) {
            int r = run_parent_builtin(&c->scv[i]);
            special = r;
            stop = 1;
            break;
        }
        char *p= 0;
        int is_child_builtin = 0;
        if (bi_is(c->scv[i].av[0]) && !is_parent_builtin(c->scv[i].av[0])) {
            is_child_builtin = 1;
        } else {
            if (strchr(c->scv[i].av[0],'/')) p = util_sdup(c->scv[i].av[0]);
            else p = util_fpr(c->scv[i].av[0]);
            if (!p) {
                for (int k = 0; k < n - 1; k++) {
                    close(pp[k][0]);
                    close(pp[k][1]);
                }
                free(pp);
                free(pids);
                return 1;
            }
        }
        pid_t pid= fork();
        if (pid < 0) {
            if (p) free(p);
            for (int k = 0; k < n - 1; k++) {
                close(pp[k][0]);
                close(pp[k][1]);
            }
            free(pp);
            free(pids);
            return 1;
        }
        if (pid== 0) {
            if (isnontty) {
                int dn = open("/dev/null", O_RDONLY);
                if (dn >= 0) {
                    if (dup2(dn, 0) < 0) {}
                }
            }
            if (c->scv[i].in_f) {
                int f = open(c->scv[i].in_f, O_RDONLY);
                if (f < 0) { pr_fileerr(); exit(1); }
                if (dup2(f, 0) < 0) {}
            } else if (in_fd != 0) {
                if (dup2(in_fd, 0) < 0) {}
            }
            if (c->scv[i].out_f) {
                int f = open(c->scv[i].out_f, O_WRONLY | O_CREAT | O_TRUNC, 0640);
                if (f < 0) { pr_fileerr(); exit(1); }
                if (dup2(f, 1) < 0) {}
            } else if (out_fd != 1) {
                if (dup2(out_fd, 1) < 0) {}
            }
            for (int k= 0; k < n - 1; k++) {
                close(pp[k][0]);
                close(pp[k][1]);
            }
            for (int k = 3; k < 256; k++) close(k);
            if (is_child_builtin) {
                int r = bi_run(&c->scv[i]);
                exit(r == 0 ? 0 : 1);
            }
            execv(p, c->scv[i].av);
            exit(1);
        }
        pids[i] = pid;
        if (p) free(p);
    }
    for (int i = 0; i < n - 1; i++) {
        close(pp[i][0]);
        close(pp[i][1]);
    }
    int lst = 0;
    for (int i = 0; i < n; i++) {
        int st = 0;
        if (pids[i] > 0) {
            if (waitpid(pids[i], &st, 0) < 0) continue;
            if (i == n - 1 && special == -1) {
                lst = (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : 1;
            }
        }
    }
    free(pp);
    free(pids);
    if (special == 10000 || special == 10001) return special;
    if (special == 0 || special == 1) return special;
    return lst;
}
int ex(cmd_t *c, int psts, int isnontty) {
    if (!c) return psts;
    if (c->ct == CT_AND && psts != 0) return psts;
    if (c->ct == CT_OR && psts == 0) return psts;
    int r = run_pl(c, isnontty);
    if (r == 10000 || r == 10001) return r;
    return r;
}
