#include "checkpoint.h"

#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int checkpoint_load(
        const char *filename,
        struct checkpoint *cp)
{
    int fd = open(filename, O_RDONLY);
    if (fd < 0) return -1;

    ssize_t n = read(fd, cp, sizeof(*cp));
    close(fd);

    return n == sizeof(*cp) ? 0 : -1;
}

int checkpoint_save(
        const char *filename,
        const struct checkpoint *cp)
{
    char tmp[512];

    snprintf(tmp, sizeof(tmp),
             "%s.tmp",
             filename);

    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return -1;

    if (write(fd, cp, sizeof(*cp)) != sizeof(*cp))
    {
        close(fd);
        return -1;
    }

    fsync(fd);
    close(fd);

    return rename(tmp, filename);
}