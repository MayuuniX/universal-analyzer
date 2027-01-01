#include "engine_watch.h"
#include <sys/inotify.h>
#include <unistd.h>

int watch_start(const char *dir) {
    int fd = inotify_init1(IN_NONBLOCK);
    if (fd < 0) return -1;
    int wd = inotify_add_watch(fd, dir, IN_MODIFY | IN_CREATE | IN_DELETE);
    if (wd < 0) { close(fd); return -1; }
    return fd;
}
