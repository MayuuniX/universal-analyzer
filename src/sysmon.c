#include "sysmon.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <stdlib.h>

static unsigned long long prev_total, prev_idle;
static int have_prev;

double sysmon_cpu_percent(void) {
    FILE *f = fopen("/proc/stat", "r");
    if (!f) return 0.0;
    unsigned long long user=0,nice=0,sys=0,idle=0,iow=0,irq=0,sirq=0,steal=0;
    int n = fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &user,&nice,&sys,&idle,&iow,&irq,&sirq,&steal);
    fclose(f);
    if (n < 8) return 0.0;
    unsigned long long idle_total = idle + iow;
    unsigned long long total = user+nice+sys+idle+iow+irq+sirq+steal;
    if (!have_prev) {
        prev_total = total; prev_idle = idle_total; have_prev = 1;
        return 0.0;
    }
    unsigned long long dt = total - prev_total;
    unsigned long long di = idle_total - prev_idle;
    prev_total = total; prev_idle = idle_total;
    if (dt == 0) return 0.0;
    return 100.0 * (double)(dt - di) / (double)dt;
}

void sysmon_mem_used_total(unsigned long *used_kb, unsigned long *total_kb) {
    *used_kb = 0; *total_kb = 0;
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return;
    char line[256];
    unsigned long total = 0, avail = 0;
    while (fgets(line, sizeof line, f)) {
        sscanf(line, "MemTotal: %lu kB", &total);
        sscanf(line, "MemAvailable: %lu kB", &avail);
    }
    fclose(f);
    *total_kb = total;
    *used_kb  = (total > avail) ? (total - avail) : 0;
}

int sysmon_online(void) {
    DIR *d = opendir("/sys/class/net");
    if (!d) return 0;
    struct dirent *de;
    int up = 0;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.') continue;
        if (strcmp(de->d_name, "lo") == 0) continue;
        char p[512], buf[64] = {0};
        snprintf(p, sizeof p, "/sys/class/net/%s/operstate", de->d_name);
        FILE *f = fopen(p, "r");
        if (f) {
            if (fgets(buf, sizeof buf, f) && strncmp(buf, "up", 2) == 0) up = 1;
            fclose(f);
        }
        if (up) break;
    }
    closedir(d);
    return up;
}
