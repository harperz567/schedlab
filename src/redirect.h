#ifndef REDIRECT_H
#define REDIRECT_H

#include "parser.h"

/*
 * Called in the child for the last command of a pipeline,
 * right before execvp. If pl->outfile is set, point stdout
 * at that file (truncate for >, append for >>).
 * Returns 0 on success, -1 on error after printing a message.
 */
int redirect_output(const pipeline_t *pl);

#endif
