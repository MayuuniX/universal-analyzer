#ifndef ENGINE_SYSTEM_H
#define ENGINE_SYSTEM_H
#define SYS_MAXPKG  4096
#define SYS_MAXAPP  1024
typedef struct {
    char name[64];
    char version[64];
    char description[512];
} SysPackage;
typedef struct {
    char name[128];
    char exec_line[512];
} SysApp;
int sys_scan_packages(SysPackage *out, int max);
int sys_scan_apps(SysApp *out, int max);
#endif
