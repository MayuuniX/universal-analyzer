#ifndef ENGINE_SEC_H
#define ENGINE_SEC_H

typedef struct {
    int pie;         /* 0 = not PIE, 1 = PIE (from e_type) */
    int nx;          /* -1 = unknown, 0 = exec stack, 1 = noexec stack */
    int canary;      /* 0 = symbol not found, 1 = __stack_chk_fail imported */
    int relro;       /* -1 = unknown, 0 = absent, 1 = present */
    int relro_full;  /* 0 = not full, 1 = full (BIND_NOW) */
} SecInfo;

int sec_inspect(const char *path, SecInfo *out);

#endif
