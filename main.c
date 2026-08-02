#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <sys/epoll.h>
#include <sys/timerfd.h>

#include "follower.h"


static volatile sig_atomic_t running = 1;

static void signal_handler(int sig)
{
    (void)sig;
    running = 0;
}

int main(int argc, char **argv)
{
    if (argc != 4)
    {
        fprintf(stderr,
                "usage: %s <input> <output> <state>\n",
                argv[0]);
        return 1;
    }

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    struct follower follower;
    if (follower_init(
            &follower,
            argv[1],
            argv[2],
            argv[3]))
    {
        perror("follower_init");
        return 1;
    }

    int timerfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    if (timerfd < 0)
    {
        perror("timerfd_create");
        follower_close(&follower);
        return 1;
    }

    struct itimerspec timer;
    timer.it_value.tv_sec = 0;
    timer.it_value.tv_nsec = 100000000;
    timer.it_interval = timer.it_value;

    if (timerfd_settime(
            timerfd,
            0,
            &timer,
            NULL))
    {
        perror("timerfd_settime");
        close(timerfd);
        follower_close(&follower);
        return 1;
    }

    int epfd = epoll_create1(EPOLL_CLOEXEC);
    if (epfd < 0)
    {
        perror("epoll_create1");

        close(timerfd);
        follower_close(&follower);

        return 1;
    }

    struct epoll_event ev;
    ev.events = EPOLLIN;
    ev.data.fd = timerfd;

    if (epoll_ctl(
            epfd,
            EPOLL_CTL_ADD,
            timerfd,
            &ev))
    {
        perror("epoll_ctl");
        close(epfd);
        close(timerfd);
        follower_close(&follower);
        return 1;
    }

    printf("following %s\n", argv[1]);
    while (running)
    {
        struct epoll_event events[4];
        int n = epoll_wait(
                  epfd,
                  events,
                  4,
                  -1);        /* -1 : wait forever */
        if (n < 0)
        {
            if (errno == EINTR) continue;
            perror("epoll_wait");
            break;
        }

        for (int i = 0; i < n; i++)
        {
            if (events[i].data.fd == timerfd)
            {
                uint64_t expirations;
                read(timerfd, &expirations, sizeof(expirations));
                follower_poll(&follower);
            }
        }
    }

    printf("stopping\n");
    follower_close(&follower);
    close(epfd);
    close(timerfd);

    return 0;
}