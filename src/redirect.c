#include <stdio.h>
#include "redirect.h"

/* TODO (Patrick): open pl->outfile and dup2 it onto stdout */
int redirect_output(const pipeline_t *pl)
{
    if (pl->outfile == NULL)
        return 0;
    fprintf(stderr, "schedlab: redirects are not supported yet\n");
    return -1;
}
