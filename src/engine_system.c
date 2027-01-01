#include "engine_system.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <ctype.h>

int sys_scan_packages(SysPackage *out, int max) {
    FILE *f = fopen("/var/lib/dpkg/status", "r");
    if (!f) return -1;
    int n = 0;
    int in_installed = 0;
    SysPackage cur; memset(&cur, 0, sizeof cur);
    char line[1024];
    while (fgets(line, sizeof line, f) && n < max) {
        if (line[0] == '\n') {
            if (in_installed && cur.name[0]) out[n++] = cur;
            memset(&cur, 0, sizeof cur);
            in_installed = 0;
            continue;
        }
        if (strncmp(line, "Package: ", 9) == 0) {
            size_t L = strlen(line + 9);
            while (L > 0 && (line[9+L-1] == '\n' || line[9+L-1] == '\r')) L--;
            snprintf(cur.name, sizeof cur.name, "%.*s", (int)L, line + 9);
        } else if (strncmp(line, "Status: ", 8) == 0) {
            if (strstr(line + 8, "install ok installed")) in_installed = 1;
        } else if (strncmp(line, "Version: ", 9) == 0) {
            size_t L = strlen(line + 9);
            while (L > 0 && (line[9+L-1] == '\n' || line[9+L-1] == '\r')) L--;
            snprintf(cur.version, sizeof cur.version, "%.*s", (int)L, line + 9);
        } else if (strncmp(line, "Description: ", 13) == 0) {
            size_t L = strlen(line + 13);
            while (L > 0 && (line[13+L-1] == '\n' || line[13+L-1] == '\r')) L--;
            snprintf(cur.description, sizeof cur.description, "%.*s", (int)L, line + 13);
        }
    }
    fclose(f);
    return n;
}

static void trim_nl(char *s) {
    size_t L = strlen(s);
    while (L > 0 && (s[L-1] == '\n' || s[L-1] == '\r' || s[L-1] == ' '))
        s[--L] = 0;
}

int sys_scan_apps(SysApp *out, int max) {
    DIR *d = opendir("/usr/share/applications");
    if (!d) return -1;
    int n = 0;
    struct dirent *de;
    while ((de = readdir(d)) && n < max) {
        if (de->d_name[0] == '.') continue;
        size_t L = strlen(de->d_name);
        if (L < 8 || strcmp(de->d_name + L - 8, ".desktop") != 0) continue;
        char path[1024];
        snprintf(path, sizeof path, "/usr/share/applications/%s", de->d_name);
        FILE *f = fopen(path, "r");
        if (!f) continue;
        SysApp a; memset(&a, 0, sizeof a);
        char line[1024];
        while (fgets(line, sizeof line, f)) {
            if (strncmp(line, "Name=", 5) == 0) {
                trim_nl(line + 5);
                snprintf(a.name, sizeof a.name, "%s", line + 5);
            } else if (strncmp(line, "Exec=", 5) == 0) {
                trim_nl(line + 5);
                snprintf(a.exec_line, sizeof a.exec_line, "%s", line + 5);
            }
            if (a.name[0] && a.exec_line[0]) break;
        }
        fclose(f);
        if (a.name[0]) out[n++] = a;
    }
    closedir(d);
    return n;
}
