#include "engine_deps.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Returns the Depends: line for a package name, or "" if the package is not installed. */
static void get_depends(const char *target, char *out, size_t sz) {
    out[0] = 0;
    FILE *f = fopen("/var/lib/dpkg/status", "r");
    if (!f) return;
    char line[1024]; int match = 0;
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "Package: ", 9) == 0) {
            char name[256];
            snprintf(name, sizeof name, "%.*s", (int)strcspn(line + 9, "\n\r"), line + 9);
            match = (strcmp(name, target) == 0);
        } else if (match && strncmp(line, "Depends: ", 9) == 0) {
            snprintf(out, sz, "%.*s", (int)strcspn(line + 9, "\n\r"), line + 9);
            break;
        }
    }
    fclose(f);
}

#define MAX_VISITED 32
typedef struct {
    char names[MAX_VISITED][128];
    int  count;
} Visited;

static int is_visited(Visited *v, const char *name) {
    for (int i = 0; i < v->count; i++)
        if (strcmp(v->names[i], name) == 0) return 1;
    return 0;
}

static void build_tree(const char *pkg, int depth, Visited *v, char *out, size_t sz) {
    if (depth > 2) return;
    if (is_visited(v, pkg)) return;
    if (v->count < MAX_VISITED) {
        snprintf(v->names[v->count++], 128, "%s", pkg);
    }

    char deps[1024];
    get_depends(pkg, deps, sizeof deps);
    if (!deps[0]) return;

    char *save = NULL;
    char *tok = strtok_r(deps, ",", &save);
    while (tok) {
        while (*tok == ' ') tok++;
        /* strip version constraints: "pkg (>= 1.0)" -> "pkg" */
        char name[128];
        snprintf(name, sizeof name, "%.*s", (int)strcspn(tok, " "), tok);
        /* strip alternatives: "pkg1 | pkg2" -> take first */
        char *bar = strchr(name, '|');
        if (bar) *bar = 0;

        if (name[0] && !is_visited(v, name)) {
            char indent[32];
            int ind = depth * 2;
            if (ind > 30) ind = 30;
            memset(indent, ' ', ind);
            indent[ind] = 0;
            size_t cur = strlen(out);
            if (cur < sz - 1) {
                snprintf(out + cur, sz - cur, "%s- %s\n", indent, name);
                build_tree(name, depth + 1, v, out, sz);
            }
        }
        tok = strtok_r(NULL, ",", &save);
    }
}

int deps_resolve(const char *pkg_name, char *out, size_t out_sz) {
    out[0] = 0;
    char check[2048];
    get_depends(pkg_name, check, sizeof check);
    if (!check[0]) {
        snprintf(out, out_sz,
                 "No installed dpkg package named '%s'.\n"
                 "Cannot resolve system dependencies from package metadata.\n",
                 pkg_name);
        return 0;
    }
    snprintf(out, out_sz, "%s  (name-match against dpkg; not verified)\n", pkg_name);
    Visited v; v.count = 0;
    build_tree(pkg_name, 1, &v, out, out_sz);
    return 0;
}
