#include "engine_build.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static int file_exists(const char *p) { struct stat st; return stat(p, &st) == 0; }

static void append_deps(const char *path, const char *marker,
                        const char *header, char *out, size_t sz) {
    if (!file_exists(path)) return;
    strncat(out, header, sz - strlen(out) - 1);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        if (strstr(line, marker) && !strstr(line, "[")) {
            strncat(out, "  ", sz - strlen(out) - 1);
            strncat(out, line, sz - strlen(out) - 1);
        }
    }
    fclose(f);
}

void build_parse(const char *dir, char *out, size_t sz) {
    out[0] = 0;
    char path[1024];
    int found = 0;

    snprintf(path, sizeof path, "%s/Cargo.toml", dir);
    if (file_exists(path)) {
        strncat(out, "Rust (Cargo.toml)\n", sz - strlen(out) - 1);
        append_deps(path, "=", "", out, sz);
        found = 1;
    }

    snprintf(path, sizeof path, "%s/package.json", dir);
    if (file_exists(path)) {
        strncat(out, "Node.js (package.json)\n", sz - strlen(out) - 1);
        append_deps(path, ":", "", out, sz);
        found = 1;
    }

    snprintf(path, sizeof path, "%s/CMakeLists.txt", dir);
    if (file_exists(path)) {
        strncat(out, "CMake (CMakeLists.txt)\n", sz - strlen(out) - 1);
        FILE *f = fopen(path, "r");
        if (f) {
            char line[512];
            while (fgets(line, sizeof line, f)) {
                if (strstr(line, "project(") || strstr(line, "target_link_libraries")) {
                    strncat(out, "  ", sz - strlen(out) - 1);
                    strncat(out, line, sz - strlen(out) - 1);
                }
            }
            fclose(f);
        }
        found = 1;
    }

    snprintf(path, sizeof path, "%s/Makefile", dir);
    if (file_exists(path)) {
        strncat(out, "Make\n", sz - strlen(out) - 1);
        FILE *f = fopen(path, "r");
        if (f) {
            char line[512];
            while (fgets(line, sizeof line, f)) {
                if (strncmp(line, "CC", 2) == 0 || strncmp(line, "CFLAGS", 6) == 0) {
                    strncat(out, "  ", sz - strlen(out) - 1);
                    strncat(out, line, sz - strlen(out) - 1);
                }
            }
            fclose(f);
        }
        found = 1;
    }

    if (!found) snprintf(out, sz, "No build system detected\n");
}
