#ifndef ENGINE_GROBE_H
#define ENGINE_GROBE_H
#include <stddef.h>

/* Builds the system prompt for Grobe */
void grobe_build_prompt(const char *user_prompt, char *out_buf, size_t out_sz);

#endif
