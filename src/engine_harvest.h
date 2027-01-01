#ifndef ENGINE_HARVEST_H
#define ENGINE_HARVEST_H
#include <stddef.h>
typedef void (*harvest_progress_cb)(int current, int max, const char *status);
int harvest_system(char *msg, size_t msg_sz, harvest_progress_cb cb);
#endif
