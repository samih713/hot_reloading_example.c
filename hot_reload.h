#ifndef HOT_RELOAD_H
#define HOT_RELOAD_H

#include <sys/inotify.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <stdbool.h>
#include <poll.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

// #define DEBUG

/* -------------------------------------------------------------------------- */
/*                            MONITOR FILE CHANGES                            */
/* -------------------------------------------------------------------------- */
bool monitor_file_changes(const char **files_to_watch, uint32_t notify_mask);
void recompile(const char *compile);

#endif // HOT_RELOAD_H