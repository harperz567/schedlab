#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"
#include "parser.h"
#include "exec.h"

#define PROMPT "schedlab> "

/* Parsed line; static because it holds an 8 KB token buffer */
static pipeline_t pl;

int main(int argc, char **argv)
{
    FILE *in = stdin;

    /* Usage: schedlab [batch_file] */
    if (argc > 2) {
        fprintf(stderr, "usage: %s [batch_file]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        in = fopen(argv[1], "r");
        if (in == NULL) {
            perror("schedlab");
            return 1;
        }
    }

    /* Show the banner and prompt only when a person is typing */
    int interactive = (in == stdin) && isatty(STDIN_FILENO);

    char *line = NULL;
    size_t cap = 0;

    if (interactive)
        printf("SchedLab shell\n");

    while (1) {
        if (interactive)
            fputs(PROMPT, stdout);
        fflush(stdout);

        ssize_t len = getline(&line, &cap, in);
        if (len == -1) {
            /* EOF (Ctrl+D or end of file) or read error */
            if (interactive)
                printf("\n");
            break;
        }

        /* Strip the trailing newline */
        if (len > 0 && line[len - 1] == '\n')
            line[len - 1] = '\0';

        if (parse_line(line, &pl) < 0)
            continue;

        /* Skip empty lines */
        if (pl.ncmds == 0)
            continue;

        /* A lone built-in runs inside the shell process */
        if (pl.ncmds == 1 && pl.outfile == NULL && !pl.background &&
            run_builtin(pl.cmds[0].argv))
            continue;

        /* Flush our own output so it does not mix with the children's */
        fflush(stdout);

        /* Everything else runs in child processes */
        run_pipeline(&pl);
    }

    free(line);
    if (in != stdin)
        fclose(in);
    return 0;
}
