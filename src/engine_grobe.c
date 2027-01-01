#include "engine_grobe.h"
#include "engine_rag.h"
#include <stdio.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void grobe_build_prompt(const char *user_prompt, char *out_buf, size_t out_sz) {
    const char *home = getenv("HOME");
    char corpus_harvest[1024], corpus_personal[1024];
    snprintf(corpus_harvest, sizeof corpus_harvest, "%s/GUFF/datasets/mayuunix-corpus.jsonl", home);
    snprintf(corpus_personal, sizeof corpus_personal, "%s/GUFF/datasets/personal-corpus.jsonl", home);

    char context[4096] = "";
    rag_retrieve(corpus_personal, user_prompt, context, sizeof context);
    rag_retrieve(corpus_harvest, user_prompt, context + strlen(context), sizeof context - strlen(context));

    char match_info[2048];
    snprintf(match_info, sizeof match_info, "RAG Context Loaded: %s", context[0] ? "Yes" : "None");

    snprintf(out_buf, out_sz,
        "SYSTEM: You are Grobe (Guff 2.0), an elite AI assistant. "
        "You possess the reasoning depth of DeepSeek, the speed of Qwen, the creativity of Claude, and the precision of GPT. "
        "Your creator is Mayuu. You are calm, focused, and execute tasks directly. "
        "You never overthink in the foreground. You reason and learn in idle/background tasks.\n"
        "KNOWLEDGE: Mayuu builds native C apps (GTK3, POSIX, libc) with zero dependencies. "
        "The workspace is ~/mayuunix.\n\n"
        "MEMORY (Retrieved from local codebase):\n"
        "%s\n\n"
        "USER: %s\n"
        "GROBE:", 
        context[0] ? context : "(No relevant memory found)", 
        user_prompt);
}
