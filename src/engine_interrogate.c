#include "engine_interrogate.h"
#include "engine_measure.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pwd.h>
#include <time.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>

static void add_qa(ProjectDetail *d, const char *q, const char *a) {
    if (d->qa_count >= 32) return;
    snprintf(d->interrogation[d->qa_count].question, 128, "%s", q);
    snprintf(d->interrogation[d->qa_count].answer, 1024, "%s", a);
    d->qa_count++;
}

static int bin_has_symbol(BinaryInfo *b, const char *name) {
    if (!b || !b->is_elf) return 0;
    for (int i = 0; i < b->symbol_count; i++)
        if (strcmp(b->symbols[i], name) == 0) return 1;
    return 0;
}

static int grep_one_file(const char *path, const char *pattern, char *out, size_t sz) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[2048];
    int lineno = 0;
    while (fgets(line, sizeof line, f)) {
        lineno++;
        if (strstr(line, pattern)) {
            if (strstr(line, "const char *pats[]") || strstr(line, "const char *gui_syms[]") || strstr(line, "const char *exec_syms[]"))
                continue;
            size_t L = strlen(line);
            while (L > 0 && (line[L-1] == '\n' || line[L-1] == '\r')) line[--L] = 0;
            char *p = line;
            while (*p == ' ' || *p == '\t') p++;
            if (strlen(p) > 110) p[110] = 0;
            snprintf(out, sz, "%s:%d  %s", path, lineno, p);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

static int scan_for_pattern(const char *proj, const char *pattern, char *out, size_t sz, int max_hits) {
    int hits = 0;
    const char *scan_dirs[] = {"src", "engine", "lib", "gui", "core", "app", "."};
    int ndirs = 7;
    for (int di = 0; di < ndirs && hits < max_hits; di++) {
        char dpath[1024];
        snprintf(dpath, sizeof dpath, "%s/%s", proj, scan_dirs[di]);
        DIR *d = opendir(dpath);
        if (!d) continue;
        struct dirent *de;
        while ((de = readdir(d)) && hits < max_hits) {
            if (de->d_name[0] == '.') continue;
            size_t L = strlen(de->d_name);
            if (L < 3) continue;
            if (strcmp(de->d_name + L - 2, ".c") != 0 &&
                strcmp(de->d_name + L - 2, ".h") != 0 &&
                strcmp(de->d_name + L - 3, ".py") != 0 &&
                strcmp(de->d_name + L - 3, ".rs") != 0 &&
                strcmp(de->d_name + L - 3, ".js") != 0) continue;
            char fp[2048];
            snprintf(fp, sizeof fp, "%s/%s", dpath, de->d_name);
            char buf[512];
            if (grep_one_file(fp, pattern, buf, sizeof buf)) {
                const char *shown = buf;
                size_t plen = strlen(proj);
                if (strncmp(buf, proj, plen) == 0 && buf[plen] == '/') shown = buf + plen + 1;
                if (hits > 0) strncat(out, "\n                   ", sz - strlen(out) - 1);
                strncat(out, shown, sz - strlen(out) - 1);
                hits++;
            }
        }
        closedir(d);
    }
    return hits;
}

static int in_path(const char *name) {
    const char *path = getenv("PATH");
    if (!path) return 0;
    char buf[8192]; snprintf(buf, sizeof buf, "%s", path);
    char *save = NULL;
    char *tok = strtok_r(buf, ":", &save);
    while (tok) {
        char full[1024];
        snprintf(full, sizeof full, "%s/%s", tok, name);
        if (access(full, X_OK) == 0) return 1;
        tok = strtok_r(NULL, ":", &save);
    }
    return 0;
}

static int package_installed(const char *name) {
    FILE *f = fopen("/var/lib/dpkg/status", "r");
    if (!f) return 0;
    char line[1024];
    int found = 0;
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "Package: ", 9) == 0) {
            char pkg[256];
            snprintf(pkg, sizeof pkg, "%.*s", (int)strcspn(line+9, "\n\r"), line+9);
            if (strcasecmp(pkg, name) == 0) { found = 1; break; }
        }
    }
    fclose(f);
    return found;
}

static int find_desktop_entry(const char *name, char *out, size_t sz) {
    const char *dirs[] = {"/usr/share/applications", "/usr/local/share/applications"};
    for (int i = 0; i < 2; i++) {
        char p[1024]; snprintf(p, sizeof p, "%s/%s.desktop", dirs[i], name);
        if (access(p, R_OK) == 0) { snprintf(out, sz, "%s", p); return 1; }
    }
    const char *home = getenv("HOME");
    if (home) {
        char p[1024]; snprintf(p, sizeof p, "%s/.local/share/applications/%s.desktop", home, name);
        if (access(p, R_OK) == 0) { snprintf(out, sz, "%s", p); return 1; }
    }
    return 0;
}

static int find_icon(const char *name, char *out, size_t sz) {
    const char *bases[] = {"/usr/share/icons", "/usr/local/share/icons"};
    for (int i = 0; i < 2; i++) {
        char p[1024];
        snprintf(p, sizeof p, "%s/hicolor/scalable/apps/%s.svg", bases[i], name);
        if (access(p, R_OK) == 0) { snprintf(out, sz, "%s", p); return 1; }
        snprintf(p, sizeof p, "%s/hicolor/48x48/apps/%s.png", bases[i], name);
        if (access(p, R_OK) == 0) { snprintf(out, sz, "%s", p); return 1; }
    }
    const char *home = getenv("HOME");
    if (home) {
        char p[1024];
        snprintf(p, sizeof p, "%s/.local/share/icons/hicolor/scalable/apps/%s.svg", home, name);
        if (access(p, R_OK) == 0) { snprintf(out, sz, "%s", p); return 1; }
    }
    return 0;
}

static void test_execution(const char *binary, char *out, size_t sz) {
    int pipefd[2];
    if (pipe(pipefd) != 0) { snprintf(out, sz, "Failed to create pipe"); return; }
    fcntl(pipefd[0], F_SETFL, O_NONBLOCK);

    pid_t pid = fork();
    if (pid < 0) { close(pipefd[0]); close(pipefd[1]); snprintf(out, sz, "fork failed"); return; }
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[1]);
        execl(binary, binary, (char*)NULL);
        _exit(127);
    }

    close(pipefd[1]);
    int status = 0;
    int exited = 0;
    time_t start = time(NULL);

    while (time(NULL) - start < 5) {
        pid_t w = waitpid(pid, &status, WNOHANG);
        if (w == pid) { exited = 1; break; }
        usleep(100000);
    }

    char err_buf[2048];
    ssize_t n = read(pipefd[0], err_buf, sizeof(err_buf) - 1);
    if (n > 0) err_buf[n] = 0; else err_buf[0] = 0;
    close(pipefd[0]);

    if (!exited) {
        kill(pid, SIGKILL);
        waitpid(pid, &status, 0);
        snprintf(out, sz, "PROVEN: Survived 5s (GUI/Daemon), killed");
    } else {
        int code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        if (code == 127) snprintf(out, sz, "FAILED: exec failed (missing interpreter/lib)");
        else if (code == 0) snprintf(out, sz, "PROVEN: exited cleanly (CLI)");
        else {
            char *nl = strchr(err_buf, '\n'); if (nl) *nl = 0;
            snprintf(out, sz, "FAILED: exit %d - %.180s", code, err_buf);
        }
    }
}

void interrogate_project(ProjectDetail *d) {
    d->qa_count = 0;
    char buf[1024];

    /* 1. Build tools */
    snprintf(buf, sizeof buf, "%s", d->build_desc[0] ? d->build_desc : "Unknown");
    buf[strcspn(buf, "\n")] = 0;
    add_qa(d, "Build Tools:", buf);

    /* 2. Date of build */
    if (d->has_binary) {
        time_t t = (time_t)d->binary.mtime_sec;
        struct tm *tm = localtime(&t);
        snprintf(buf, sizeof buf, "%04d-%02d-%02d %02d:%02d",
                 tm->tm_year+1900, tm->tm_mon+1, tm->tm_mday, tm->tm_hour, tm->tm_min);
    } else {
        snprintf(buf, sizeof buf, "No compiled binary found");
    }
    add_qa(d, "Date of Build:", buf);

    /* 3. Owner */
    struct stat st;
    if (stat(d->path, &st) == 0) {
        struct passwd *pw = getpwuid(st.st_uid);
        if (pw) snprintf(buf, sizeof buf, "%s (UID %d)", pw->pw_name, st.st_uid);
        else snprintf(buf, sizeof buf, "UID %d", st.st_uid);
    } else {
        snprintf(buf, sizeof buf, "Unknown");
    }
    add_qa(d, "Owner:", buf);

    /* 4. License */
    {
        char lic[512] = "Unknown";
        const char *files[] = {"LICENSE", "LICENSE.md", "COPYING", "README.md", "docs/README.md", "docs/ABOUT.md"};
        for (int i = 0; i < 6; i++) {
            char p[1024]; snprintf(p, sizeof p, "%s/%s", d->path, files[i]);
            FILE *f = fopen(p, "r"); if (!f) continue;
            char b[8192]; size_t n = fread(b, 1, sizeof b - 1, f); fclose(f);
            b[n] = 0;
            if (strstr(b, "MayuuniX Open Licence") || strstr(b, "MayuuniX Open License") || strstr(b, "MayuuniX")) {
                snprintf(lic, sizeof lic, "MayuuniX Open Licence"); break;
            }
            if (strstr(b, "MIT")) { snprintf(lic, sizeof lic, "MIT"); break; }
            if (strstr(b, "GPL")) { snprintf(lic, sizeof lic, "GPL"); break; }
            if (strstr(b, "Apache")) { snprintf(lic, sizeof lic, "Apache"); break; }
            if (strstr(b, "Proprietary") || strstr(b, "All rights reserved")) { snprintf(lic, sizeof lic, "Proprietary"); break; }
        }
        add_qa(d, "License:", lic);
    }

    /* 5. Department */
    if (strstr(d->path, "mayuunix") || strstr(d->path, "MayuuniX")) snprintf(buf, sizeof buf, "MayuuniX Frame");
    else {
        char tmp[4096]; snprintf(tmp, sizeof tmp, "%s", d->path);
        char *slash = strrchr(tmp, '/'); if (slash) *slash = 0;
        slash = strrchr(tmp, '/'); if (slash) slash++;
        if (slash && *slash) snprintf(buf, sizeof buf, "%s", slash);
        else snprintf(buf, sizeof buf, "Root");
    }
    add_qa(d, "Department:", buf);

    /* 6. Primary language */
    snprintf(buf, sizeof buf, "%s", d->counts.primary_language);
    add_qa(d, "Primary Language:", buf);

    /* 7. GUI type */
    if (d->has_binary && strstr(d->binary.gui, "GTK")) snprintf(buf, sizeof buf, "Native GTK3 (C)");
    else if (d->has_binary && strstr(d->binary.gui, "Qt")) snprintf(buf, sizeof buf, "Native Qt");
    else if (d->has_binary && strstr(d->binary.gui, "X11")) snprintf(buf, sizeof buf, "Native X11 (C)");
    else if (d->has_binary && strstr(d->binary.gui, "Console")) snprintf(buf, sizeof buf, "CLI / Headless");
    else snprintf(buf, sizeof buf, "CLI / Headless");
    add_qa(d, "GUI / UI Type:", buf);

    /* 8. Entry points */
    {
        buf[0] = 0;
        int h = scan_for_pattern(d->path, "int main(", buf, sizeof buf, 3);
        if (h == 0) {
            if (d->has_binary && bin_has_symbol(&d->binary, "main"))
                snprintf(buf, sizeof buf, "main() symbol exported in binary");
            else
                snprintf(buf, sizeof buf, "Not found in source or binary");
        }
        add_qa(d, "Entry Points:", buf);
    }

    /* 9. GUI Points */
    {
        char acc[1024]; acc[0] = 0;
        int total = 0;
        const char *pats[] = {"gtk_init(", "gtk_window_new(", "gtk_main()", "gtk_application_new(", "XOpenDisplay(", "QApplication"};
        for (int i = 0; i < 6; i++) {
            if (scan_for_pattern(d->path, pats[i], acc, sizeof acc, 1)) total++;
        }
        if (total == 0) {
            if (d->has_binary && bin_has_symbol(&d->binary, "XOpenDisplay")) snprintf(buf, sizeof buf, "XOpenDisplay (imported)");
            else if (d->has_binary && bin_has_symbol(&d->binary, "gtk_init")) snprintf(buf, sizeof buf, "gtk_init (imported)");
            else snprintf(buf, sizeof buf, "No GUI init calls found");
        } else snprintf(buf, sizeof buf, "%s", acc);
        add_qa(d, "GUI Points:", buf);
    }

    /* 10. Fork/Exec Points */
    {
        char acc[1024]; acc[0] = 0;
        int total = 0;
        const char *pats[] = {"fork(", "popen(", "system(", "g_spawn", "execv", "execl", "posix_spawn"};
        for (int i = 0; i < 7; i++) {
            if (scan_for_pattern(d->path, pats[i], acc, sizeof acc, 1)) total++;
        }
        if (total == 0) {
            if (d->has_binary) {
                int hits = 0; acc[0] = 0;
                if (bin_has_symbol(&d->binary, "fork")) { strcat(acc, "fork, "); hits++; }
                if (bin_has_symbol(&d->binary, "execl")) { strcat(acc, "execl, "); hits++; }
                if (bin_has_symbol(&d->binary, "system")) { strcat(acc, "system, "); hits++; }
                if (hits > 0) { acc[strlen(acc)-2] = 0; snprintf(buf, sizeof buf, "%s (imported)", acc); }
                else snprintf(buf, sizeof buf, "None found in binary imports");
            } else snprintf(buf, sizeof buf, "Unknown (no source and no binary)");
        } else snprintf(buf, sizeof buf, "%s", acc);
        add_qa(d, "Fork / Exec Points:", buf);
    }

    /* 11. Installation state */
    {
        char state[512] = "";
        if (d->has_binary) {
            strncat(state, "Built binary exists", sizeof state - strlen(state) - 1);
            if (in_path(d->name)) strncat(state, " | In PATH", sizeof state - strlen(state) - 1);
            if (package_installed(d->name)) strncat(state, " | dpkg installed", sizeof state - strlen(state) - 1);
        } else {
            snprintf(state, sizeof state, "Source only - not built, not installed");
        }
        add_qa(d, "Installation State:", state);
    }

    /* 12. Desktop entry */
    {
        char p[1024];
        if (find_desktop_entry(d->name, p, sizeof p)) add_qa(d, "Desktop Entry:", p);
        else {
            char local[1024];
            snprintf(local, sizeof local, "%s/desktop/%s.desktop", d->path, d->name);
            if (access(local, F_OK) == 0) snprintf(p, sizeof p, "Local: %s", local);
            else snprintf(p, sizeof p, "None found (not registered)");
            add_qa(d, "Desktop Entry:", p);
        }
    }

    /* 13. Icon */
    {
        char p[1024];
        if (find_icon(d->name, p, sizeof p)) add_qa(d, "Icon:", p);
        else {
            char local[1024];
            int found = 0;
            const char *exts[] = {".svg", ".png", ".xpm"};
            for (int i=0; i<3; i++) {
                snprintf(local, sizeof local, "%s/icons/%s%s", d->path, d->name, exts[i]);
                if (access(local, F_OK) == 0) { snprintf(p, sizeof p, "Local: %s", local); found = 1; break; }
                snprintf(local, sizeof local, "%s/%s%s", d->path, d->name, exts[i]);
                if (access(local, F_OK) == 0) { snprintf(p, sizeof p, "Local: %s", local); found = 1; break; }
            }
            if (!found) snprintf(p, sizeof p, "None found");
            add_qa(d, "Icon:", p);
        }
    }

    /* 14. Can it run (Real execution test) */
    {
        if (d->has_binary) {
            struct stat bst;
            if (stat(d->binary_path, &bst) != 0) snprintf(buf, sizeof buf, "No - binary missing");
            else if (!(bst.st_mode & S_IXUSR)) snprintf(buf, sizeof buf, "No - not executable");
            else test_execution(d->binary_path, buf, sizeof buf);
        } else {
            snprintf(buf, sizeof buf, "No - no binary exists");
        }
        add_qa(d, "Can it Run? (5s test)", buf);
    }

    /* 15. Data storage */
    {
        char state[512] = "None detected";
        const char *dbs[] = {".sqlite", ".db", ".jsonl", ".tsv"};
        int found = 0;
        for (int i = 0; i < 4; i++) {
            char cmd[1024];
            snprintf(cmd, sizeof cmd, "find '%s' -maxdepth 3 -type f -name '*%s' 2>/dev/null | head -1", d->path, dbs[i]);
            FILE *f = popen(cmd, "r");
            if (f) {
                char line[1024];
                if (fgets(line, sizeof line, f)) {
                    line[strcspn(line, "\n")] = 0;
                    if (!found) snprintf(state, sizeof state, "%s", line);
                    found++;
                }
                pclose(f);
            }
        }
        if (found == 0) snprintf(buf, sizeof buf, "None detected");
        else snprintf(buf, sizeof buf, "%s", state);
        add_qa(d, "Data Storage:", buf);
    }

    /* 16. Dependencies */
    if (d->has_binary) {
        snprintf(buf, sizeof buf, "%d libs:", d->binary.needed_count);
        for (int i = 0; i < d->binary.needed_count && strlen(buf) < 900; i++) {
            strncat(buf, " ", sizeof(buf) - strlen(buf) - 1);
            strncat(buf, d->binary.needed[i], sizeof(buf) - strlen(buf) - 1);
        }
    } else {
        snprintf(buf, sizeof buf, "No binary dependencies");
    }
    add_qa(d, "Dependencies / Libs:", buf);

    /* 17. Function count */
    if (d->has_binary) snprintf(buf, sizeof buf, "%d exported functions", d->binary.symbol_count);
    else snprintf(buf, sizeof buf, "N/A (no binary)");
    add_qa(d, "Function Count:", buf);

    /* 18. Other apps needed */
    if (d->has_binary) {
        int found = 0; char deps[512] = "";
        for (int i = 0; i < d->binary.needed_count; i++) {
            if (strstr(d->binary.needed[i], "sqlite")) { strcat(deps, "SQLite "); found = 1; }
            if (strstr(d->binary.needed[i], "curl")) { strcat(deps, "cURL "); found = 1; }
            if (strstr(d->binary.needed[i], "archive")) { strcat(deps, "libarchive "); found = 1; }
            if (strstr(d->binary.needed[i], "python")) { strcat(deps, "Python "); found = 1; }
            if (strstr(d->binary.needed[i], "ssl")) { strcat(deps, "OpenSSL "); found = 1; }
        }
        if (found) snprintf(buf, sizeof buf, "Yes (%s)", deps);
        else snprintf(buf, sizeof buf, "None apparent from dynamic links");
    } else {
        snprintf(buf, sizeof buf, "Unknown (no binary)");
    }
    add_qa(d, "Other Apps Needed:", buf);

    /* 19. AI / Training Data Detection */
    {
        char hits[4096] = "";
        int found = 0;
        
        /* 1. Scan current project */
        char cmd[2048];
        snprintf(cmd, sizeof cmd, "find '%s' -maxdepth 4 -type f \\( -name '*.jsonl' -o -name '*.parquet' -o -name '*.safetensors' -o -name '*.gguf' -o -name '*.tok' -o -name '*.vec' -o -name '*.db' -o -name '*.sqlite' -o -name '*.bin' \\) 2>/dev/null | head -5", d->path);
        FILE *f = popen(cmd, "r");
        if (f) {
            char line[1024];
            while (fgets(line, sizeof line, f)) {
                line[strcspn(line, "\n")] = 0;
                strncat(hits, "[Project] ", sizeof(hits) - strlen(hits) - 1);
                strncat(hits, line, sizeof(hits) - strlen(hits) - 1);
                strncat(hits, "\n", sizeof(hits) - strlen(hits) - 1);
                found = 1;
            }
            pclose(f);
        }

        /* 2. Scan known MayuuniX ecosystem data stores */
        const char *home = getenv("HOME");
        if (home) {
            const char *known[] = {
                "RECALL/memory", "YuuDB", "forkstore", "forkrepo", 
                "mayuunix/tinydata", "mayuunix/sage", "mayuunix/universal-forge/modules/ai"
            };
            for (int i = 0; i < 7; i++) {
                char kp[1024];
                snprintf(kp, sizeof kp, "%s/%s", home, known[i]);
                struct stat st;
                if (stat(kp, &st) == 0 && S_ISDIR(st.st_mode)) {
                    strncat(hits, "[Global] ", sizeof(hits) - strlen(hits) - 1);
                    strncat(hits, kp, sizeof(hits) - strlen(hits) - 1);
                    strncat(hits, " (Structured Store)\n", sizeof(hits) - strlen(hits) - 1);
                    found = 1;
                }
            }
        }

        if (found) add_qa(d, "AI Training Data:", hits);
        else add_qa(d, "AI Training Data:", "No structured AI data detected.");
    }

    /* 20. Architecture */
    add_qa(d, "Architecture:", d->arch_verdict);
}
