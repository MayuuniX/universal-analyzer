#include "engine_harvest.h"
#include "scanlog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct { FILE *a; FILE *b; FILE *ai_index; FILE *ai_corpus; } HarvestOut;

static int mkdir_p(const char *path) {
    char tmp[4096]; snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') { *p = 0; mkdir(tmp, 0755); *p = '/'; }
    }
    mkdir(tmp, 0755);
    return 0;
}

static int is_ai_target(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    if (strstr(dot, ".jsonl") || strstr(dot, ".parquet") || strstr(dot, ".safetensors") ||
        strstr(dot, ".gguf") || strstr(dot, ".tok") || strstr(dot, ".vec") ||
        strstr(dot, ".db") || strstr(dot, ".sqlite")) return 1;
    return 0;
}

static int is_source_target(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot) return 0;
    if (strstr(dot, ".c") || strstr(dot, ".h") || strstr(dot, ".py") ||
        strstr(dot, ".rs") || strstr(dot, ".md") || strstr(dot, ".sh")) return 1;
    return 0;
}

static void json_escape(const char *in, char *out, size_t out_sz) {
    size_t j = 0;
    for (size_t i = 0; in[i] && j < out_sz - 2; i++) {
        if (in[i] == '"') { out[j++] = '\\'; out[j++] = '"'; }
        else if (in[i] == '\\') { out[j++] = '\\'; out[j++] = '\\'; }
        else if (in[i] == '\n') { out[j++] = '\\'; out[j++] = 'n'; }
        else if (in[i] == '\r') { out[j++] = '\\'; out[j++] = 'r'; }
        else if (in[i] == '\t') { out[j++] = '\\'; out[j++] = 't'; }
        else { out[j++] = in[i]; }
    }
    out[j] = 0;
}

static void chunk_source_file(const char *path, FILE *corpus) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[1024];
    char chunk[8192] = "";
    int lines = 0;
    
    while (fgets(line, sizeof line, f)) {
        strncat(chunk, line, sizeof(chunk) - strlen(chunk) - 1);
        lines++;
        if (lines >= 50) {
            char escaped[16384];
            json_escape(chunk, escaped, sizeof escaped);
            fprintf(corpus, "{\"source\":\"%s\",\"type\":\"code\",\"text\":\"%s\"}\n", path, escaped);
            chunk[0] = 0; lines = 0;
        }
    }
    if (lines > 0) {
        char escaped[16384];
        json_escape(chunk, escaped, sizeof escaped);
        fprintf(corpus, "{\"source\":\"%s\",\"type\":\"code\",\"text\":\"%s\"}\n", path, escaped);
    }
    fclose(f);
}

static void walk(const char *dir, HarvestOut *ho, int depth, int *count, harvest_progress_cb cb) {
    if (depth > 5) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (de->d_name[0] == '.') continue;
        char path[2048];
        snprintf(path, sizeof path, "%s/%s", dir, de->d_name);
        struct stat st;
        if (lstat(path, &st) != 0) continue;

        if (S_ISDIR(st.st_mode)) {
            walk(path, ho, depth + 1, count, cb);
        } else if (S_ISREG(st.st_mode)) {
            if (is_ai_target(de->d_name)) {
                fprintf(ho->ai_index, "%s\t%llu\tAI_DATA\n", path, (unsigned long long)st.st_size);
                (*count)++;
            } else if (is_source_target(de->d_name)) {
                chunk_source_file(path, ho->ai_corpus);
                (*count)++;
            }
            if (cb && (*count % 100 == 0)) {
                char status[128];
                snprintf(status, sizeof status, "Scanning %s... (%d files)", dir, *count);
                cb(*count, 5000, status);
            }
        }
    }
    closedir(d);
}

int harvest_system(char *msg, size_t msg_sz, harvest_progress_cb cb) {
    const char *home = getenv("HOME");
    if (!home) { snprintf(msg, msg_sz, "HOME not set"); return -1; }
    if (cb) cb(0, 5000, "Initializing AI & System harvest...");

    char dir_fork[1024], dir_forge[1024], dir_ai[1024], dir_guff[1024];
    snprintf(dir_fork,  sizeof dir_fork,  "%s/mayuunix/forkextractor/harvest", home);
    snprintf(dir_forge, sizeof dir_forge, "%s/mayuunix/universal-forge/modules/harvester/index", home);
    snprintf(dir_ai,    sizeof dir_ai,    "%s/mayuunix/universal-forge/modules/ai", home);
    snprintf(dir_guff,  sizeof dir_guff,  "%s/GUFF/datasets", home);
    
    mkdir_p(dir_fork); mkdir_p(dir_forge); mkdir_p(dir_ai); mkdir_p(dir_guff);

    char p_fork[1024], p_forge[1024], p_ai_idx[1024], p_ai_corpus[1024], p_guff_corpus[1024];
    snprintf(p_fork,        sizeof p_fork,        "%s/system-harvest.tsv", dir_fork);
    snprintf(p_forge,       sizeof p_forge,       "%s/system-harvest.tsv", dir_forge);
    snprintf(p_ai_idx,      sizeof p_ai_idx,      "%s/data-index.tsv", dir_ai);
    snprintf(p_ai_corpus,   sizeof p_ai_corpus,   "%s/corpus.jsonl", dir_ai);
    snprintf(p_guff_corpus, sizeof p_guff_corpus, "%s/mayuunix-corpus.jsonl", dir_guff);

    FILE *f_fork = fopen(p_fork, "w");
    FILE *f_forge = fopen(p_forge, "w");
    FILE *f_ai_idx = fopen(p_ai_idx, "w");
    FILE *f_ai_corpus = fopen(p_ai_corpus, "w");
    FILE *f_guff = fopen(p_guff_corpus, "w");
    
    if (!f_fork || !f_forge || !f_ai_idx || !f_ai_corpus || !f_guff) {
        snprintf(msg, msg_sz, "Failed to open output files");
        return -1;
    }

    fprintf(f_fork, "PATH\tSIZE\tTYPE\tNAME\tVERSION\n");
    fprintf(f_forge, "PATH\tSIZE\tTYPE\tNAME\tVERSION\n");
    fprintf(f_ai_idx, "PATH\tSIZE\tTYPE\n");

    HarvestOut ho = { f_fork, f_forge, f_ai_idx, f_ai_corpus };

    const char *roots[] = {
        "/usr/bin", "/usr/lib", "/usr/local/bin", "/usr/local/lib",
        "/opt", "/var/cache/apt/archives"
    };
    int count = 0;
    for (int i = 0; i < 6; i++) {
        if (cb) cb(count, 5000, roots[i]);
        walk(roots[i], &ho, 0, &count, cb);
    }

    /* Add home directory source code and AI data */
    if (cb) cb(count, 5000, "~/mayuunix (Source & AI data)");
    char home_may[1024];
    snprintf(home_may, sizeof home_may, "%s/mayuunix", home);
    walk(home_may, &ho, 0, &count, cb);

    if (cb) cb(count, 5000, "~/GUFF (Global AI Data)");
    char home_guff[1024];
    snprintf(home_guff, sizeof home_guff, "%s/GUFF", home);
    walk(home_guff, &ho, 0, &count, cb);

    fclose(f_fork); fclose(f_forge); fclose(f_ai_idx); fclose(f_ai_corpus);
    
    /* Reopen corpus to copy to GUFF */
    f_ai_corpus = fopen(p_ai_corpus, "r");
    char buf[4096];
    if (f_ai_corpus) {
        while (fgets(buf, sizeof buf, f_ai_corpus)) fputs(buf, f_guff);
        fclose(f_ai_corpus);
    }
    fclose(f_guff);

    if (cb) cb(count, count, "Done.");
    char logmsg[512];
    snprintf(logmsg, sizeof logmsg, "Harvested %d files. AI corpus generated.", count);
    scanlog_custom(logmsg);
    snprintf(msg, msg_sz, "%s", logmsg);
    return 0;
}
