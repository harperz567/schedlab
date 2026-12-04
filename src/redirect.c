#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include "redirect.h"

int redirect_output(const pipeline_t *pl)
{
    if (pl->outfile == NULL)
        return 0;

    int flags = O_WRONLY | O_CREAT | (pl->append ? O_APPEND : O_TRUNC);
    int fd = open(pl->outfile, flags, 0644);
    if (fd < 0) {
        fprintf(stderr, "schedlab: %s: %s\n", pl->outfile, strerror(errno));
        return -1;
    }

    if (dup2(fd, STDOUT_FILENO) < 0) {
        fprintf(stderr, "schedlab: %s: %s\n", pl->outfile, strerror(errno));
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}
