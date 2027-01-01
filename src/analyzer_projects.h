#ifndef ANALYZER_PROJECTS_H
#define ANALYZER_PROJECTS_H
#include "analyzer.h"
#include "engine_binary.h"
#include <stdint.h>
#define A_PJ_MAXNAME    128
#define A_PJ_MAXPATH    4096
#define A_PJ_MAXVERDICT 32
#define A_PJ_LANG_COUNT 10

#define A_LANG_C      0
#define A_LANG_CPP    1
#define A_LANG_RUST   2
#define A_LANG_PYTHON 3
#define A_LANG_GO     4
#define A_LANG_JS     5
#define A_LANG_TS     6
#define A_LANG_SHELL  7
#define A_LANG_RUBY   8
#define A_LANG_JAVA   9
typedef struct {
    char          path[A_PJ_MAXPATH];
    char          name[A_PJ_MAXNAME];
    unsigned long file_count;
    unsigned long source_count;
} ProjectEntry;
typedef struct {
    unsigned long source, config, doc, image, media, archive, binary, data, other;
    unsigned long total_files, total_dirs;
    uint64_t      total_bytes;
    unsigned long lang_counts[A_PJ_LANG_COUNT];
    char          primary_language[32];
} ProjectCounts;
typedef struct { char text[256]; Confidence conf; } ProjectVerdict;
typedef struct {
    char question[128];
    char answer[1024];
} QAPair;

typedef struct {
    char           path[A_PJ_MAXPATH];
    char           name[A_PJ_MAXNAME];
    ProjectCounts  counts;
    ProjectVerdict verdicts[A_PJ_MAXVERDICT];
    int            verdict_count;
    Confidence     overall;
    int            has_binary;
    char           build_flags[256];
    char           arch_verdict[512];
    QAPair         interrogation[32];
    int            qa_count;
    char           build_desc[1024];
    char           sec_info[128];
    char           dep_tree[2048];
    char           binary_path[A_PJ_MAXPATH];
    BinaryInfo     binary;
} ProjectDetail;
int analyzer_list_projects(const char *root, ProjectEntry *out, int max);
int analyzer_project_detail(const char *path, ProjectDetail *out);
/* Scans multiple roots, dedup by path. */
int analyzer_list_projects_multi(const char *const *roots, int nroots,
                                  ProjectEntry *out, int max);

#endif
