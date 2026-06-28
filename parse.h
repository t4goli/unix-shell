#ifndef PARSE_H
#define PARSE_H

#include <stddef.h>
typedef enum {
    CT_NONE = 0,
    CT_AND,
    CT_OR 
} ct_t;

typedef struct {
    char **av;
    char *in_f;
    char *out_f;
} scmd_t;

typedef struct {
    ct_t ct;
    scmd_t *scv;
    int scn;
} cmd_t;
cmd_t *pc(const char *ln);
void fc(cmd_t *c);
char **tk(const char *ln, int *tn);
#endif
