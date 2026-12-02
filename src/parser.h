#ifndef PARSER_H
#define PARSER_H

#define MAX_ARGS 64       /* max arguments per command */
#define MAX_CMDS 16       /* max commands in one pipeline */
#define MAX_TOKENS 256    /* max tokens in one line */
#define PARSE_BUF 8192    /* storage for token text */

/* One command inside a pipeline, e.g. grep foo */
typedef struct {
    char *argv[MAX_ARGS + 1]; /* NULL-terminated, ready for execvp */
    int argc;
} simple_cmd_t;

/* A full command line, e.g. ls | grep foo > out.txt */
typedef struct {
    simple_cmd_t cmds[MAX_CMDS];
    int ncmds;           /* 0 means the line was empty */
    char *outfile;       /* target of > or >>, NULL if none */
    int append;          /* 1 for >>, 0 for > */
    int background;      /* 1 if the line ends with & */
    char buf[PARSE_BUF]; /* token text; argv and outfile point here */
} pipeline_t;

/*
 * Parse one input line into pl.
 * Supports words, single and double quotes, |, >, >>, and a trailing &.
 * Returns 0 on success (pl->ncmds is 0 for an empty line).
 * Returns -1 on a syntax error, after printing a message to stderr.
 */
int parse_line(const char *line, pipeline_t *pl);

#endif
