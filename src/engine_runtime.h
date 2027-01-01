#ifndef ENGINE_RUNTIME_H
#define ENGINE_RUNTIME_H
#include <stddef.h>

/* Detects available AI runtimes (llamafile, llama-cli, ollama) */
const char *runtime_detect(void);
const char *model_detect(void);

/* Runs the model + adapter with a prompt, capturing output */
int runtime_infer(const char *runtime, const char *base_model, 
                  const char *adapter, const char *prompt, 
                  char *out_buf, size_t out_sz);
#endif
