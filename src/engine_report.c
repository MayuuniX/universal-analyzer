#include "engine_report.h"
#include "analyzer_projects.h"
#include "engine_systeminfo.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

int report_write(const char *root, const char *outfile) {
    if (!root || !outfile) return -1;
    FILE *f = fopen(outfile, "w");
    if (!f) return -1;

    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    char ts[64];
    strftime(ts, sizeof ts, "%Y-%m-%d %H:%M:%S", tm);

    fprintf(f, "# Universal Analyzer Report\n\n");
    fprintf(f, "Generated: %s\n", ts);
    fprintf(f, "Root:      %s\n\n", root);

    SysInfo si;
    sysinfo_get(&si);
    fprintf(f, "## System\n\n");
    fprintf(f, "  Hostname: %s\n", si.hostname);
    fprintf(f, "  Distro:   %s\n", si.distro[0] ? si.distro : "(unknown)");
    fprintf(f, "  Version:  %s\n", si.distro_version[0] ? si.distro_version : "(unknown)");
    fprintf(f, "  Kernel:   %s\n", si.kernel);
    fprintf(f, "  Arch:     %s\n", si.arch);
    fprintf(f, "  CPU:      %s\n", si.cpu_model[0] ? si.cpu_model : "(unknown)");
    fprintf(f, "  Cores:    %d\n", si.cpu_cores);
    fprintf(f, "  RAM:      %lu MB\n", si.ram_total_kb / 1024);
    fprintf(f, "  Desktop:  %s\n", si.desktop);
    fprintf(f, "  Session:  %s\n", si.session);
    fprintf(f, "  Init:     %s\n\n", si.init_sys);

    ProjectEntry buf[512];
    int n = analyzer_list_projects(root, buf, 512);
    if (n < 0) n = 0;

    unsigned long total_files = 0, total_source = 0;
    for (int i = 0; i < n; i++) {
        total_files += buf[i].file_count;
        total_source += buf[i].source_count;
    }

    fprintf(f, "## Summary\n\n");
    fprintf(f, "  Projects found:      %d\n", n);
    fprintf(f, "  Total files:         %lu\n", total_files);
    fprintf(f, "  Total source files:  %lu\n\n", total_source);

    fprintf(f, "## Projects\n\n");
    for (int i = 0; i < n; i++) {
        ProjectDetail d;
        if (analyzer_project_detail(buf[i].path, &d) != 0) continue;

        fprintf(f, "### %s\n\n", d.name);
        fprintf(f, "  Path:      %s\n", d.path);
        fprintf(f, "  Language:  %s\n", d.counts.primary_language);
        fprintf(f, "  Files:     %lu (source %lu, config %lu, doc %lu, image %lu, media %lu, archive %lu, binary %lu, data %lu, other %lu)\n",
                d.counts.total_files, d.counts.source, d.counts.config, d.counts.doc,
                d.counts.image, d.counts.media, d.counts.archive, d.counts.binary,
                d.counts.data, d.counts.other);
        fprintf(f, "  Directories: %lu\n", d.counts.total_dirs);
        fprintf(f, "  Size:      %llu bytes\n", (unsigned long long)d.counts.total_bytes);

        if (d.has_binary) {
            time_t bt = (time_t)d.binary.mtime_sec;
            struct tm *btm = localtime(&bt);
            fprintf(f, "  Binary:    %s\n", d.binary_path);
            fprintf(f, "             %d-bit %s %s, GUI: %s\n",
                    d.binary.class64 ? 64 : 32, d.binary.type,
                    d.binary.machine, d.binary.gui);
            fprintf(f, "             Built: %04d-%02d-%02d %02d:%02d, size %llu bytes\n",
                    btm->tm_year+1900, btm->tm_mon+1, btm->tm_mday,
                    btm->tm_hour, btm->tm_min,
                    (unsigned long long)d.binary.size);
            if (d.binary.needed_count > 0) {
                fprintf(f, "             Needs (%d): ", d.binary.needed_count);
                for (int k = 0; k < d.binary.needed_count; k++) {
                    if (k > 0) fprintf(f, ", ");
                    fprintf(f, "%s", d.binary.needed[k]);
                }
                fprintf(f, "\n");
            }
        }

        fprintf(f, "  Verdicts (overall: %s):\n",
                analyzer_confidence_name(d.overall));
        for (int j = 0; j < d.verdict_count; j++)
            fprintf(f, "    [%-12s] %s\n",
                    analyzer_confidence_name(d.verdicts[j].conf),
                    d.verdicts[j].text);
        fprintf(f, "\n");
    }

    fprintf(f, "## Notes\n\n");
    fprintf(f, "  · All findings are read-only observations; no target was modified.\n");
    fprintf(f, "  · Confidence levels: confirmed = directly observed;\n");
    fprintf(f, "    correlated = agreeing evidence; inferred = single soft signal;\n");
    fprintf(f, "    unknown = not enough evidence; not_checked = out of scope.\n");
    fclose(f);
    return 0;
}
