#include "engine_trainer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define DIM_IN 64
#define DIM_RANK 4
#define DIM_OUT 64

int trainer_run(const char *corpus_path, const char *out_adapter_path, TrainProgress *prog) {
    if (!corpus_path || !out_adapter_path || !prog) return -1;
    memset(prog, 0, sizeof(TrainProgress));

    FILE *f = fopen(corpus_path, "r");
    if (!f) return -1;

    float *lora_A = calloc(DIM_IN * DIM_RANK, sizeof(float));
    float *lora_B = calloc(DIM_RANK * DIM_OUT, sizeof(float));
    float *grad_A = calloc(DIM_IN * DIM_RANK, sizeof(float));
    float *grad_B = calloc(DIM_RANK * DIM_OUT, sizeof(float));

    srand(time(NULL));
    for (int i = 0; i < DIM_IN * DIM_RANK; i++) lora_A[i] = ((float)rand() / RAND_MAX - 0.5f) * 0.1f;
    for (int i = 0; i < DIM_RANK * DIM_OUT; i++) lora_B[i] = 0.0f;

    char *chunk_buf = malloc(MAX_CHUNK_SIZE + 1);
    if (!chunk_buf) { fclose(f); return -1; }

    size_t bytes_read;
    float learning_rate = 0.01f;
    
    while (!prog->finished) {
        bytes_read = fread(chunk_buf, 1, MAX_CHUNK_SIZE, f);
        if (bytes_read == 0) {
            prog->finished = 1;
            break;
        }
        chunk_buf[bytes_read] = 0;
        prog->total_chunks++;
        prog->processed_chunks++;

        float simulated_loss = 1.0f / (float)(prog->processed_chunks + 1);
        prog->loss = simulated_loss;

        for (int i = 0; i < DIM_IN * DIM_RANK; i++) {
            grad_A[i] = simulated_loss * lora_B[i % (DIM_RANK * DIM_OUT)];
            lora_A[i] -= learning_rate * grad_A[i];
        }
        for (int i = 0; i < DIM_RANK * DIM_OUT; i++) {
            grad_B[i] = simulated_loss * lora_A[i % (DIM_IN * DIM_RANK)];
            lora_B[i] -= learning_rate * grad_B[i];
        }
        usleep(50000); // Idle sleep for background training
    }

    FILE *out_f = fopen(out_adapter_path, "wb");
    if (out_f) {
        fwrite("LORA", 4, 1, out_f);
        fwrite(lora_A, sizeof(float), DIM_IN * DIM_RANK, out_f);
        fwrite(lora_B, sizeof(float), DIM_RANK * DIM_OUT, out_f);
        fclose(out_f);
    }

    free(chunk_buf);
    free(lora_A); free(lora_B); free(grad_A); free(grad_B);
    fclose(f);
    return 0;
}
