#ifndef CHECKPOINT_H
#define CHECKPOINT_H

#include <stdint.h>

struct checkpoint
{
    uint64_t dev;
    uint64_t ino;
    uint64_t offset;
};

int checkpoint_load(
        const char *filename,
        struct checkpoint *cp);

int checkpoint_save(
        const char *filename,
        const struct checkpoint *cp);

#endif