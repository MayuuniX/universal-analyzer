#ifndef ENGINE_SYSTEMINFO_H
#define ENGINE_SYSTEMINFO_H
typedef struct {
    char hostname[256];
    char kernel[128];
    char arch[64];
    char distro[256];
    char distro_version[128];
    char cpu_model[256];
    int  cpu_cores;
    unsigned long ram_total_kb;
    unsigned long ram_free_kb;
    unsigned long disk_total_kb;
    unsigned long disk_free_kb;
    double uptime_sec;
    char desktop[64];
    char session[32];
    char init_sys[32];
} SysInfo;
int sysinfo_get(SysInfo *out);
const char *sysinfo_cpu_insn(void);
const char *sysinfo_short(const SysInfo *s, char *buf, int bufsz);
#endif
