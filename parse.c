#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "parse.h"
#include "util.h"

static int issp(int c) { return c==' '||c=='\t'||c=='\r'||c=='\n'; }

char **tk(const char *ln, int *tn) {
    int sz = 8, n = 0;
    char **v = malloc(sz * sizeof(char*));
    int i = 0, L = strlen(ln);
    while (i < L) {
        while (i < L && issp(ln[i])) i++;
        if (i >= L) break;
        if (ln[i] == '#') break;

        if (ln[i] == '|' || ln[i] == '<' || ln[i] == '>') {
            char *s = malloc(2);
            s[0] = ln[i];
            s[1] = 0;
            if (n == sz) { sz*=2; v = realloc(v, sz*sizeof(char*)); }
            v[n++] = s;
            i++;
            continue;
        }

        int j = i;
        while (j < L && ln[j] != '#' &&
               !issp(ln[j]) &&
               ln[j] != '|' && ln[j] != '<' && ln[j] != '>') j++;

        if (j < L && ln[j] == '#') {
            int len = j - i;
            char *s = malloc(len+1);
            memcpy(s, ln+i, len);
            s[len] = 0;
            if (n == sz) { sz*=2; v = realloc(v, sz*sizeof(char*)); }
            v[n++] = s;
            break;
        }

        int len = j - i;
        char *s = malloc(len+1);
        memcpy(s, ln+i, len);
        s[len] = 0;
        if (n == sz) { sz*=2; v = realloc(v, sz*sizeof(char*)); }
        v[n++] = s;
        i = j;
    }

    if (n == sz) { sz*=2; v = realloc(v, sz*sizeof(char*)); }
    v[n] = NULL;
    *tn = n;
    return v;
}

static scmd_t mk_sc() {
    scmd_t s;
    s.av = NULL;
    s.in_f = NULL;
    s.out_f = NULL;
    return s;
}

static void free_sc(scmd_t *s) {
    if (s->av) {
        for (int i=0; s->av[i]; i++) free(s->av[i]);
        free(s->av);
    }
    if (s->in_f) free(s->in_f);
    if (s->out_f) free(s->out_f);
}

static void fail_all(char **tv, int tn, scmd_t *scv, int pn, char **av) {
    if (av) free(av);
    for (int i=0;i<pn;i++) free_sc(&scv[i]);
    free(scv);
    util_ftk(tv, tn);
}

cmd_t *pc(const char *ln) {
    int tn = 0;
    char **tv = tk(ln, &tn);
    if (tn== 0) { free(tv); return NULL; }
    int idx = 0;
    ct_t ct = CT_NONE;
    if (!util_sicmp(tv[0], "and")) { ct = CT_AND; idx = 1; }
    else if (!util_sicmp(tv[0], "or")) { ct = CT_OR; idx = 1; }

    for (int i=idx+1; i<tn; i++) {
        if (!util_sicmp(tv[i], "and") || !util_sicmp(tv[i], "or")) {
            util_ftk(tv, tn);
            return NULL;
        }
    }

    int pn = 1;
    for (int i=idx; i<tn; i++) if (!strcmp(tv[i], "|")) pn++;
    scmd_t *scv = malloc(sizeof(scmd_t)*pn);
    for (int i=0; i<pn; i++) scv[i] = mk_sc();
    int ci = 0;
    int avsz = 8, avn = 0;
    char **av = malloc(avsz*sizeof(char*));
    int seen_word = 0;
    while (idx < tn) {

        if (!strcmp(tv[idx], "|")) {
            if (!seen_word) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            av = realloc(av, (avn+1)*sizeof(char*));
            av[avn] = NULL;
            scv[ci].av = av;
            ci++;
            avsz = 8; avn = 0; seen_word = 0;
            av = malloc(avsz*sizeof(char*));
            idx++;
            continue;
        }
        if (!strcmp(tv[idx], "<")) {
            if (ci != 0) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            if (scv[ci].in_f != NULL) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            idx++;
            if (idx >= tn) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            if (!strcmp(tv[idx], "|") || !strcmp(tv[idx], "<") || !strcmp(tv[idx], ">")) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            scv[ci].in_f = util_sdup(tv[idx]);
            idx++;
            continue;
        }
        if (!strcmp(tv[idx], ">")) {
            if (ci!= 0) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            if (scv[ci].out_f != NULL) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            idx++;
            if (idx >= tn) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            if (!strcmp(tv[idx], "|") || !strcmp(tv[idx], "<") || !strcmp(tv[idx], ">")) {
                fail_all(tv, tn, scv, pn, av);
                return NULL;
            }
            scv[ci].out_f = util_sdup(tv[idx]);
            idx++;
            continue;
        }

        if (avn == avsz) { avsz*=2; av = realloc(av, avsz*sizeof(char*)); }
        av[avn++] = util_sdup(tv[idx]);
        seen_word = 1;
        idx++;
    }
    if (!seen_word) {
        fail_all(tv, tn, scv, pn, av);
        return NULL;
    }
    av = realloc(av, (avn+1)*sizeof(char*));
    av[avn] = NULL;
    scv[ci].av = av;
    cmd_t *c = malloc(sizeof(cmd_t));
    c->ct= ct;
    c->scv = scv;
    c->scn = pn;
    util_ftk(tv, tn);
    return c;
}

void fc(cmd_t *c) {
    if (!c) return;
    for (int i=0;i<c->scn;i++) free_sc(&c->scv[i]);
    free(c->scv);
    free(c);
}
