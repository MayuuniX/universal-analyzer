#include "settings.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define CFG_DIR ".config/universal-analyzer"
#define CFG_FILE ".config/universal-analyzer/settings.conf"

static void mkdir_p(const char *p) {
    char tmp[4096];
    snprintf(tmp, sizeof tmp, "%s", p);
    for (char *s = tmp + 1; *s; s++) {
        if (*s == '/') { *s = 0; mkdir(tmp, 0755); *s = '/'; }
    }
    mkdir(tmp, 0755);
}

void settings_defaults(Settings *s) {
    memset(s, 0, sizeof *s);
    s->language = 0;
    s->maximized = 1;
    s->experimental_ai = 0;

    const char *gtheme = getenv("GTK_THEME");
    const char *de = getenv("XDG_CURRENT_DESKTOP");

    if (gtheme && strstr(gtheme, "HighContrast"))
        s->theme = 4;
    else if (de && (strstr(de, "GNOME") || strstr(de, "Cinnamon") || strstr(de, "Budgie")))
        s->theme = 3;
    else if (gtheme && strstr(gtheme, "dark"))
        s->theme = 0;
    else
        s->theme = 0;

    const char *home = getenv("HOME") ? getenv("HOME") : "/";
    char cand[4096];
    struct stat st;
    snprintf(cand, sizeof cand, "%s/mayuunix", home);
    if (stat(cand, &st) == 0 && S_ISDIR(st.st_mode))
        snprintf(s->last_root, sizeof s->last_root, "%s", cand);
    else
        snprintf(s->last_root, sizeof s->last_root, "%s", home);
}

int settings_load(Settings *s) {
    const char *home = getenv("HOME");
    if (!home) return -1;
    char path[4096];
    snprintf(path, sizeof path, "%s/%s", home, CFG_FILE);
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char line[8192];
    while (fgets(line, sizeof line, f)) {
        int v;
        char buf[4096];
        if (sscanf(line, "theme=%d", &v) == 1) s->theme = v;
        else if (sscanf(line, "language=%d", &v) == 1) s->language = v;
        else if (sscanf(line, "maximized=%d", &v) == 1) s->maximized = v;
        else if (sscanf(line, "experimental_ai=%d", &v) == 1) s->experimental_ai = v;
        else if (sscanf(line, "last_root=%4095[^\n]", buf) == 1)
            snprintf(s->last_root, sizeof s->last_root, "%s", buf);
    }
    fclose(f);
    return 0;
}

int settings_save(const Settings *s) {
    const char *home = getenv("HOME");
    if (!home) return -1;
    char dir[4096], path[4096];
    snprintf(dir,  sizeof dir,  "%s/%s", home, CFG_DIR);
    snprintf(path, sizeof path, "%s/%s", home, CFG_FILE);
    mkdir_p(dir);
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fprintf(f, "theme=%d\nlanguage=%d\nmaximized=%d\nexperimental_ai=%d\nlast_root=%s\n",
            s->theme, s->language, s->maximized, s->experimental_ai, s->last_root);
    fclose(f);
    return 0;
}
