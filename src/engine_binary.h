#ifndef ENGINE_BINARY_H
#define ENGINE_BINARY_H
#include <stdint.h>
#define BIN_MAXDEPS   64
#define BIN_MAXDEPSZ  128
#define BIN_MAXSYMS   64
#define BIN_MAXSYMSZ  128
typedef struct {
    int      is_elf;
    int      class64;
    char     machine[32];
    char     type[24];
    char     gui[32];
    char     needed[BIN_MAXDEPS][BIN_MAXDEPSZ];
    int      needed_count;
    char     symbols[BIN_MAXSYMS][BIN_MAXSYMSZ];
    int      symbol_count;
    int64_t  mtime_sec;
    uint64_t size;
} BinaryInfo;
/* Returns 1 if ELF, 0 if not ELF, -1 on error. */
int bin_inspect(const char *path, BinaryInfo *out);
#endif
