#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "exec.h"
#include "redirect.h"

/* In the child: replace this process with the command, or exit 127 */
static void exec_or_die(simple_cmd_t *cmd)
{
    execvp(cmd->argv[0], cmd->argv);

    /* Only reached if execvp fails */
    if (errno == ENOENT)
        fprintf(stderr, "schedlab: %s: command not found\n", cmd->argv[0]);
    else
        fprintf(stderr, "schedlab: %s: %s\n", cmd->argv[0], strerror(errno));
    _exit(127);
}

/* Wait for one child, retrying if interrupted. Returns its status code. */
static int wait_child(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("schedlab: waitpid");
            return -1;
        }
    }
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return -1;
}

int run_pipeline(pipeline_t *pl)
{
    /* Background jobs belong to the research extension (Sprint 4) */
    if (pl->background) {
        printf("schedlab: background jobs are not supported yet\n");
        return -1;
    }

    int n = pl->ncmds;
    pid_t pids[MAX_CMDS];
    int started = 0;
    int prev_read = -1; /* read end of the previous pipe, or -1 */

    for (int i = 0; i < n; i++) {
        int fds[2] = { -1, -1 };

        /* Every command except the last writes into a new pipe */
        if (i < n - 1 && pipe(fds) < 0) {
            perror("schedlab: pipe");
            break;
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("schedlab: fork");
            if (fds[0] >= 0) {
                close(fds[0]);
                close(fds[1]);
            }
            break;
        }

        if (pid == 0) {
            /* Child: read from the previous pipe */
            if (prev_read >= 0) {
                if (dup2(prev_read, STDIN_FILENO) < 0) {
                    perror("schedlab: dup2");
                    _exit(1);
                }
                close(prev_read);
            }
            /* Child: write into the next pipe */
            if (fds[1] >= 0) {
                if (dup2(fds[1], STDOUT_FILENO) < 0) {
                    perror("schedlab: dup2");
                    _exit(1);
                }
                close(fds[0]);
                close(fds[1]);
            }
            /* Last command: apply > or >> if there is one */
            if (i == n - 1 && redirect_output(pl) < 0)
                _exit(1);
            exec_or_die(&pl->cmds[i]);
        }

        /* Parent: keep only the read end the next command needs */
        pids[started++] = pid;
        if (prev_read >= 0)
            close(prev_read);
        if (fds[1] >= 0)
            close(fds[1]);
        prev_read = fds[0];
    }

    /* Close a leftover read end if the loop stopped early */
    if (prev_read >= 0)
        close(prev_read);

    /* Reap every child we started; the last one sets the status */
    int status = -1;
    for (int i = 0; i < started; i++) {
        int st = wait_child(pids[i]);
        if (i == n - 1)
            status = st;
    }
    return status;
}
