#ifndef SCANLOG_H
#define SCANLOG_H
/* Appends "YYYY-MM-DD HH:MM:SS  root=<path>  projects=<n>" to
 * ~/mayuunix/tinydata/universal-analyzer.log if tinydata exists,
 * else ~/.mayuunix-scan-logs/universal-analyzer.log. */
int scanlog_append(const char *root, int project_count);
void scanlog_custom(const char *msg);
#endif
