#include "analyzer.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>

#define APATH_MAX  4096
#define ADEPTH_MAX 24

static const char *skip[] = {
    ".hg", ".mvcs", ".git", ".cache", ".local",
    "node_modules", "__pycache__", "build", "target",
};

static int should_skip(const char *name) {
    for (size_t i = 0; i < sizeof skip / sizeof skip[0]; i++)
        if (strcmp(name, skip[i]) == 0) return 1;
    return 0;
}

const char *analyzer_confidence_name(Confidence c) {
    switch (c) {
    case CONF_CONFIRMED:   return "confirmed";
    case CONF_CORRELATED:  return "correlated";
    case CONF_INFERRED:    return "inferred";
    case CONF_NOT_CHECKED: return "not_checked";
    default:               return "unknown";
    }
}

static int walk(const char *dir, int depth, int max_depth,
                finding_cb cb, void *user) {
    if (depth > max_depth) return 0;
    DIR *d = opendir(dir);
    if (!d) return 0;

    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (de->d_name[0] == '.' &&
            (de->d_name[1] == 0 ||
             (de->d_name[1] == '.' && de->d_name[2] == 0))) continue;
        if (should_skip(de->d_name)) continue;

        char path[APATH_MAX];
        int n = snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
        if (n < 0 || (size_t)n >= sizeof path) continue;

        struct stat st;
        if (lstat(path, &st) != 0) continue;

        if (S_ISDIR(st.st_mode)) {
            walk(path, depth + 1, max_depth, cb, user);
        } else if (S_ISREG(st.st_mode)) {
            char detail[64];
            snprintf(detail, sizeof detail, "size=%ld", (long)st.st_size);
            Finding f = {
                .kind = "file",
                .path = path,
                .detail = detail,
                .confidence = CONF_CONFIRMED,
            };
            cb(&f, user);
        }
    }
    closedir(d);
    return 0;
}

int analyzer_scan(const ScanOpts *opts) {
    if (!opts || !opts->root || !opts->on_finding) return -1;
    int md = opts->max_depth > 0 ? opts->max_depth : ADEPTH_MAX;
    return walk(opts->root, 0, md, opts->on_finding, opts->user);
}
