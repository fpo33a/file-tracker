#include "follower.h"
#include "checkpoint.h"
#include "linebuf.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/stat.h>


static void uppercase_callback(
        const char *line,
        size_t len,
        void *arg)
{
    struct follower *f = arg;
    char out[LINEBUF_SIZE];

    if (len > sizeof(out)) return;

    for (size_t i = 0; i < len; i++)
    {
        out[i] = toupper((unsigned char)line[i]);
    }
    ssize_t n = write(f->output_fd, out, len);
    (void)n;
}

static void save_position(struct follower *f)
{
    struct checkpoint cp;

    cp.dev = (uint64_t)f->dev;
    cp.ino = (uint64_t)f->ino;
    cp.offset = (uint64_t)f->offset;

    checkpoint_save(f->state_name, &cp);
}

static int open_input(struct follower *f)
{
    struct stat st;

    int fd = open(f->input_name, O_RDONLY);
    if (fd < 0) return -1;

    if (fstat(fd, &st))
    {
        close(fd);
        return -1;
    }

    f->input_fd = fd;
    f->dev = st.st_dev;
    f->ino = st.st_ino;

    /*
       Try to restore previous position
    */

    struct checkpoint cp;

    if (checkpoint_load( f->state_name, &cp) == 0)
    {
        if (cp.dev == (uint64_t)st.st_dev &&
            cp.ino == (uint64_t)st.st_ino &&
            cp.offset <= st.st_size)
        {
            f->offset = (off_t)cp.offset;
            lseek(fd, f->offset, SEEK_SET);
            printf("resume offset %lld\n",(long long)f->offset);
            return 0;
        }
    }

    /*
       New file:
       start following from EOF
    */
    f->offset = lseek(fd, 0, SEEK_END);

    return 0;
}

static void reopen_input(struct follower *f)
{
    close(f->input_fd);
    while (open_input(f)) sleep(1);
     printf("reopened %s\n", f->input_name);
}

static void detect_rotation(struct follower *f)
{
    struct stat st;

    if (stat(f->input_name, &st)) return;
    if (st.st_dev != f->dev || st.st_ino != f->ino)  reopen_input(f);
}

static void detect_truncate(struct follower *f)
{
    struct stat st;

    if (fstat(f->input_fd, &st)) return;

    if (st.st_size < f->offset)
    {
        printf("file truncated\n");
        lseek(f->input_fd, 0, SEEK_SET);
        f->offset = 0;
        save_position(f);
    }
}

static void read_new_bytes(struct follower *f)
{
    char buf[READ_SIZE];
    int changed = 0;

    for (;;)
    {
        ssize_t nb_bytes = read(f->input_fd, buf, sizeof(buf));
        if (nb_bytes == 0) break;
        if (nb_bytes < 0)
        {
            if (errno == EINTR) continue;
            break;
        }

        f->offset += nb_bytes;
        changed = 1;
        linebuf_feed( &f->lb, buf, nb_bytes, uppercase_callback, f);
    }

    if (changed) save_position(f);
}

int follower_init(
        struct follower *f,
        const char *input,
        const char *output,
        const char *state)
{
    memset(f, 0, sizeof(*f));
    f->input_name = input;
    f->output_name = output;
    f->state_name = state;

    linebuf_init(&f->lb);
    f->output_fd = open(output, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (f->output_fd < 0) return -1;
    if (open_input(f))
    {
        close(f->output_fd);
        return -1;
    }

    return 0;
}

void follower_close(struct follower *f)
{
    save_position(f);
    close(f->input_fd);
    close(f->output_fd);
}

void follower_poll(struct follower *f)
{
    detect_rotation(f);
    detect_truncate(f);
    read_new_bytes(f);
}