#include <stdio.h>
#include <string.h>
#include "parser.h"

static int syntax_error(const char *msg)
{
    fprintf(stderr, "schedlab: %s\n", msg);
    return -1;
}

/* Characters that are operators unless they appear inside quotes */
static int is_special(char c)
{
    return c == '|' || c == '>' || c == '<' || c == '&';
}

/*
 * Split line into tokens stored in pl->buf.
 * toks[i] points to token i, and is_op[i] is 1 if it is an operator.
 * A quoted | or > is a normal word, not an operator.
 */
static int tokenize(const char *line, pipeline_t *pl,
                    char **toks, int *is_op, int *ntok)
{
    size_t used = 0;
    int n = 0;
    const char *p = line;

    while (*p != '\0') {
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '\0')
            break;

        if (n >= MAX_TOKENS)
            return syntax_error("too many tokens");
        if (used >= PARSE_BUF)
            return syntax_error("line too long");

        char *start = pl->buf + used;

        if (is_special(*p)) {
            /* Operator token: |, >, >>, <, or & */
            size_t len = (p[0] == '>' && p[1] == '>') ? 2 : 1;
            if (used + len + 1 > PARSE_BUF)
                return syntax_error("line too long");
            memcpy(start, p, len);
            start[len] = '\0';
            p += len;
            used += len + 1;
            toks[n] = start;
            is_op[n] = 1;
            n++;
            continue;
        }

        /* Word token: read until whitespace or an operator */
        size_t len = 0;
        while (*p != '\0' && *p != ' ' && *p != '\t' && !is_special(*p)) {
            if (*p == '\'' || *p == '"') {
                char q = *p++;
                while (*p != '\0' && *p != q) {
                    if (used + len + 1 >= PARSE_BUF)
                        return syntax_error("line too long");
                    start[len++] = *p++;
                }
                if (*p != q)
                    return syntax_error("unterminated quote");
                p++; /* skip the closing quote */
            } else {
                if (used + len + 1 >= PARSE_BUF)
                    return syntax_error("line too long");
                start[len++] = *p++;
            }
        }
        start[len] = '\0';
        used += len + 1;
        toks[n] = start;
        is_op[n] = 0;
        n++;
    }

    *ntok = n;
    return 0;
}

int parse_line(const char *line, pipeline_t *pl)
{
    char *toks[MAX_TOKENS];
    int is_op[MAX_TOKENS];
    int ntok = 0;

    memset(pl, 0, sizeof(*pl));

    if (tokenize(line, pl, toks, is_op, &ntok) < 0)
        return -1;
    if (ntok == 0)
        return 0; /* empty line */

    simple_cmd_t *cur = &pl->cmds[0];
    pl->ncmds = 1;

    for (int i = 0; i < ntok; i++) {
        if (!is_op[i]) {
            if (pl->outfile != NULL)
                return syntax_error("redirection must come at the end of the command");
            if (cur->argc >= MAX_ARGS)
                return syntax_error("too many arguments");
            cur->argv[cur->argc++] = toks[i];
            continue;
        }

        switch (toks[i][0]) {
        case '|':
            if (cur->argc == 0)
                return syntax_error("syntax error near |");
            if (pl->outfile != NULL)
                return syntax_error("output redirection is only allowed on the last command");
            if (pl->ncmds >= MAX_CMDS)
                return syntax_error("too many commands in pipeline");
            cur = &pl->cmds[pl->ncmds++];
            break;
        case '>':
            if (pl->outfile != NULL)
                return syntax_error("only one output redirection is allowed");
            if (i + 1 >= ntok || is_op[i + 1])
                return syntax_error("missing file name after >");
            pl->append = (toks[i][1] == '>');
            pl->outfile = toks[++i];
            break;
        case '<':
            return syntax_error("input redirection is not supported");
        case '&':
            if (i != ntok - 1)
                return syntax_error("& is only allowed at the end of a line");
            pl->background = 1;
            break;
        }
    }

    if (cur->argc == 0)
        return syntax_error("missing command");

    for (int c = 0; c < pl->ncmds; c++)
        pl->cmds[c].argv[pl->cmds[c].argc] = NULL;

    return 0;
}
