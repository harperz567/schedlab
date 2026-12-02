#ifndef EXEC_H
#define EXEC_H

#include "parser.h"

/*
 * Run a parsed command line with fork/exec and wait for it.
 * Returns the exit status of the last command, or -1 on error.
 */
int run_pipeline(pipeline_t *pl);

#endif
