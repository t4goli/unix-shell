#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include "parse.h"
#include "exec.h"
#include "util.h"

int main(int ac, char **av) {
    int fd = 0;
    int it = isatty(0);

    if (ac == 2) {
        fd = open(av[1], O_RDONLY);
        if (fd < 0) {
            if (write(2, "mysh: cannot open file\n", 23) < 0) {}
            return 1;
        }
        if (!isatty(fd)) it = 0;
    } else if (ac > 2) {
        return 1;
    }

    if (it) { if (write(1, "Welcome to my shell!\n", 22) < 0) {} }

    int psts= 0;
    int non_tty = !it;

    while (1) {
        if (it) { if (write(1, "mysh> ", 6) < 0) {} }

        char *ln = 0;
        int r = util_rl(ac== 2 ? fd : 0, &ln);
        if (!r) break;
        cmd_t *c = pc(ln);
        free(ln);
        if (c) {
            int x = ex(c, psts, non_tty);
            if (x == 10000) {
                if (it) { if (write(1, "mysh: exiting\n", 14) < 0) {} }
                fc(c);
                if (ac == 2) close(fd);
                return 0;
            }
            if (x== 10001) {
                if (it) { if (write(1, "mysh: exiting\n", 14) < 0) {} }
                fc(c);
                if (ac == 2) close(fd);
                return 1;
            }


            psts = x;
            fc(c);
        }
    }
    if (ac== 2) close(fd);
    if (it) { if (write(1, "mysh: exiting\n", 14) < 0) {} }
    return 0;
}
