#include "engine_trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <sys/syscall.h>

int trace_run(const char *exe, int seconds, TraceResult *out) {
    memset(out, 0, sizeof *out);
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        if (ptrace(PTRACE_TRACEME, 0, NULL, NULL) != 0) _exit(126);
        execl(exe, exe, (char*)NULL);
        _exit(127);
    }

    int status;
    if (waitpid(pid, &status, 0) != pid) return -1;
    if (!WIFSTOPPED(status)) { kill(pid, SIGKILL); waitpid(pid, NULL, 0); return -1; }
    if (ptrace(PTRACE_SETOPTIONS, pid, 0, PTRACE_O_EXITKILL | PTRACE_O_TRACESYSGOOD) != 0) {
        kill(pid, SIGKILL); waitpid(pid, NULL, 0); return -1;
    }

    int counts[512] = {0};
    int in_sys = 1;
    time_t start = time(NULL);
    int broken = 0;

    while (1) {
        if (ptrace(PTRACE_SYSCALL, pid, 0, 0) != 0) { broken = 1; break; }
        if (waitpid(pid, &status, 0) != pid) { broken = 1; break; }
        if (WIFEXITED(status) || WIFSIGNALED(status)) break;
        if (time(NULL) - start > seconds) { kill(pid, SIGKILL); waitpid(pid, NULL, 0); break; }

        if (WIFSTOPPED(status) && WSTOPSIG(status) == (SIGTRAP | 0x80)) {
            if (in_sys) {
                struct user_regs_struct regs;
                if (ptrace(PTRACE_GETREGS, pid, 0, &regs) == 0) {
                    long sys = (long)regs.orig_rax;
                    if (sys >= 0 && sys < 512) counts[sys]++;
                    out->total_syscalls++;
                }
            }
            in_sys = !in_sys;
        }
    }

    const char *names[][2] = {
        {"0","read"}, {"1","write"}, {"2","open"}, {"3","close"}, {"9","mmap"},
        {"10","mprotect"}, {"12","brk"}, {"21","access"}, {"39","getpid"},
        {"59","execve"}, {"257","openat"}, {"262","newfstatat"}
    };
    char *p = out->summary;
    for (int i = 0; i < (int)(sizeof(names)/sizeof(names[0])); i++) {
        int s = atoi(names[i][0]);
        if (counts[s] > 0) {
            p += snprintf(p, sizeof(out->summary) - (p - out->summary),
                          "%s: %d  ", names[i][1], counts[s]);
        }
    }
    out->success = broken ? 0 : 1;
    return broken ? -1 : 0;
}
