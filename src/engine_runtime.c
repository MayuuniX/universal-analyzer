#include "engine_runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <glob.h>
#include <sys/wait.h>
#include <fcntl.h>

static char g_found_runtime[1024];
static char g_found_model[1024];

const char *runtime_detect(void) {
    g_found_runtime[0] = 0;
    const char *home = getenv("HOME");
    if (!home) return "None";

    glob_t g;
    char pattern[1024];
    snprintf(pattern, sizeof pattern, "%s/GUFF/bin/llamafile*", home);
    if (glob(pattern, GLOB_NOSORT, NULL, &g) == 0 && g.gl_pathc > 0) {
        for (size_t i = 0; i < g.gl_pathc; i++) {
            if (access(g.gl_pathv[i], X_OK) == 0) {
                snprintf(g_found_runtime, sizeof g_found_runtime, "%s", g.gl_pathv[i]);
                globfree(&g);
                return g_found_runtime;
            }
        }
        globfree(&g);
    }
    return "None";
}

const char *model_detect(void) {
    g_found_model[0] = 0;
    const char *home = getenv("HOME");
    if (!home) return "None";
    
    glob_t g;
    const char *patterns[] = {
        "~/GUFF/models/*.gguf",
        "~/Downloads/*.gguf",
        "~/Downloads/llama/*.gguf",
        NULL
    };

    for (int i = 0; patterns[i]; i++) {
        char expanded[1024];
        snprintf(expanded, sizeof expanded, "%s", patterns[i]);
        if (expanded[0] == '~') {
            char tmp[1024];
            snprintf(tmp, sizeof tmp, "%s%s", home, expanded + 1);
            snprintf(expanded, sizeof expanded, "%s", tmp);
        }
        
        if (glob(expanded, GLOB_NOSORT, NULL, &g) == 0 && g.gl_pathc > 0) {
            for (size_t j = 0; j < g.gl_pathc; j++) {
                if (strstr(g.gl_pathv[j], "guff-base.gguf")) continue;
                snprintf(g_found_model, sizeof g_found_model, "%s", g.gl_pathv[j]);
                globfree(&g);
                return g_found_model;
            }
            globfree(&g);
        }
    }
    return "None";
}

int runtime_infer(const char *runtime, const char *base_model, 
                  const char *adapter, const char *prompt, 
                  char *out_buf, size_t out_sz) {
    if (!runtime || strcmp(runtime, "None") == 0) {
        snprintf(out_buf, out_sz, "No runtime detected.");
        return -1;
    }

    int pipefd[2];
    if (pipe(pipefd) != 0) {
        snprintf(out_buf, out_sz, "Failed to create pipe.");
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        snprintf(out_buf, out_sz, "Failed to fork.");
        return -1;
    }

    if (pid == 0) {
        // Child process
        close(pipefd[0]); // Close read end
        dup2(pipefd[1], STDOUT_FILENO); // Redirect stdout to pipe
        dup2(pipefd[1], STDERR_FILENO); // Redirect stderr to pipe (to catch errors)
        close(pipefd[1]);

        if (base_model && strcmp(base_model, "None") != 0 && access(base_model, R_OK) == 0) {
            execl(runtime, runtime, "-m", base_model, "--cli", "-p", prompt, 
                  "--temp", "0.2", "--repeat-penalty", "1.15", "--repeat-last-n", "64", "-n", "256", (char*)NULL);
        } else {
            execl(runtime, runtime, "--cli", "-p", prompt, 
                  "--temp", "0.2", "--repeat-penalty", "1.15", "--repeat-last-n", "64", "-n", "256", (char*)NULL);
        }
        // If execl fails
        fprintf(stderr, "execl failed");
        _exit(1);
    }

    // Parent process
    close(pipefd[1]); // Close write end

    size_t total = 0;
    char buffer[1024];
    ssize_t n;

    // Read output from child
    while ((n = read(pipefd[0], buffer, sizeof(buffer) - 1)) > 0) {
        if (total + n < out_sz - 1) {
            memcpy(out_buf + total, buffer, n);
            total += n;
        }
    }
    out_buf[total] = 0;
    close(pipefd[0]);

    int status;
    waitpid(pid, &status, 0);

    // Filter out llama.cpp loading spam
    char cleaned[16384];
    cleaned[0] = 0;
    char *line = strtok(out_buf, "\n");
    while (line) {
        if (!strstr(line, "llama_model_loader") && 
            !strstr(line, "llm_load_tensors") && 
            !strstr(line, "system_info") &&
            !strstr(line, "llama_new_context")) {
            strncat(cleaned, line, sizeof(cleaned) - strlen(cleaned) - 1);
            strncat(cleaned, "\n", sizeof(cleaned) - strlen(cleaned) - 1);
        }
        line = strtok(NULL, "\n");
    }

    snprintf(out_buf, out_sz, "%s", cleaned);
    return 0;
}
