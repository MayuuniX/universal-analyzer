#ifndef ENGINE_MEASURE_H
#define ENGINE_MEASURE_H
typedef struct {
    int      success;
    int      exit_code;
    int      killed;
    double   cpu_percent;
    unsigned long rss_peak_kb;
    double   duration_sec;
} MeasureResult;
int measure_run(const char *exe, int sample_seconds, MeasureResult *out);
#endif
