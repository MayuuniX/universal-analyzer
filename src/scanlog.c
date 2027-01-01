#include "scanlog.h"
#include "engine_systeminfo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

#define SCANLOG_DIR  ".mayuunix-scan-logs"
#define SCANLOG_FILE "universal-analyzer.log"

int scanlog_append(const char *root, int project_count) {
    const char *home = getenv("HOME");
    if (!home) return -1;

    char dir[4096], path[4096];
    struct stat st;

    snprintf(dir, sizeof dir, "%s/mayuunix/tinydata", home);
    if (stat(dir, &st) == 0 && S_ISDIR(st.st_mode)) {
        snprintf(path, sizeof path, "%s/%s", dir, SCANLOG_FILE);
    } else {
        snprintf(dir, sizeof dir, "%s/%s", home, SCANLOG_DIR);
        mkdir(dir, 0755);
        snprintf(path, sizeof path, "%s/%s", dir, SCANLOG_FILE);
    }

    FILE *f = fopen(path, "a");
    if (!f) return -1;

    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    char ts[64];
    strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", tm);

    SysInfo si; sysinfo_get(&si);
    fprintf(f, "%s  root=%s  projects=%d  de=%s  session=%s  init=%s\n",
            ts, root ? root : ".", project_count,
            si.desktop, si.session, si.init_sys);
    fclose(f);
    return 0;
}

void scanlog_custom(const char *msg) {
    const char *home = getenv("HOME");
    if (!home) return;
    char dir[1024], path[1024];
    snprintf(dir, sizeof dir, "%s/mayuunix/tinydata", home);
    snprintf(path, sizeof path, "%s/universal-analyzer.log", dir);
    
    FILE *f = fopen(path, "a");
    if (!f) return;
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    char ts[64];
    strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", tm);
    fprintf(f, "%s  %s\n", ts, msg);
    fclose(f);
}
