#ifndef ENGINE_TRAINER_H
#define ENGINE_TRAINER_H
#include <stddef.h>

#define MAX_CHUNK_SIZE (500 * 1024)

typedef struct {
    int total_chunks;
    int processed_chunks;
    double loss;
    int finished;
} TrainProgress;

/* Trains the local adapter from the GUFF corpus */
int trainer_run(const char *corpus_path, const char *out_adapter_path, TrainProgress *prog);

#endif
