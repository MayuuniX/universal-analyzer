#ifndef ENGINE_GUFF_H
#define ENGINE_GUFF_H
#include <stdint.h>

/* Tokenizer (BPE Stub) */
typedef struct {
    uint32_t vocab_size;
    char **vocab;
} GuffTokenizer;

/* Transformer Weights (Simplified) */
typedef struct {
    uint32_t n_layers;
    uint32_t n_heads;
    uint32_t d_model;
    float *wte; // Token embeddings
    float *wpe; // Position embeddings
} GuffModel;

/* Initialize a fresh, unlocked GUFF base model */
GuffModel *guff_model_init(uint32_t layers, uint32_t heads, uint32_t dim);

/* Save model to GGUF format for llamafile */
int guff_model_export_gguf(GuffModel *m, const char *out_path);

#endif
