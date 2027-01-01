#include "engine_measure.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/time.h>

static double now_sec(void) {
    struct timeval tv; gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

int measure_run(const char *exe, int sample_seconds, MeasureResult *out) {
    if (!exe || !out) return -1;
    memset(out, 0, sizeof *out);
    if (sample_seconds < 1) sample_seconds = 5;

    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execl(exe, exe, (char*)NULL);
        _exit(127);
    }

    double t0 = now_sec();
    unsigned long long ticks_prev = 0;
    unsigned long long cpu_ticks = 0;
    unsigned long long hz = (unsigned long long)sysconf(_SC_CLK_TCK);
    if (hz == 0) hz = 100;

    for (int s = 0; s < sample_seconds; s++) {
        usleep(1000000);
        int status;
        pid_t w = waitpid(pid, &status, WNOHANG);
        if (w == pid) {
            out->exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
            out->success = 1;
            break;
        }
        char p[64]; snprintf(p, sizeof p, "/proc/%d/stat", (int)pid);
        FILE *f = fopen(p, "r"); if (!f) continue;
        char buf[2048]; size_t n = fread(buf, 1, sizeof buf - 1, f); fclose(f);
        buf[n] = 0;
        char *close_paren = strrchr(buf, ')');
        if (!close_paren) continue;
        char *tok = close_paren + 2;
        unsigned long long utime = 0, stime = 0;
        for (int field = 3; field <= 14 && tok; field++) {
            char *next = strchr(tok, ' ');
            if (!next) break;
            *next = 0;
            if (field == 14) utime = strtoull(tok, NULL, 10);
            if (field == 15) stime = strtoull(tok, NULL, 10);
            tok = next + 1;
        }
        cpu_ticks = utime + stime;
        (void)ticks_prev;

        char sp[64]; snprintf(sp, sizeof sp, "/proc/%d/statm", (int)pid);
        FILE *fm = fopen(sp, "r"); if (!fm) continue;
        unsigned long size_pages = 0, res_pages = 0;
        if (fscanf(fm, "%lu %lu", &size_pages, &res_pages) == 2) {
            unsigned long rss_kb = res_pages * 4;
            if (rss_kb > out->rss_peak_kb) out->rss_peak_kb = rss_kb;
        }
        fclose(fm);
    }

    int status;
    pid_t w = waitpid(pid, &status, WNOHANG);
    if (w == 0) {
        kill(pid, SIGTERM);
        usleep(200000);
        waitpid(pid, &status, 0);
        out->killed = 1;
    } else if (w == pid) {
        out->exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        out->success = 1;
    }

    out->duration_sec = now_sec() - t0;
    if (out->duration_sec > 0 && hz > 0)
        out->cpu_percent = 100.0 * (double)cpu_ticks / ((double)hz * out->duration_sec);
    return 0;
}
