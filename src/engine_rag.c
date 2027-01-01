#include "engine_rag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int has_keyword(const char *line, const char *query) {
    char q[512]; snprintf(q, sizeof q, "%s", query);
    for (char *p = q; *p; p++) *p = tolower(*p);
    
    // Very basic token matching (splits query by space)
    char *save = NULL;
    char *tok = strtok_r(q, " ,.?!", &save);
    int matches = 0;
    while (tok) {
        if (strlen(tok) > 3) { // Ignore small words like 'the', 'and'
            char lower_line[8192];
            snprintf(lower_line, sizeof lower_line, "%s", line);
            for (char *p = lower_line; *p; p++) *p = tolower(*p);
            if (strstr(lower_line, tok)) matches++;
        }
        tok = strtok_r(NULL, " ,.?!", &save);
    }
    return matches > 0;
}

int rag_retrieve(const char *corpus_path, const char *query, char *out_context, size_t max_sz) {
    out_context[0] = 0;
    FILE *f = fopen(corpus_path, "r");
    if (!f) return -1;

    char line[8192];
    int matches = 0;
    while (fgets(line, sizeof line, f) && matches < 3) { // Limit to 3 chunks to prevent context overflow
        if (has_keyword(line, query)) {
            strncat(out_context, line, max_sz - strlen(out_context) - 1);
            strncat(out_context, "\n", max_sz - strlen(out_context) - 1);
            matches++;
        }
    }
    fclose(f);
    return matches;
}
