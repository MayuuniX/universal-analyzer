#ifndef ENGINE_DEPS_H
#define ENGINE_DEPS_H
#include <stddef.h>
int deps_resolve(const char *pkg_name, char *out, size_t out_sz);
#endif
