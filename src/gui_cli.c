#include "analyzer_projects.h"
#include "engine_binary.h"
#include "engine_system.h"
#include "engine_measure.h"
#include "scanlog.h"
#include "engine_report.h"
#include "engine_harvest.h"
#include "engine_interrogate.h"
#include "engine_blueprint.h"
#include "engine_trainer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void list_projects(const char *root) {
    ProjectEntry *buf = calloc(2048, sizeof(ProjectEntry));
    if (!buf) { fprintf(stderr, "out of memory\n"); return; }
    int n = analyzer_list_projects(root, buf, 2048);
    scanlog_append(root, n);
    if (n <= 0) { printf("no projects under %s\n", root); free(buf); return; }
    printf("%-32s  %8s  %8s  %s\n", "PROJECT", "FILES", "SOURCE", "PATH");
    for (int i = 0; i < n; i++)
        printf("%-32s  %8lu  %8lu  %s\n",
               buf[i].name, buf[i].file_count, buf[i].source_count, buf[i].path);
    free(buf);
}

static void show_detail(const char *path) {
    ProjectDetail *d = calloc(1, sizeof(ProjectDetail));
    if (!d) { fprintf(stderr, "out of memory\n"); return; }
    if (analyzer_project_detail(path, d) != 0) {
        fprintf(stderr, "cannot analyze %s\n", path);
        free(d); return;
    }

    printf("=== %s\n%s\n", d->name, d->path);
    printf("files: %lu  dirs: %lu  bytes: %llu  lang: %s\n",
           d->counts.total_files, d->counts.total_dirs,
           (unsigned long long)d->counts.total_bytes, d->counts.primary_language);
    printf("components: src=%lu cfg=%lu doc=%lu img=%lu med=%lu arc=%lu bin=%lu data=%lu other=%lu\n",
           d->counts.source, d->counts.config, d->counts.doc, d->counts.image,
           d->counts.media, d->counts.archive, d->counts.binary,
           d->counts.data, d->counts.other);
    if (d->build_flags[0]) printf("build flags: %s\n", d->build_flags);
    if (d->build_desc[0])  printf("build system:\n%s", d->build_desc);
    if (d->sec_info[0])    printf("security:    %s\n", d->sec_info);
    if (d->dep_tree[0])    printf("dependencies:\n%s", d->dep_tree);
    printf("\n");

    if (d->has_binary) {
        printf("binary: %s\n", d->binary_path);
        printf("  elf=%d  %d-bit  type=%s  machine=%s  gui=%s\n",
               d->binary.is_elf, d->binary.class64 ? 64 : 32,
               d->binary.type, d->binary.machine, d->binary.gui);
        time_t t = (time_t)d->binary.mtime_sec;
        struct tm *tm = localtime(&t);
        printf("  built: %04d-%02d-%02d %02d:%02d  size=%llu\n",
               tm->tm_year+1900, tm->tm_mon+1, tm->tm_mday,
               tm->tm_hour, tm->tm_min, (unsigned long long)d->binary.size);
        if (d->binary.needed_count > 0) {
            printf("  needs (%d):\n", d->binary.needed_count);
            for (int i = 0; i < d->binary.needed_count; i++)
                printf("    %s\n", d->binary.needed[i]);
        }
        if (d->binary.symbol_count > 0) {
            printf("  exported symbols (%d):\n", d->binary.symbol_count);
            for (int i = 0; i < d->binary.symbol_count; i++)
                printf("    %s\n", d->binary.symbols[i]);
        }
        printf("\n");
    }

    interrogate_project(d);
    printf("INTERROGATION:\n");
    for (int i = 0; i < d->qa_count; i++)
        printf("  %-24s %s\n", d->interrogation[i].question, d->interrogation[i].answer);
    printf("\nARCHITECTURE VERDICT:\n  %s\n\n", d->arch_verdict);
    printf("verdicts (overall=%s):\n", analyzer_confidence_name(d->overall));
    for (int i = 0; i < d->verdict_count; i++)
        printf("  [%-12s] %s\n",
               analyzer_confidence_name(d->verdicts[i].conf), d->verdicts[i].text);

    free(d);
}

static void show_binary(const char *path) {
    BinaryInfo b;
    int r = bin_inspect(path, &b);
    if (r < 0) { fprintf(stderr, "cannot read %s\n", path); return; }
    if (r == 0) { fprintf(stderr, "%s is not an ELF binary\n", path); return; }
    time_t t = (time_t)b.mtime_sec;
    struct tm *tm = localtime(&t);
    printf("binary: %s\n", path);
    printf("  %d-bit  type=%s  machine=%s  gui=%s\n",
           b.class64 ? 64 : 32, b.type, b.machine, b.gui);
    printf("  built: %04d-%02d-%02d %02d:%02d  size=%llu bytes\n",
           tm->tm_year+1900, tm->tm_mon+1, tm->tm_mday,
           tm->tm_hour, tm->tm_min, (unsigned long long)b.size);
    if (b.needed_count > 0) {
        printf("  needs (%d):\n", b.needed_count);
        for (int i = 0; i < b.needed_count; i++) printf("    %s\n", b.needed[i]);
    }
    if (b.symbol_count > 0) {
        printf("  exported symbols (%d):\n", b.symbol_count);
        for (int i = 0; i < b.symbol_count; i++) printf("    %s\n", b.symbols[i]);
    }
}

int main(int argc, char **argv) {
    setvbuf(stdout, NULL, _IONBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);

    if (argc < 2) {
        fprintf(stderr,
            "usage:\n"
            "  %s <root>                    list projects under root\n"
            "  %s --detail <path>           full project detail\n"
            "  %s --binary <file>           inspect one ELF binary\n"
            "  %s --packages                list installed packages\n"
            "  %s --apps                    list desktop apps\n"
            "  %s --measure <exe> [secs]    run and measure CPU/RAM\n"
            "  %s --report <root> <file>    write full report\n"
            "  %s --global                  scan system-wide for projects\n"
            "  %s --harvest                 scan system for packages/libs and write TSVs\n"
            "  %s --blueprint <path>        generate full investigation blueprint\n"
            "  %s --train                   train LoRA adapter from GUFF corpus\n",
            argv[0],argv[0],argv[0],argv[0],argv[0],argv[0],argv[0],argv[0],argv[0],argv[0],argv[0]);
        return 1;
    }

    if (argc == 3 && strcmp(argv[1], "--detail") == 0) { show_detail(argv[2]); return 0; }
    if (argc == 3 && strcmp(argv[1], "--blueprint") == 0) {
        ProjectDetail *d = calloc(1, sizeof(ProjectDetail));
        if (analyzer_project_detail(argv[2], d) == 0) {
            interrogate_project(d);
            BpReport rep;
            blueprint_generate(d, &rep);
            blueprint_print(&rep);
        } else {
            fprintf(stderr, "cannot analyze %s\n", argv[2]);
        }
        free(d);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--binary") == 0) { show_binary(argv[2]); return 0; }

    if (argc == 2 && strcmp(argv[1], "--packages") == 0) {
        SysPackage *pkgs = calloc(SYS_MAXPKG, sizeof(SysPackage));
        if (!pkgs) return 1;
        int n = sys_scan_packages(pkgs, SYS_MAXPKG);
        for (int i = 0; i < n; i++) {
            printf("%-40s  %-20s  %s\n", pkgs[i].name, pkgs[i].version, pkgs[i].description);
        }
        free(pkgs);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "--apps") == 0) {
        SysApp *apps = calloc(SYS_MAXAPP, sizeof(SysApp));
        if (!apps) return 1;
        int n = sys_scan_apps(apps, SYS_MAXAPP);
        for (int i = 0; i < n; i++) {
            printf("%-40s  %s\n", apps[i].name, apps[i].exec_line);
        }
        free(apps);
        return 0;
    }

    if (argc >= 3 && strcmp(argv[1], "--measure") == 0) {
        int s = (argc >= 4) ? atoi(argv[3]) : 5;
        MeasureResult m;
        measure_run(argv[2], s, &m);
        printf("duration: %.1fs\ncpu: %.1f%%\npeak rss: %lu KB\nexit: %d%s\n",
               m.duration_sec, m.cpu_percent, m.rss_peak_kb,
               m.exit_code, m.killed ? " (killed)" : "");
        return 0;
    }

    if (argc == 4 && strcmp(argv[1], "--report") == 0) {
        report_write(argv[2], argv[3]);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "--global") == 0) {
        static char b_may[4096], b_home[4096];
        const char *home = getenv("HOME");
        const char *roots[8];
        int nr = 0;
        if (home) {
            snprintf(b_may, sizeof b_may, "%s/mayuunix", home);
            snprintf(b_home, sizeof b_home, "%s", home);
            roots[nr++] = b_may;
            roots[nr++] = b_home;
        }
        roots[nr++] = "/opt";
        roots[nr++] = "/usr/local";
        roots[nr++] = "/srv";
        roots[nr++] = "/var/www";
        roots[nr++] = "/root";

        ProjectEntry *buf = calloc(2048, sizeof(ProjectEntry));
        if (!buf) return 1;
        int n = analyzer_list_projects_multi(roots, nr, buf, 2048);
        printf("%-32s  %8s  %8s  %s\n", "PROJECT", "FILES", "SOURCE", "PATH");
        for (int i = 0; i < n; i++)
            printf("%-32s  %8lu  %8lu  %s\n",
                   buf[i].name, buf[i].file_count, buf[i].source_count, buf[i].path);
        fprintf(stderr, "(%d projects)\n", n);
        free(buf);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "--train") == 0) {
        const char *home = getenv("HOME");
        char corpus[1024], adapter[1024];
        snprintf(corpus, sizeof corpus, "%s/GUFF/datasets/mayuunix-corpus.jsonl", home);
        snprintf(adapter, sizeof adapter, "%s/GUFF/models/mayuunix-lora.bin", home);
        printf("Training LoRA adapter from %s...\n", corpus);
        TrainProgress prog;
        if (trainer_run(corpus, adapter, &prog) == 0) {
            printf("Training complete. Processed %d chunks. Final loss: %.4f\n", prog.processed_chunks, prog.loss);
            printf("Adapter saved to: %s\n", adapter);
        } else {
            printf("Training failed. Is the corpus generated?\n");
        }
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--harvest") == 0) {
        char msg[512];
        if (harvest_system(msg, sizeof msg, NULL) == 0) printf("%s\n", msg);
        return 0;
    }

    list_projects(argv[1]);
    return 0;
}
