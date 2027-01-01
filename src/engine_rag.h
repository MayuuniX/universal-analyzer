#ifndef ENGINE_RAG_H
#define ENGINE_RAG_H
#include <stddef.h>
int rag_retrieve(const char *corpus_path, const char *query, char *out_context, size_t max_sz);
#endif
