#ifndef FOLLOWER_H
#define FOLLOWER_H

#include <stdbool.h>
#include <sys/types.h>

#include "linebuf.h"

#define READ_SIZE 4096

struct follower
{
    const char *input_name;
    const char *output_name;
    const char *state_name;

    int input_fd;
    int output_fd;

    dev_t dev;
    ino_t ino;

    off_t offset;

    struct linebuf lb;
};

int follower_init(
        struct follower *f,
        const char *input,
        const char *output,
        const char *state);

void follower_close(
        struct follower *f);

void follower_poll(
        struct follower *f);

#endif