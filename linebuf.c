#include "linebuf.h"

#include <string.h>

void linebuf_init(struct linebuf *b)
{
    b->used = 0;
}

void linebuf_feed(
        struct linebuf *b,
        const char *data,
        size_t n,
        line_callback cb,
        void *arg)
{
    if (b->used + n > LINEBUF_SIZE)
    {
        b->used = 0;
        return;
    }

    memcpy(b->buffer + b->used, data, n);
    b->used += n;

    size_t start = 0;
    for (size_t i = 0; i < b->used; i++)
    {
        if (b->buffer[i] != '\n') continue;
        cb(b->buffer + start, i - start + 1, arg);
        start = i + 1;
    }

    if (start)
    {
        memmove(b->buffer, b->buffer + start, b->used - start);
        b->used -= start;
    }
}