#include "engine_systeminfo.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/statvfs.h>
#include <stdlib.h>

static void detect_desktop(char *out, int n) {
    out[0] = 0;
    const char *de = getenv("XDG_CURRENT_DESKTOP");
    if (de && *de) {
        if (strstr(de, "GNOME") || strstr(de, "Unity")) snprintf(out, n, "GNOME");
        else if (strstr(de, "KDE") || strstr(de, "Plasma")) snprintf(out, n, "KDE Plasma");
        else if (strstr(de, "XFCE")) snprintf(out, n, "XFCE");
        else if (strstr(de, "LXQt")) snprintf(out, n, "LXQt");
        else if (strstr(de, "LXDE")) snprintf(out, n, "LXDE");
        else if (strstr(de, "MATE")) snprintf(out, n, "MATE");
        else if (strstr(de, "Cinnamon")) snprintf(out, n, "Cinnamon");
        else if (strstr(de, "Budgie")) snprintf(out, n, "Budgie");
        else if (strstr(de, "Enlightenment")) snprintf(out, n, "Enlightenment");
        else if (strstr(de, "TDE") || strstr(de, "Trinity")) snprintf(out, n, "Trinity (TDE)");
        else snprintf(out, n, "%s", de);
        return;
    }
    const char *ds = getenv("DESKTOP_SESSION");
    if (ds && *ds) { snprintf(out, n, "%s", ds); return; }
    snprintf(out, n, "unknown");
}

static void detect_session(char *out, int n) {
    const char *t = getenv("XDG_SESSION_TYPE");
    if (t && *t) { snprintf(out, n, "%s", t); return; }
    if (getenv("WAYLAND_DISPLAY")) snprintf(out, n, "wayland");
    else if (getenv("DISPLAY")) snprintf(out, n, "x11");
    else snprintf(out, n, "tty");
}

static void detect_init(char *out, int n) {
    out[0] = 0;
    FILE *f = fopen("/proc/1/comm", "r");
    if (f) {
        char buf[64] = {0};
        if (fgets(buf, sizeof buf, f)) {
            size_t L = strlen(buf);
            while (L > 0 && (buf[L-1]=='\n' || buf[L-1]=='\r')) buf[--L]=0;
            if (strcmp(buf, "systemd") == 0) snprintf(out, n, "systemd");
            else if (strcmp(buf, "runit") == 0) snprintf(out, n, "runit");
            else if (strcmp(buf, "openrc-init") == 0 || strcmp(buf, "openrc") == 0) snprintf(out, n, "openrc");
            else if (strcmp(buf, "init") == 0) {
                if (access("/run/runit", F_OK) == 0 || access("/etc/runit", F_OK) == 0)
                    snprintf(out, n, "runit");
                else if (access("/run/openrc", F_OK) == 0 || access("/sbin/rc-service", F_OK) == 0)
                    snprintf(out, n, "openrc");
                else
                    snprintf(out, n, "sysvinit/busybox");
            } else {
                snprintf(out, n, "%s", buf);
            }
        }
        fclose(f);
    }
    if (!*out) snprintf(out, n, "unknown");
}


static void read_os_release(char *name, int nlen, char *ver, int vlen) {
    name[0] = 0; ver[0] = 0;
    FILE *f = fopen("/etc/os-release", "r");
    if (!f) f = fopen("/usr/lib/os-release", "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "PRETTY_NAME=", 12) == 0) {
            char *v = line + 12;
            while (*v == '"' || *v == ' ') v++;
            size_t L = strlen(v);
            while (L > 0 && (v[L-1]=='\n'||v[L-1]=='"'||v[L-1]=='\r')) v[--L]=0;
            snprintf(name, nlen, "%s", v);
        } else if (strncmp(line, "VERSION_ID=", 11) == 0) {
            char *v = line + 11;
            while (*v == '"' || *v == ' ') v++;
            size_t L = strlen(v);
            while (L > 0 && (v[L-1]=='\n'||v[L-1]=='"'||v[L-1]=='\r')) v[--L]=0;
            snprintf(ver, vlen, "%s", v);
        }
    }
    fclose(f);
}

static void read_cpu_model(char *out, int n) {
    out[0] = 0;
    FILE *f = fopen("/proc/cpuinfo", "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "model name", 10) == 0) {
            char *c = strchr(line, ':');
            if (!c) continue;
            c++;
            while (*c == ' ' || *c == '\t') c++;
            size_t L = strlen(c);
            while (L > 0 && (c[L-1]=='\n'||c[L-1]=='\r')) c[--L]=0;
            snprintf(out, n, "%s", c);
            break;
        }
    }
    fclose(f);
}

static void read_mem(unsigned long *total, unsigned long *avail) {
    *total = 0; *avail = 0;
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f) return;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        sscanf(line, "MemTotal: %lu kB", total);
        sscanf(line, "MemAvailable: %lu kB", avail);
    }
    fclose(f);
}

static double read_uptime(void) {
    FILE *f = fopen("/proc/uptime", "r");
    if (!f) return 0;
    double up = 0, idle = 0;
    fscanf(f, "%lf %lf", &up, &idle);
    fclose(f);
    return up;
}


const char *sysinfo_cpu_insn(void) {
    static char flags[64] = "Unknown";
    FILE *f = fopen("/proc/cpuinfo", "r");
    if (!f) return flags;
    char line[2048];
    while (fgets(line, sizeof line, f)) {
        if (strncmp(line, "flags", 5) == 0) {
            if (strstr(line, " avx512f ")) snprintf(flags, sizeof flags, "AVX-512 (Best)");
            else if (strstr(line, " avx2 ")) snprintf(flags, sizeof flags, "AVX2 (Standard)");
            else if (strstr(line, " avx ")) snprintf(flags, sizeof flags, "AVX (Legacy)");
            else snprintf(flags, sizeof flags, "SSE (Basic)");
            break;
        }
    }
    fclose(f);
    return flags;
}

int sysinfo_get(SysInfo *out) {
    if (!out) return -1;
    memset(out, 0, sizeof *out);
    gethostname(out->hostname, sizeof out->hostname);
    struct utsname u;
    if (uname(&u) == 0) {
        snprintf(out->kernel, sizeof out->kernel, "%s", u.release);
        snprintf(out->arch,   sizeof out->arch,   "%s", u.machine);
    }
    read_os_release(out->distro, sizeof out->distro,
                    out->distro_version, sizeof out->distro_version);
    read_cpu_model(out->cpu_model, sizeof out->cpu_model);
    out->cpu_cores = (int)sysconf(_SC_NPROCESSORS_ONLN);
    read_mem(&out->ram_total_kb, &out->ram_free_kb);
    struct statvfs sv;
    if (statvfs("/", &sv) == 0) {
        out->disk_total_kb = (unsigned long)sv.f_blocks * sv.f_frsize / 1024;
        out->disk_free_kb  = (unsigned long)sv.f_bfree  * sv.f_frsize / 1024;
    }
    out->uptime_sec = read_uptime();
    detect_desktop(out->desktop, sizeof out->desktop);
    detect_session(out->session, sizeof out->session);
    detect_init(out->init_sys, sizeof out->init_sys);
    return 0;
}

const char *sysinfo_short(const SysInfo *s, char *buf, int bufsz) {
    snprintf(buf, bufsz, "%s · kernel %s · %d cores · %lu MB",
             s->distro[0] ? s->distro : "Unknown OS",
             s->kernel, s->cpu_cores, s->ram_total_kb / 1024);
    return buf;
}
