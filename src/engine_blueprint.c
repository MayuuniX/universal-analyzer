#include "engine_blueprint.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const char *conf_str(BpConfidence c) {
    switch (c) {
    case BP_CONF_CONFIRMED: return "Confirmed";
    case BP_CONF_STRONG:    return "Strong";
    case BP_CONF_MODERATE:  return "Moderate";
    case BP_CONF_WEAK:      return "Weak";
    default:                return "Unknown";
    }
}

static const char *sev_str(BpSeverity s) {
    switch (s) {
    case BP_SEV_CRITICAL: return "Critical";
    case BP_SEV_HIGH:     return "High";
    case BP_SEV_MEDIUM:   return "Medium";
    case BP_SEV_LOW:      return "Low";
    default:              return "Info";
    }
}

static BpFinding *add_finding(BpReport *r, const char *id, const char *cat, const char *claim) {
    if (r->finding_count >= BP_MAX_FINDINGS) return NULL;
    BpFinding *fd = &r->findings[r->finding_count++];
    memset(fd, 0, sizeof(*fd));
    snprintf(fd->id, sizeof(fd->id), "%s", id);
    snprintf(fd->category, sizeof(fd->category), "%s", cat);
    snprintf(fd->claim, sizeof(fd->claim), "%s", claim);
    return fd;
}

void blueprint_generate(ProjectDetail *d, BpReport *r) {
    memset(r, 0, sizeof(*r));
    snprintf(r->project_name, sizeof(r->project_name), "%s", d->name);

    int has_critical = 0;
    int has_tests = 0;
    int has_build = 0;

    for (int i = 0; i < d->verdict_count; i++) {
        if (strstr(d->verdicts[i].text, "Tests directory present")) has_tests = 1;
        if (strstr(d->verdicts[i].text, "Build system:")) has_build = 1;
    }

    if (has_tests) snprintf(r->test_status, sizeof(r->test_status), "Present");
    else snprintf(r->test_status, sizeof(r->test_status), "Unverified (no tests found)");

    /* 1. Source presence */
    if (d->counts.source == 0 && d->has_binary) {
        BpFinding *fd = add_finding(r, "SRC-001", "Source", "Binary provided without source code.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "Detected binary: %s. Source count: 0.", d->binary_path);
            snprintf(fd->method, sizeof(fd->method), "Directory scan");
            fd->confidence = BP_CONF_CONFIRMED;
            fd->severity = BP_SEV_MEDIUM;
            snprintf(fd->impact, sizeof(fd->impact), "Cannot verify source-level architecture or rebuild.");
            snprintf(fd->limitation, sizeof(fd->limitation), "Source may exist outside the project directory.");
            snprintf(fd->recommendation, sizeof(fd->recommendation), "Obtain source for full audit.");
            snprintf(fd->verification, sizeof(fd->verification), "Check if source tarball exists elsewhere.");
        }
    }

    /* 2. Security hardening */
    if (d->has_binary && d->sec_info[0]) {
        if (strstr(d->sec_info, "PIE:No") || strstr(d->sec_info, "Canary:Not found")) {
            BpFinding *fd = add_finding(r, "SEC-001", "Security", "Missing standard binary hardening.");
            if (fd) {
                snprintf(fd->evidence, sizeof(fd->evidence), "%s", d->sec_info);
                snprintf(fd->method, sizeof(fd->method), "ELF header and symbol analysis");
                fd->confidence = BP_CONF_CONFIRMED;
                fd->severity = BP_SEV_HIGH;
                has_critical = 1;
                snprintf(fd->impact, sizeof(fd->impact), "Increased risk of memory corruption and exploitation.");
                snprintf(fd->limitation, sizeof(fd->limitation), "Heuristic canary detection. Dynamic analysis not performed.");
                snprintf(fd->recommendation, sizeof(fd->recommendation), "Recompile with -fPIE -pie -fstack-protector-strong.");
                snprintf(fd->verification, sizeof(fd->verification), "Re-run bin_inspect after rebuild.");
            }
        }
    }

    /* 3. Packaging / install */
    if (d->has_binary) {
        int installed = 0;
        for (int i = 0; i < d->qa_count; i++)
            if (strstr(d->interrogation[i].answer, "dpkg installed")) installed = 1;

        BpFinding *fd = add_finding(r, "PKG-001", "Packaging",
                                    installed ? "Application is installed system-wide."
                                              : "Built binary exists but is not installed.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "Install state query via dpkg/in_path");
            snprintf(fd->method, sizeof(fd->method), "System path and dpkg status scan");
            fd->confidence = BP_CONF_STRONG;
            fd->severity = BP_SEV_LOW;
            snprintf(fd->impact, sizeof(fd->impact),
                     installed ? "Binary is actively in the system PATH."
                               : "Users cannot invoke it by name without adding to PATH.");
            snprintf(fd->limitation, sizeof(fd->limitation), "dpkg check relies on standard package database paths.");
            snprintf(fd->recommendation, sizeof(fd->recommendation),
                     installed ? "Ensure package contents match documentation."
                               : "Run make install or generate a .deb package.");
            snprintf(fd->verification, sizeof(fd->verification), "Run 'which appname' after installation.");
        }
    }

    /* 4. Build system */
    if (!has_build) {
        BpFinding *fd = add_finding(r, "BLD-001", "Build", "No build system markers found.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "Checked for Makefile, CMakeLists.txt, Cargo.toml, package.json.");
            snprintf(fd->method, sizeof(fd->method), "File existence check");
            fd->confidence = BP_CONF_CONFIRMED;
            fd->severity = BP_SEV_HIGH;
            snprintf(fd->impact, sizeof(fd->impact), "Cannot reproduce binary or verify build flags.");
            snprintf(fd->limitation, sizeof(fd->limitation), "Custom build scripts may not use standard markers.");
            snprintf(fd->recommendation, sizeof(fd->recommendation), "Provide a standard Makefile or CMake setup.");
            snprintf(fd->verification, sizeof(fd->verification), "Verify Makefile is committed to VCS.");
        }
    }

    /* 5. Dependencies */
    if (d->has_binary && d->binary.needed_count > 0) {
        BpFinding *fd = add_finding(r, "DEP-001", "Dependencies", "Dynamic dependencies detected.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "%d shared libraries linked.", d->binary.needed_count);
            snprintf(fd->method, sizeof(fd->method), "ELF DT_NEEDED scan");
            fd->confidence = BP_CONF_CONFIRMED;
            fd->severity = BP_SEV_INFO;
            snprintf(fd->impact, sizeof(fd->impact), "Runtime requires the listed libraries.");
            snprintf(fd->recommendation, sizeof(fd->recommendation), "Ensure all dependencies are packaged.");
            snprintf(fd->verification, sizeof(fd->verification), "Run ldd on the binary in a clean environment.");
        }
    }

    /* Build App Verdict one-liner from what we know */
    {
        char v[512] = "";
        /* Language / binary kind */
        if (d->has_binary && d->counts.source == 0)
            strncat(v, "Binary-only ", sizeof(v) - strlen(v) - 1);
        else if (d->counts.primary_language[0] && strcmp(d->counts.primary_language, "none") != 0)
            snprintf(v + strlen(v), sizeof(v) - strlen(v), "%s ", d->counts.primary_language);

        /* GUI */
        if (d->has_binary && strstr(d->binary.gui, "GTK")) strncat(v, "GTK3 app", sizeof(v) - strlen(v) - 1);
        else if (d->has_binary && strstr(d->binary.gui, "Qt")) strncat(v, "Qt app", sizeof(v) - strlen(v) - 1);
        else if (d->has_binary && strstr(d->binary.gui, "X11")) strncat(v, "native X11 app", sizeof(v) - strlen(v) - 1);
        else if (d->has_binary) strncat(v, "CLI tool", sizeof(v) - strlen(v) - 1);
        else strncat(v, "source project", sizeof(v) - strlen(v) - 1);

        /* Installed? */
        int installed = 0;
        for (int i = 0; i < d->qa_count; i++)
            if (strstr(d->interrogation[i].answer, "dpkg installed")) installed = 1;
        if (installed) strncat(v, " (installed)", sizeof(v) - strlen(v) - 1);
        else if (d->has_binary) strncat(v, " (not installed)", sizeof(v) - strlen(v) - 1);

        snprintf(r->app_verdict, sizeof(r->app_verdict), "%s", v[0] ? v : "Unclassified project");
    }

    /* 6. Runtime behavior — from interrogation */
    if (d->has_binary) {
        for (int i = 0; i < d->qa_count; i++) {
            const char *q = d->interrogation[i].question;
            const char *a = d->interrogation[i].answer;
            if (strstr(q, "Can it Run")) {
                if (strstr(a, "FAILED") || strstr(a, "Failed")) {
                    BpFinding *fd = add_finding(r, "RUN-001", "Runtime", "Binary does not run in this environment.");
                    if (fd) {
                        snprintf(fd->evidence, sizeof(fd->evidence), "%s", a);
                        snprintf(fd->method, sizeof(fd->method), "5-second fork/exec test");
                        fd->confidence = BP_CONF_CONFIRMED;
                        fd->severity = BP_SEV_HIGH;
                        if (strstr(a, "root") || strstr(a, "privilege")) {
                            snprintf(fd->claim, sizeof(fd->claim), "Binary requires elevated privileges to function.");
                            snprintf(fd->impact, sizeof(fd->impact), "Not usable by unprivileged users without sudo/pkexec.");
                            snprintf(fd->recommendation, sizeof(fd->recommendation), "Document privilege requirement; ensure drop-privilege after setup.");
                        } else {
                            snprintf(fd->impact, sizeof(fd->impact), "Cannot demonstrate working behavior in target environment.");
                            snprintf(fd->recommendation, sizeof(fd->recommendation), "Investigate exit code and captured error message.");
                        }
                        snprintf(fd->limitation, sizeof(fd->limitation), "Test run headless; interactive GUI may still work.");
                        snprintf(fd->verification, sizeof(fd->verification), "Re-run as required user/privilege level.");
                    }
                } else if (strstr(a, "PROVEN")) {
                    BpFinding *fd = add_finding(r, "RUN-001", "Runtime", "Binary launches successfully.");
                    if (fd) {
                        snprintf(fd->evidence, sizeof(fd->evidence), "%s", a);
                        snprintf(fd->method, sizeof(fd->method), "5-second fork/exec test");
                        fd->confidence = BP_CONF_CONFIRMED;
                        fd->severity = BP_SEV_INFO;
                        snprintf(fd->impact, sizeof(fd->impact), "Working runtime confirmed in current environment.");
                        snprintf(fd->verification, sizeof(fd->verification), "Re-run after any rebuild.");
                    }
                }
            }
        }
    }

    /* 7. Fork / exec primitives — from interrogation */
    if (d->has_binary) {
        for (int i = 0; i < d->qa_count; i++) {
            const char *q = d->interrogation[i].question;
            const char *a = d->interrogation[i].answer;
            if (strstr(q, "Fork")) {
                if (strstr(a, "imported") || strstr(a, "system") || strstr(a, "exec")) {
                    BpFinding *fd = add_finding(r, "EXE-001", "Runtime", "Binary spawns subprocesses.");
                    if (fd) {
                        snprintf(fd->evidence, sizeof(fd->evidence), "%s", a);
                        snprintf(fd->method, sizeof(fd->method), "ELF symbol import scan");
                        fd->confidence = BP_CONF_CONFIRMED;
                        int priv = 0;
                        for (int j = 0; j < d->qa_count; j++)
                            if (strstr(d->interrogation[j].answer, "UID 0")) priv = 1;
                        fd->severity = priv ? BP_SEV_HIGH : BP_SEV_MEDIUM;
                        if (strstr(a, "system")) {
                            snprintf(fd->impact, sizeof(fd->impact), "system() call can expose command injection if arguments are user-controlled.");
                        } else {
                            snprintf(fd->impact, sizeof(fd->impact), "Delegates work to external binaries.");
                        }
                        snprintf(fd->limitation, sizeof(fd->limitation), "Static import only; argument sanitization not verified.");
                        snprintf(fd->recommendation, sizeof(fd->recommendation), "Audit fork/exec/system call sites for user-controlled data.");
                        snprintf(fd->verification, sizeof(fd->verification), "Manual source review or strace capture of actual invocations.");
                    }
                }
            }
        }
    }

    /* 8. GUI framework */
    if (d->has_binary && d->binary.gui[0] && strcmp(d->binary.gui, "Console") != 0) {
        BpFinding *fd = add_finding(r, "GUI-001", "Interface", "Graphical interface detected.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "Toolkit: %s. Binary: %s", d->binary.gui, d->binary_path);
            snprintf(fd->method, sizeof(fd->method), "ELF DT_NEEDED + symbol import scan");
            fd->confidence = BP_CONF_CONFIRMED;
            fd->severity = BP_SEV_INFO;
            snprintf(fd->impact, sizeof(fd->impact), "Requires display server (%s) at runtime.",
                     strstr(d->binary.gui, "X11") ? "X11" : (strstr(d->binary.gui, "GTK") ? "X11/Wayland (GTK)" : "graphical"));
            snprintf(fd->recommendation, sizeof(fd->recommendation), "Verify headless behavior or document display dependency.");
            snprintf(fd->verification, sizeof(fd->verification), "Run without DISPLAY to see fallback message.");
        }
    }

    /* 9. Architecture summary */
    if (d->arch_verdict[0]) {
        BpFinding *fd = add_finding(r, "ARC-001", "Architecture", "Detected application architecture.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "%s", d->arch_verdict);
            snprintf(fd->method, sizeof(fd->method), "Cross-engine synthesis (source + binary + deps)");
            fd->confidence = BP_CONF_STRONG;
            fd->severity = BP_SEV_INFO;
            snprintf(fd->impact, sizeof(fd->impact), "Defines the operational shape of the application.");
            snprintf(fd->recommendation, sizeof(fd->recommendation), "Confirm against documented design in README/BLUEPRINT.");
        }
    }

    /* 6. Project Tree */
    if (d->counts.total_files > 0) {
        BpFinding *fd = add_finding(r, "TREE-001", "Structure", "Project structure mapped.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "Synthesized %lu files across %lu directories.", d->counts.total_files, d->counts.total_dirs);
            snprintf(fd->method, sizeof(fd->method), "Recursive directory scan");
            fd->confidence = BP_CONF_CONFIRMED;
            fd->severity = BP_SEV_INFO;
            snprintf(fd->impact, sizeof(fd->impact), "Provides boundaries for code review.");
        }
    }

    /* 7. Interrogation Evidence */
    if (d->qa_count > 0) {
        BpFinding *fd = add_finding(r, "EVID-001", "Evidence", "Interrogation checks completed.");
        if (fd) {
            snprintf(fd->evidence, sizeof(fd->evidence), "%d explicit questions answered (Entry points, GUI, Daemons, etc).", d->qa_count);
            snprintf(fd->method, sizeof(fd->method), "Source scan and binary import cross-reference");
            fd->confidence = BP_CONF_CONFIRMED;
            fd->severity = BP_SEV_INFO;
        }
    }

    /* 6. AI Data Suggestion */
    for (int i = 0; i < d->qa_count; i++) {
        if (strstr(d->interrogation[i].question, "AI Training Data") && !strstr(d->interrogation[i].answer, "No structured AI data")) {
            BpFinding *fd = add_finding(r, "AI-001", "AI/Data", "App produces or stores AI training data.");
            if (fd) {
                snprintf(fd->evidence, sizeof(fd->evidence), "%.500s", d->interrogation[i].answer);
                snprintf(fd->method, sizeof(fd->method), "Structured token/vector scan (Forge/Recall/Tinydata)");
                fd->confidence = BP_CONF_CONFIRMED;
                fd->severity = BP_SEV_INFO;
                snprintf(fd->impact, sizeof(fd->impact), "This data is tokenised and ready to train local AI models.");
                snprintf(fd->recommendation, sizeof(fd->recommendation), "Point your model trainer (e.g. llama.cpp) at these specific stores.");
                snprintf(fd->verification, sizeof(fd->verification), "Check token counts and vector dimensions.");
            }
        }
    }

    if (has_critical) {
        snprintf(r->executive_status, sizeof(r->executive_status), "Assessment incomplete (critical issues found)");
        snprintf(r->release_readiness, sizeof(r->release_readiness), "Blocked");
        snprintf(r->critical_findings, sizeof(r->critical_findings), "Found");
    } else {
        snprintf(r->executive_status, sizeof(r->executive_status), "Assessment incomplete");
        snprintf(r->release_readiness, sizeof(r->release_readiness), "Undetermined");
        snprintf(r->critical_findings, sizeof(r->critical_findings), "None");
    }
    snprintf(r->coverage, sizeof(r->coverage), "Partial (%d checks run)", r->finding_count);
}

void blueprint_print_to(FILE *out, BpReport *r) {
    fprintf(out, "========================================================\n");
    fprintf(out, " UNIVERSAL ANALYZER | PROJECT ASSESSMENT\n");
    fprintf(out, "========================================================\n\n");

    fprintf(out, "App Verdict\n");
    fprintf(out, "-----------\n");
    fprintf(out, "  %s\n\n", r->app_verdict);

    fprintf(out, "Executive verdict\n");
    fprintf(out, "-----------------\n");
    fprintf(out, "Overall status:      %s\n", r->executive_status);
    fprintf(out, "Evidence coverage:   %s\n", r->coverage);
    fprintf(out, "Release readiness:   %s\n", r->release_readiness);
    fprintf(out, "Critical findings:   %s\n", r->critical_findings);
    fprintf(out, "Test status:         %s\n\n", r->test_status);

    fprintf(out, "Report sections\n");
    fprintf(out, "---------------\n");
    fprintf(out, "1. Project identity and scope\n");
    fprintf(out, "2. Architecture and component relationships\n");
    fprintf(out, "3. APIs, GUI frameworks and interaction wiring\n");
    fprintf(out, "4. Dependencies and build reproducibility\n");
    fprintf(out, "5. Runtime behavior and data flow\n");
    fprintf(out, "6. Security and reliability\n");
    fprintf(out, "7. Testing and portability\n");
    fprintf(out, "8. Packaging and documentation consistency\n\n");

    fprintf(out, "Evidence-backed findings\n");
    fprintf(out, "------------------------\n\n");

    for (int i = 0; i < r->finding_count; i++) {
        BpFinding *fd = &r->findings[i];
        fprintf(out, "[%s] %s\n", fd->id, fd->claim);
        fprintf(out, "  Category:     %s\n", fd->category);
        fprintf(out, "  Confidence:   %s\n", conf_str(fd->confidence));
        fprintf(out, "  Severity:     %s\n", sev_str(fd->severity));
        fprintf(out, "  Evidence:     %s\n", fd->evidence);
        fprintf(out, "  Method:       %s\n", fd->method);
        fprintf(out, "  Impact:       %s\n", fd->impact);
        if (fd->limitation[0])
            fprintf(out, "  Limitation:   %s\n", fd->limitation);
        if (fd->recommendation[0])
            fprintf(out, "  Action:       %s\n", fd->recommendation);
        if (fd->verification[0])
            fprintf(out, "  Verification: %s\n", fd->verification);
        fprintf(out, "\n");
    }
}

void blueprint_print(BpReport *r) {
    blueprint_print_to(stdout, r);
}
