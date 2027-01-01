#ifndef ENGINE_REPORT_H
#define ENGINE_REPORT_H
/* Writes a full text report for all projects under root to outfile.
 * Format: Markdown-ish plain text, human readable, evidence-linked.
 * Returns 0 on success. */
int report_write(const char *root, const char *outfile);
#endif
