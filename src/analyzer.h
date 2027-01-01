#ifndef ANALYZER_H
#define ANALYZER_H

/* Universal Analyzer engine contract.
 * Every face (GTK / X11 / CLI / web) uses this API and only this API. */

typedef enum {
    CONF_UNKNOWN = 0,
    CONF_NOT_CHECKED,
    CONF_INFERRED,
    CONF_CORRELATED,
    CONF_CONFIRMED
} Confidence;

typedef struct {
    const char *kind;
    const char *path;
    const char *detail;
    Confidence  confidence;
} Finding;

typedef void (*finding_cb)(const Finding *f, void *user);

typedef struct {
    const char *root;
    int         max_depth;
    finding_cb  on_finding;
    void       *user;
} ScanOpts;

int         analyzer_scan(const ScanOpts *opts);
const char *analyzer_confidence_name(Confidence c);

#endif
