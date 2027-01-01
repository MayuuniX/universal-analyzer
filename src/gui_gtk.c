#define _GNU_SOURCE
#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "analyzer_projects.h"
#include "engine_binary.h"
#include "engine_systeminfo.h"
#include "engine_system.h"
#include "engine_measure.h"
#include "engine_trace.h"
#include "engine_harvest.h"
#include "engine_interrogate.h"
#include "engine_blueprint.h"
#include "engine_trainer.h"
#include "engine_runtime.h"
#include "engine_grobe.h"
#include "engine_rag.h"
#include "scanlog.h"
#include "settings.h"
#include "i18n.h"
#include "sysmon.h"
#include "themes.h"
#include "version.h"

/* --- Global State --- */
static GtkWidget *g_window;
static GtkWidget *g_stack;
static GtkWidget *g_sidebar_list;
static GtkWidget *g_root_entry;
static GtkWidget *g_status_label;
static GtkWidget *g_progress_bar;

static GtkWidget *g_project_list;

/* Text Views */
static GtkWidget *g_tv_overview, *g_tv_map, *g_tv_source, *g_tv_gui;
static GtkWidget *g_tv_deps, *g_tv_build, *g_tv_binary, *g_tv_sec;
static GtkWidget *g_tv_tests, *g_tv_pkg, *g_tv_evidence, *g_tv_blueprint;
static GtkWidget *g_tv_ai, *g_tv_infer_out, *g_tv_pkgs, *g_tv_trace;

/* AI State */
static GtkWidget *g_runtime_label;
static GtkWidget *g_model_entry;
static GtkWidget *g_prompt_entry;
static GtkWidget *g_teach_entry;

static Settings   g_settings;
static ProjectEntry g_projects[2048];
static int        g_nprojects = 0;
static ProjectDetail g_current_detail;
static int        g_has_detail = 0;

/* --- Helpers --- */
static void set_text(GtkWidget *tv, const char *text) {
    if (!tv) return;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(tv));
    gtk_text_buffer_set_text(buf, text ? text : "", -1);
}

static void clear_container(GtkWidget *c) {
    GList *ch = gtk_container_get_children(GTK_CONTAINER(c));
    for (GList *l = ch; l; l = l->next) gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(ch);
}

static GtkWidget *make_text_page(const char *title, GtkWidget **out_tv) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 12);

    GtkWidget *h = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(h), g_strdup_printf("<span size='x-large' weight='bold'>%s</span>", title));
    gtk_label_set_xalign(GTK_LABEL(h), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), h, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(vb), scroll, TRUE, TRUE, 0);

    GtkWidget *tv = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(tv), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(tv), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(tv), GTK_WRAP_WORD_CHAR);
    gtk_container_add(GTK_CONTAINER(scroll), tv);
    
    if (out_tv) *out_tv = tv;
    return vb;
}

/* --- Callbacks --- */
static void on_teach_text(GtkButton *b, gpointer u) {
    (void)b; (void)u;
    const char *text = gtk_entry_get_text(GTK_ENTRY(g_teach_entry));
    if (!text || !*text) return;
    
    const char *home = getenv("HOME");
    char path[1024];
    snprintf(path, sizeof path, "%s/GUFF/datasets/personal-corpus.jsonl", home);
    
    FILE *f = fopen(path, "a");
    if (f) {
        char escaped[2048]; size_t j = 0;
        for (size_t i = 0; text[i] && j < sizeof(escaped)-2; i++) {
            if (text[i] == '"') { escaped[j++] = '\\'; escaped[j++] = '"'; }
            else if (text[i] == '\\') { escaped[j++] = '\\'; escaped[j++] = '\\'; }
            else escaped[j++] = text[i];
        }
        escaped[j] = 0;
        fprintf(f, "{\"source\":\"personal_teach\",\"type\":\"context\",\"text\":\"%s\"}\n", escaped);
        fclose(f);
        gtk_entry_set_text(GTK_ENTRY(g_teach_entry), "");
        gtk_label_set_text(GTK_LABEL(g_status_label), "Taught Grobe new context.");
    }
}

static void on_file_dropped(GtkWidget *w, GdkDragContext *ctx, gint x, gint y, GtkSelectionData *data, guint info, guint time, gpointer u) {
    (void)w; (void)ctx; (void)x; (void)y; (void)info; (void)time; (void)u;
    gchar **uris = gtk_selection_data_get_uris(data);
    if (uris && uris[0]) {
        char *filename = g_filename_from_uri(uris[0], NULL, NULL);
        if (filename) {
            const char *home = getenv("HOME");
            char path[1024];
            snprintf(path, sizeof path, "%s/GUFF/datasets/personal-corpus.jsonl", home);
            FILE *f = fopen(path, "a");
            if (f) {
                fprintf(f, "{\"source\":\"%s\",\"type\":\"file\",\"text\":\"Learned from file drop.\"}\n", filename);
                fclose(f);
                gtk_label_set_text(GTK_LABEL(g_status_label), "Learned new file from drag-and-drop.");
            }
            g_free(filename);
        }
    }
    g_strfreev(uris);
    gtk_drag_finish(ctx, TRUE, FALSE, time);
}

static void on_detect_runtime(GtkButton *b, gpointer u) {
    (void)b; (void)u;
    const char *rt = runtime_detect();
    const char *mdl = model_detect();
    
    char msg[1024];
    if (strcmp(rt, "None") != 0 && strcmp(mdl, "None") != 0) {
        snprintf(msg, sizeof msg, "Runtime: %s | Model: %s", rt, mdl);
        gtk_entry_set_text(GTK_ENTRY(g_model_entry), mdl);
    } else if (strcmp(rt, "None") != 0) {
        snprintf(msg, sizeof msg, "Runtime: %s | Model: Not found", rt);
    } else {
        snprintf(msg, sizeof msg, "No runtime found. Please check ~/GUFF/bin");
    }
    gtk_label_set_text(GTK_LABEL(g_runtime_label), msg);
}

typedef struct {
    char runtime[64];
    char model[1024];
    char adapter[1024];
    char prompt[2048];
    GtkWidget *out_view;
} InferData;

static gpointer on_infer_thread(gpointer data) {
    InferData *d = (InferData*)data;
    char out[16384];
    runtime_infer(d->runtime, d->model, d->adapter, d->prompt, out, sizeof out);
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(d->out_view));
    gtk_text_buffer_set_text(buf, out, -1);
    g_free(d);
    return NULL;
}

static void on_infer_clicked(GtkButton *b, gpointer u) {
    (void)b; (void)u;
    const char *model = gtk_entry_get_text(GTK_ENTRY(g_model_entry));
    const char *prompt = gtk_entry_get_text(GTK_ENTRY(g_prompt_entry));
    const char *runtime = runtime_detect();
    const char *home = getenv("HOME");
    char adapter[1024];
    snprintf(adapter, sizeof adapter, "%s/GUFF/models/mayuunix-lora.bin", home);

    set_text(g_tv_infer_out, "Running inference in background thread...\n");
    
    InferData *d = g_malloc0(sizeof(InferData));
    snprintf(d->runtime, sizeof d->runtime, "%s", runtime);
    snprintf(d->model, sizeof d->model, "%s", model);
    snprintf(d->adapter, sizeof d->adapter, "%s", adapter);
    grobe_build_prompt(prompt, d->prompt, sizeof(d->prompt));
    d->out_view = g_tv_infer_out;

    g_thread_unref(g_thread_new("infer", on_infer_thread, d));
}


static void on_train_clicked(GtkButton *b, gpointer u) {
    (void)b; (void)u;
    if (!g_settings.experimental_ai) {
        gtk_label_set_text(GTK_LABEL(g_status_label),
            "AI training is disabled. Enable Experimental AI on this page.");
        return;
    }
    gtk_label_set_text(GTK_LABEL(g_status_label), "Training LoRA Adapter (Overnight mode)...");
    while (gtk_events_pending()) gtk_main_iteration();
    
    const char *home = getenv("HOME");
    char corpus[1024], adapter[1024], models_dir[1024];
    snprintf(corpus, sizeof corpus, "%s/GUFF/datasets/mayuunix-corpus.jsonl", home);
    snprintf(models_dir, sizeof models_dir, "%s/GUFF/models", home);
    snprintf(adapter, sizeof adapter, "%s/GUFF/models/mayuunix-lora.bin", home);
    
    char mkdir_cmd[1024]; snprintf(mkdir_cmd, sizeof mkdir_cmd, "mkdir -p '%s'", models_dir);
    system(mkdir_cmd);

    TrainProgress prog;
    if (trainer_run(corpus, adapter, &prog) == 0) {
        char msg[512];
        snprintf(msg, sizeof msg, "Training Complete: %d chunks, loss %.4f", prog.processed_chunks, prog.loss);
        gtk_label_set_text(GTK_LABEL(g_status_label), msg);
    } else {
        gtk_label_set_text(GTK_LABEL(g_status_label), "Training failed (run Harvest first).");
    }
}


static gboolean harvest_progress_ui(gpointer data) {
    char *status = (char*)data;
    if (g_progress_bar) {
        gtk_progress_bar_pulse(GTK_PROGRESS_BAR(g_progress_bar));
        gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(g_progress_bar), TRUE);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(g_progress_bar), status);
    }
    if (g_status_label && status) gtk_label_set_text(GTK_LABEL(g_status_label), status);
    g_free(status);
    return G_SOURCE_REMOVE;
}

static void harvest_cb(int current, int max, const char *status) {
    char *s = g_strdup_printf("%s (%d)", status, current);
    g_idle_add(harvest_progress_ui, s);
    while (gtk_events_pending()) gtk_main_iteration();
}

static void on_harvest(GtkButton *b, gpointer u) {
    (void)b; (void)u;
    if (g_progress_bar) gtk_widget_show(g_progress_bar);
    char msg[512];
    if (harvest_system(msg, sizeof msg, harvest_cb) == 0) {
        gtk_label_set_text(GTK_LABEL(g_status_label), msg);
    }
    if (g_progress_bar) gtk_widget_hide(g_progress_bar);
}

/* --- View Population --- */
static void refresh_views_from_detail(void) {
    if (!g_has_detail) return;
    char buf[16384];

    snprintf(buf, sizeof buf, "Project: %s\nPath: %s\n\nFiles: %lu\nSource: %lu\n",
        g_current_detail.name, g_current_detail.path,
        g_current_detail.counts.total_files, g_current_detail.counts.source);
    set_text(g_tv_overview, buf);
    set_text(g_tv_map, g_current_detail.path);
    set_text(g_tv_source, "See interrogation.");
    set_text(g_tv_gui, "See interrogation.");
    set_text(g_tv_deps, g_current_detail.dep_tree);
    set_text(g_tv_build, g_current_detail.build_desc);
    set_text(g_tv_binary, g_current_detail.has_binary ? g_current_detail.binary_path : "No binary");
    set_text(g_tv_sec, g_current_detail.sec_info);
    set_text(g_tv_tests, "No tests detected.");
    set_text(g_tv_pkg, "See interrogation.");
    set_text(g_tv_evidence, "See interrogation.");
    set_text(g_tv_ai, "AI data scanned.");
    
    BpReport rep;
    blueprint_generate(&g_current_detail, &rep);
    char *b = NULL; size_t sz = 0;
    FILE *mem = open_memstream(&b, &sz);
    if (mem) {
        blueprint_print_to(mem, &rep);
        fclose(mem);
        set_text(g_tv_blueprint, b);
        free(b);
    }
}


typedef struct {
    char path[4096];
    GtkWidget *overview_tv;
} AnalysisData;

static gpointer on_analyze_thread(gpointer data) {
    AnalysisData *d = (AnalysisData*)data;
    ProjectDetail detail;
    if (analyzer_project_detail(d->path, &detail) == 0) {
        interrogate_project(&detail);
        g_current_detail = detail; // Copy to global
        g_has_detail = 1;
        
        // Trigger UI update on main thread
        g_idle_add((GSourceFunc)refresh_views_from_detail, NULL);
    }
    g_free(d);
    return NULL;
}

static void on_project_selected(GtkListBox *lb, GtkListBoxRow *row, gpointer u) {
    (void)lb; (void)u;
    if (!row) return;
    int idx = gtk_list_box_row_get_index(row);
    if (idx < 0 || idx >= g_nprojects) return;
    AnalysisData *d = g_malloc0(sizeof(AnalysisData));
    snprintf(d->path, sizeof d->path, "%s", g_projects[idx].path);
    g_thread_unref(g_thread_new("analyze", on_analyze_thread, d));
    
    GtkListBoxRow *ov = gtk_list_box_get_row_at_index(GTK_LIST_BOX(g_sidebar_list), 0);
    if (ov) gtk_list_box_select_row(GTK_LIST_BOX(g_sidebar_list), ov);
}

static void populate_project_list(void) {
    clear_container(g_project_list);
    for (int i = 0; i < g_nprojects; i++) {
        GtkWidget *r = gtk_label_new(g_projects[i].name);
        gtk_label_set_xalign(GTK_LABEL(r), 0.0);
        gtk_widget_set_margin_start(r, 8);
        gtk_widget_show(r);
        gtk_list_box_insert(GTK_LIST_BOX(g_project_list), r, -1);
    }
}

static void on_scan(GtkButton *b, gpointer u) {
    (void)b; (void)u;
    const char *root = gtk_entry_get_text(GTK_ENTRY(g_root_entry));
    if (!root || !*root) root = ".";
    gtk_label_set_text(GTK_LABEL(g_status_label), "Scanning...");
    while (gtk_events_pending()) gtk_main_iteration();

    g_nprojects = analyzer_list_projects(root, g_projects, 2048);
    populate_project_list();
    char s[512]; snprintf(s, sizeof s, "Scan complete: %d projects", g_nprojects);
    gtk_label_set_text(GTK_LABEL(g_status_label), s);
    if (g_nprojects > 0) {
        GtkListBoxRow *r = gtk_list_box_get_row_at_index(GTK_LIST_BOX(g_project_list), 0);
        if (r) gtk_list_box_select_row(GTK_LIST_BOX(g_project_list), r);
    }
    gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "projects");
}

static void on_sidebar_changed(GtkListBox *lb, GtkListBoxRow *row, gpointer u) {
    (void)lb; (void)u;
    if (!row) return;
    GtkWidget *lbl = gtk_bin_get_child(GTK_BIN(row));
    const char *text = gtk_label_get_text(GTK_LABEL(lbl));
    
    if (strcmp(text, "Overview") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "overview");
    else if (strcmp(text, "Project List") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "projects");
    else if (strcmp(text, "Project Map") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "map");
    else if (strcmp(text, "Dependencies") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "deps");
    else if (strcmp(text, "Build Systems") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "build");
    else if (strcmp(text, "Binary Inspector") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "binary");
    else if (strcmp(text, "Security Review") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "sec");
    else if (strcmp(text, "Runtime Trace") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "trace");
    else if (strcmp(text, "Tests & QA") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "tests");
    else if (strcmp(text, "Packaging") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "pkg");
    else if (strcmp(text, "AI Training Data") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "ai");
    else if (strcmp(text, "OS Packages") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "packages");
    else if (strcmp(text, "Evidence Ledger") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "evidence");
    else if (strcmp(text, "Verdict & Report") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "blueprint");
    else if (strcmp(text, "Settings") == 0) gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "settings");
}

/* --- Page Builders --- */

static GtkWidget *make_packages_page(void) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 12);

    GtkWidget *h = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(h), "<span size='x-large' weight='bold'>Installed OS Packages</span>");
    gtk_label_set_xalign(GTK_LABEL(h), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), h, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(vb), scroll, TRUE, TRUE, 0);
    g_tv_pkgs = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(g_tv_pkgs), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(g_tv_pkgs), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), g_tv_pkgs);

    SysPackage *pkgs = g_malloc(sizeof(SysPackage) * SYS_MAXPKG);
    int n = sys_scan_packages(pkgs, SYS_MAXPKG);
    GString *s = g_string_new(NULL);
    g_string_append_printf(s, "%d installed packages:\n\n", n);
    for (int i = 0; i < n; i++) {
        g_string_append_printf(s, "%-40s %s\n", pkgs[i].name, pkgs[i].version);
    }
    set_text(g_tv_pkgs, s->str);
    g_string_free(s, TRUE);
    g_free(pkgs);

    return vb;
}

static GtkWidget *make_sidebar(void) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_size_request(vb, 220, -1);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 8);

    GtkWidget *logo = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(logo), "<span size='large' weight='bold' color='#58a6ff'>Universal Analyzer</span>");
    gtk_label_set_xalign(GTK_LABEL(logo), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), logo, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(vb), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 8);

    g_sidebar_list = gtk_list_box_new();
    g_signal_connect(g_sidebar_list, "row-selected", G_CALLBACK(on_sidebar_changed), NULL);

    const char *items[] = {
        "Overview", "Project List", "Project Map", "Dependencies", "Build Systems",
        "Binary Inspector", "Security Review", "Runtime Trace", "Tests & QA",
        "Packaging", "AI Training Data", "OS Packages", "Evidence Ledger",
        "Verdict & Report", "Settings", NULL
    };
    for (int i = 0; items[i]; i++) {
        GtkWidget *row = gtk_label_new(items[i]);
        gtk_label_set_xalign(GTK_LABEL(row), 0.0);
        gtk_widget_set_margin_start(row, 8);
        gtk_widget_set_margin_top(row, 6);
        gtk_widget_set_margin_bottom(row, 6);
        gtk_widget_show(row);
        gtk_list_box_insert(GTK_LIST_BOX(g_sidebar_list), row, -1);
    }

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), g_sidebar_list);
    gtk_box_pack_start(GTK_BOX(vb), scroll, TRUE, TRUE, 0);

    GtkWidget *btn_harv = gtk_button_new_with_label("Harvest System");
    g_signal_connect(btn_harv, "clicked", G_CALLBACK(on_harvest), NULL);
    gtk_box_pack_start(GTK_BOX(vb), btn_harv, FALSE, FALSE, 4);

    return vb;
}

static GtkWidget *make_projects_page(void) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(vb), scroll, TRUE, TRUE, 0);
    g_project_list = gtk_list_box_new();
    g_signal_connect(g_project_list, "row-selected", G_CALLBACK(on_project_selected), NULL);
    gtk_container_add(GTK_CONTAINER(scroll), g_project_list);
    return vb;
}

static GtkWidget *make_trace_page(void) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 12);
    GtkWidget *h = gtk_label_new("Runtime Trace");
    gtk_label_set_xalign(GTK_LABEL(h), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), h, FALSE, FALSE, 0);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_box_pack_start(GTK_BOX(vb), scroll, TRUE, TRUE, 0);
    g_tv_trace = gtk_text_view_new();
    gtk_container_add(GTK_CONTAINER(scroll), g_tv_trace);
    return vb;
}

static gboolean on_ai_switch(GtkSwitch *sw, gboolean state, gpointer u) {
    (void)sw; (void)u;
    g_settings.experimental_ai = state ? 1 : 0;
    settings_save(&g_settings);
    gtk_label_set_text(GTK_LABEL(g_status_label),
        state ? "Experimental AI enabled." : "Experimental AI disabled.");
    return FALSE;
}

static GtkWidget *make_ai_page(void) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 12);
    
    GtkWidget *h = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(h), "<span size='x-large' weight='bold'>AI Training & Inference</span>");
    gtk_label_set_xalign(GTK_LABEL(h), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), h, FALSE, FALSE, 0);

    GtkWidget *ai_warn = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(ai_warn),
        "<span foreground='#e3b341' weight='bold'>â  EXPERIMENTAL</span> "
        "<span foreground='#8b949e'>â The app does not depend on AI features. "
        "Turn off below to disable training.</span>");
    gtk_label_set_xalign(GTK_LABEL(ai_warn), 0.0);
    gtk_label_set_line_wrap(GTK_LABEL(ai_warn), TRUE);
    gtk_box_pack_start(GTK_BOX(vb), ai_warn, FALSE, FALSE, 4);

    GtkWidget *ai_switch_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *ai_lbl = gtk_label_new("Enable Experimental AI Training");
    gtk_label_set_xalign(GTK_LABEL(ai_lbl), 0.0);
    GtkWidget *ai_switch = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(ai_switch), g_settings.experimental_ai);
    g_signal_connect(ai_switch, "state-set", G_CALLBACK(on_ai_switch), NULL);
    gtk_box_pack_start(GTK_BOX(ai_switch_box), ai_lbl, TRUE, TRUE, 0);
    gtk_box_pack_end(GTK_BOX(ai_switch_box), ai_switch, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), ai_switch_box, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(vb), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 4);

    GtkWidget *grobe_lbl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(grobe_lbl), "<span foreground='#58a6ff' weight='bold'>Grobe Persona Active</span>");
    gtk_label_set_xalign(GTK_LABEL(grobe_lbl), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), grobe_lbl, FALSE, FALSE, 4);

    GtkWidget *btn_train = gtk_button_new_with_label("Train LoRA Adapter (Overnight)");
    g_signal_connect(btn_train, "clicked", G_CALLBACK(on_train_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(vb), btn_train, FALSE, FALSE, 4);

    GtkWidget *teach_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    g_teach_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(g_teach_entry), "Teach Grobe personal context...");
    gtk_box_pack_start(GTK_BOX(teach_box), g_teach_entry, TRUE, TRUE, 0);
    GtkWidget *btn_teach = gtk_button_new_with_label("Teach Text");
    g_signal_connect(btn_teach, "clicked", G_CALLBACK(on_teach_text), NULL);
    gtk_box_pack_start(GTK_BOX(teach_box), btn_teach, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), teach_box, FALSE, FALSE, 4);

    GtkWidget *drop_lbl = gtk_label_new("Drag & Drop File Here to Teach");
    gtk_drag_dest_set(drop_lbl, GTK_DEST_DEFAULT_ALL, NULL, 0, GDK_ACTION_COPY);
    g_signal_connect(drop_lbl, "drag-data-received", G_CALLBACK(on_file_dropped), NULL);
    gtk_box_pack_start(GTK_BOX(vb), drop_lbl, FALSE, FALSE, 4);

    g_runtime_label = gtk_label_new("Detected Runtime: scanning...");
    gtk_label_set_xalign(GTK_LABEL(g_runtime_label), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), g_runtime_label, FALSE, FALSE, 0);

    GtkWidget *hbox_rt = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *btn_rt = gtk_button_new_with_label("Detect Runtime");
    g_signal_connect(btn_rt, "clicked", G_CALLBACK(on_detect_runtime), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_rt), btn_rt, FALSE, FALSE, 0);
    g_model_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(g_model_entry), "Path to base model (.gguf)");
    gtk_box_pack_start(GTK_BOX(hbox_rt), g_model_entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(vb), hbox_rt, FALSE, FALSE, 0);

    GtkWidget *hbox_prompt = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    g_prompt_entry = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(g_prompt_entry), "Ask Grobe a question...");
    gtk_box_pack_start(GTK_BOX(hbox_prompt), g_prompt_entry, TRUE, TRUE, 0);
    GtkWidget *btn_infer = gtk_button_new_with_label("Run Inference");
    g_signal_connect(btn_infer, "clicked", G_CALLBACK(on_infer_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(hbox_prompt), btn_infer, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), hbox_prompt, FALSE, FALSE, 4);

    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_VERTICAL);
    gtk_box_pack_start(GTK_BOX(vb), paned, TRUE, TRUE, 4);
    GtkWidget *scroll_out = gtk_scrolled_window_new(NULL, NULL);
    g_tv_infer_out = gtk_text_view_new();
    gtk_container_add(GTK_CONTAINER(scroll_out), g_tv_infer_out);
    gtk_paned_pack1(GTK_PANED(paned), scroll_out, TRUE, TRUE);
    GtkWidget *scroll_ai = gtk_scrolled_window_new(NULL, NULL);
    g_tv_ai = gtk_text_view_new();
    gtk_container_add(GTK_CONTAINER(scroll_ai), g_tv_ai);
    gtk_paned_pack2(GTK_PANED(paned), scroll_ai, TRUE, TRUE);

    return vb;
}

static GtkWidget *make_settings_page(void) {
    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 16);
    GtkWidget *h = gtk_label_new("Settings");
    gtk_label_set_xalign(GTK_LABEL(h), 0.0);
    gtk_box_pack_start(GTK_BOX(vb), h, FALSE, FALSE, 0);
    return vb;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    settings_defaults(&g_settings);
    settings_load(&g_settings);
    
    g_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(g_window), "Universal Analyzer");
    gtk_window_set_default_size(GTK_WINDOW(g_window), 1280, 800);
    g_signal_connect(g_window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    
    GtkCssProvider *p = gtk_css_provider_new();
    gtk_css_provider_load_from_data(p, themes_css(g_settings.theme), -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(p), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    GtkWidget *main_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(g_window), main_box);

    GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(toolbar), 8);
    gtk_box_pack_start(GTK_BOX(main_box), toolbar, FALSE, FALSE, 0);

    g_root_entry = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(g_root_entry), g_settings.last_root);
    gtk_box_pack_start(GTK_BOX(toolbar), g_root_entry, TRUE, TRUE, 0);
    GtkWidget *btn_scan = gtk_button_new_with_label("Scan Project");
    g_signal_connect(btn_scan, "clicked", G_CALLBACK(on_scan), NULL);
    gtk_box_pack_start(GTK_BOX(toolbar), btn_scan, FALSE, FALSE, 0);
    g_status_label = gtk_label_new("Idle");
    gtk_box_pack_start(GTK_BOX(toolbar), g_status_label, FALSE, FALSE, 10);

    g_progress_bar = gtk_progress_bar_new();
    gtk_widget_set_size_request(g_progress_bar, 200, -1);
    gtk_widget_set_no_show_all(g_progress_bar, TRUE);
    gtk_box_pack_start(GTK_BOX(toolbar), g_progress_bar, FALSE, FALSE, 10);

    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(main_box), paned, TRUE, TRUE, 0);
    gtk_paned_pack1(GTK_PANED(paned), make_sidebar(), FALSE, FALSE);

    g_stack = gtk_stack_new();
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Overview", &g_tv_overview), "overview");
    gtk_stack_add_named(GTK_STACK(g_stack), make_projects_page(), "projects");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Project Map", &g_tv_map), "map");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Dependencies", &g_tv_deps), "deps");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Build Systems", &g_tv_build), "build");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Binary Inspector", &g_tv_binary), "binary");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Security Review", &g_tv_sec), "sec");
    gtk_stack_add_named(GTK_STACK(g_stack), make_trace_page(), "trace");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Tests & QA", &g_tv_tests), "tests");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Packaging", &g_tv_pkg), "pkg");
    gtk_stack_add_named(GTK_STACK(g_stack), make_ai_page(), "ai");
    gtk_stack_add_named(GTK_STACK(g_stack), make_packages_page(), "packages");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Evidence Ledger", &g_tv_evidence), "evidence");
    gtk_stack_add_named(GTK_STACK(g_stack), make_text_page("Verdict & Report", &g_tv_blueprint), "blueprint");
    gtk_stack_add_named(GTK_STACK(g_stack), make_settings_page(), "settings");

    gtk_paned_pack2(GTK_PANED(paned), g_stack, TRUE, FALSE);
    gtk_widget_show_all(g_window);
    
    on_scan(NULL, NULL);
    gtk_main();
    return 0;
}
