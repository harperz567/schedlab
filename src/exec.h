#ifndef EXEC_H
#define EXEC_H

#include <sys/types.h>
#include "parser.h"

/*
 * Start every stage of pl without waiting.
 * new_group = 1 puts all stages in a new process group led by the first
 * stage (background jobs); 0 keeps them in the shell's group (foreground).
 * Fills pids[] and returns how many stages started.
 */
int launch_pipeline(pipeline_t *pl, pid_t *pids, int new_group);

/*
 * Run a foreground command line and wait for it.
 * Returns the exit status of the last command, or -1 on error.
 */
int run_pipeline(pipeline_t *pl);

#endif
