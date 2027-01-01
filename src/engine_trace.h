#ifndef ENGINE_TRACE_H
#define ENGINE_TRACE_H
typedef struct {
    int success;
    int total_syscalls;
    char summary[1024];
} TraceResult;
int trace_run(const char *exe, int seconds, TraceResult *out);
#endif
