#ifndef SYSMON_H
#define SYSMON_H

/* Reads /proc and returns the percentage used since the previous call.
 * First call returns 0. Safe to call from a GLib timeout. */
double sysmon_cpu_percent(void);

/* Returns memory used in kB and total in kB. */
void   sysmon_mem_used_total(unsigned long *used_kb, unsigned long *total_kb);

/* Returns 1 if any non-loopback interface reports operstate=up. */
int    sysmon_online(void);

#endif
