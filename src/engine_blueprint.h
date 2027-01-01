#ifndef ENGINE_BLUEPRINT_H
#define ENGINE_BLUEPRINT_H
#include <stdio.h>
#include "analyzer_projects.h"

#define BP_MAX_FINDINGS 16

typedef enum {
    BP_CONF_UNKNOWN = 0, BP_CONF_WEAK, BP_CONF_MODERATE, BP_CONF_STRONG, BP_CONF_CONFIRMED
} BpConfidence;

typedef enum {
    BP_SEV_INFO = 0, BP_SEV_LOW, BP_SEV_MEDIUM, BP_SEV_HIGH, BP_SEV_CRITICAL
} BpSeverity;

typedef struct {
    char id[16];
    char category[32];
    char claim[256];
    char evidence[512];
    char method[64];
    BpConfidence confidence;
    BpSeverity severity;
    char impact[256];
    char limitation[256];
    char recommendation[256];
    char verification[256];
} BpFinding;

typedef struct {
    char project_name[128];
    char executive_status[128];
    char coverage[64];
    char release_readiness[64];
    char critical_findings[64];
    char test_status[64];
    char app_verdict[512];
    BpFinding findings[BP_MAX_FINDINGS];
    int finding_count;
} BpReport;

void blueprint_generate(ProjectDetail *d, BpReport *report);
void blueprint_print_to(FILE *out, BpReport *report);
void blueprint_print(BpReport *report);

#endif
