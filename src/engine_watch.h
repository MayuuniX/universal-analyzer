#ifndef ENGINE_WATCH_H
#define ENGINE_WATCH_H
/* Returns an inotify file descriptor for the directory, or -1 */
int watch_start(const char *dir);
#endif
