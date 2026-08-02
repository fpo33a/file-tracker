#ifndef LINEBUF_H
#define LINEBUF_H

#include <stddef.h>

#define LINEBUF_SIZE 65536

typedef void (*line_callback)(
        const char *line,
        size_t len,
        void *arg);

struct linebuf
{
    char buffer[LINEBUF_SIZE];
    size_t used;
};

void linebuf_init(struct linebuf *);

void linebuf_feed(
        struct linebuf *,
        const char *data,
        size_t n,
        line_callback cb,
        void *arg);

#endif