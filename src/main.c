#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtins.h"
#include "parser.h"
#include "exec.h"

#define PROMPT "schedlab> "

/* Parsed line; static because it holds an 8 KB token buffer */
static pipeline_t pl;

int main(void)
{
    char *line = NULL;
    size_t cap = 0;

    printf("SchedLab shell\n");

    while (1) {
        fputs(PROMPT, stdout);
        fflush(stdout);

        ssize_t len = getline(&line, &cap, stdin);
        if (len == -1) {
            /* EOF (Ctrl+D) or read error: leave the shell */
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

        /* Everything else runs in child processes */
        run_pipeline(&pl);
    }

    free(line);
    return 0;
}
