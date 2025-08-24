#include "hot_reload.h"

#ifndef BUFFER_SIZE
#define BUFFER_SIZE 4096
#endif // BUFFER_SIZE

static void reset_events(int inotify_fd);
#if defined (DEBUG)
static void print_event(const struct inotify_event *event);
#endif // DEBUG

bool monitor_file_changes(const char **files_to_watch, uint32_t notify_mask)
{
    // init the instance
    static int inotify_fd = 0;
    static struct pollfd inotify_poll;
    if (!inotify_fd)
    {
        inotify_fd = inotify_init1(O_NONBLOCK);
        if (inotify_fd == -1)
        {
            perror("");
            exit(EXIT_FAILURE);
        }
        // set poll fds
        inotify_poll.fd = inotify_fd;
        inotify_poll.events = POLLIN;
    }
    // add files
    size_t i;
    int timeout = 0;
    for (i = 0; files_to_watch[i]; ++i)
    {
        inotify_add_watch(inotify_fd, files_to_watch[i], notify_mask);
    }
    // poll the inotify instance
    poll(&inotify_poll, i, timeout);
    if (inotify_poll.revents == POLLIN)
    {
        reset_events(inotify_fd);
        return true;
    }
    return false;
}

static void reset_events(int inotify_fd)
{
    char buf[BUFFER_SIZE]
        __attribute__((aligned(__alignof__(struct inotify_event))));
    size_t n_read;
    while (true)
    {
        n_read = read(inotify_fd, buf, sizeof(buf));
        if (errno == EAGAIN)
            break;
#if defined(DEBUG)
        const struct inotify_event *event;
        size_t event_size = 0;
        // just read all the events, no need to do anything specific
        for (char *ptr = buf; ptr < buf + n_read; ptr += event_size)
        {
            event = (struct inotify_event *)ptr;
            print_event(event);
            event_size = sizeof(struct inotify_event) + event->len;
            assert(event->mask == IN_CLOSE_WRITE && "different event recieved.");
        }
#endif // DEBUG
    }
}

#if defined(DEBUG)
static void print_event(const struct inotify_event *event)
{
    printf("\n[Recieved event]\n");
    printf("wd: %d\n", event->wd);
    printf("mask: %u\n", event->mask);
    printf("cookie: %u\n", event->cookie);
    printf("len: %u\n", event->len);
    printf("name: %s\n", event->name);
}
#endif // DEBUG
