#include "analyzer_projects.h"
#include "engine_binary.h"
#include "engine_sec.h"
#include "engine_deps.h"
#include "engine_build.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

static const char *markers[] = {
    "Makefile","makefile","CMakeLists.txt","build.sh","meson.build",
    "package.json","Cargo.toml","pyproject.toml","setup.py","configure",
    "autogen.sh","build.gradle","pom.xml",
};
static const char *vcs_dirs[] = { ".hg", ".mvcs", ".git", ".svn" };
static const char *test_dirs[] = { "tests", "test", "__tests__", "spec" };

static const char *lang_names[A_PJ_LANG_COUNT] = {
    "C","C++","Rust","Python","Go","JavaScript","TypeScript","Shell","Ruby","Java"
};

static int lang_for_ext(const char *ext) {
    if (!strcasecmp(ext,"c") || !strcasecmp(ext,"h"))   return A_LANG_C;
    if (!strcasecmp(ext,"cpp") || !strcasecmp(ext,"cc") ||
        !strcasecmp(ext,"cxx") || !strcasecmp(ext,"hpp") ||
        !strcasecmp(ext,"hxx"))                          return A_LANG_CPP;
    if (!strcasecmp(ext,"rs"))                           return A_LANG_RUST;
    if (!strcasecmp(ext,"py"))                           return A_LANG_PYTHON;
    if (!strcasecmp(ext,"go"))                           return A_LANG_GO;
    if (!strcasecmp(ext,"js"))                           return A_LANG_JS;
    if (!strcasecmp(ext,"ts"))                           return A_LANG_TS;
    if (!strcasecmp(ext,"sh") || !strcasecmp(ext,"bash")) return A_LANG_SHELL;
    if (!strcasecmp(ext,"rb"))                           return A_LANG_RUBY;
    if (!strcasecmp(ext,"java"))                         return A_LANG_JAVA;
    return -1;
}

static int has_any_file(const char *dir, const char **names, int n) {
    for (int i = 0; i < n; i++) {
        char p[A_PJ_MAXPATH]; snprintf(p, sizeof p, "%s/%s", dir, names[i]);
        struct stat st;
        if (lstat(p, &st) == 0) return 1;
    }
    return 0;
}

static int has_any_dir(const char *dir, const char **names, int n) {
    for (int i = 0; i < n; i++) {
        char p[A_PJ_MAXPATH]; snprintf(p, sizeof p, "%s/%s", dir, names[i]);
        struct stat st;
        if (lstat(p, &st) == 0 && S_ISDIR(st.st_mode)) return 1;
    }
    return 0;
}

static int is_project_dir(const char *dir) {
    if (has_any_file(dir, markers, (int)(sizeof markers/sizeof markers[0]))) return 1;
    if (has_any_dir (dir, vcs_dirs,(int)(sizeof vcs_dirs/sizeof vcs_dirs[0]))) return 1;
    return 0;
}

static const char *base_name(const char *p) {
    const char *s = strrchr(p,'/'); return s ? s+1 : p;
}

typedef enum { C_SOURCE,C_CONFIG,C_DOC,C_IMAGE,C_MEDIA,C_ARCHIVE,C_BINARY,C_DATA,C_OTHER } Cat;

static Cat classify_ext(const char *path, int *lang_id) {
    *lang_id = -1;
    const char *name = strrchr(path, '/'); if (name) name++; else name = path;
    const char *dot = strrchr(name, '.'); 
    if (!dot) return C_OTHER; 
    dot++;

    if (strstr(path, "/modules/") || strstr(path, "/data/") || strstr(path, "/db/") || strstr(path, "/index/")) {
        if (!strcasecmp(dot, "tsv") || !strcasecmp(dot, "json") || !strcasecmp(dot, "jsonl") || !strcasecmp(dot, "db") || !strcasecmp(dot, "sqlite"))
            return C_DATA;
    }

    static const char *cfg[]={"conf","ini","toml","yaml","yml","json","xml","cfg","env"};
    static const char *doc[]={"md","txt","rst","pdf","html","htm","adoc"};
    static const char *img[]={"png","jpg","jpeg","gif","svg","webp","bmp","tif","tiff","ico"};
    static const char *med[]={"mp4","mp3","wav","flac","ogg","mkv","webm","avi"};
    static const char *arc[]={"zip","tar","gz","xz","bz2","7z","tgz","deb","rpm","whl"};
    static const char *bin[]={"so","a","o","exe","dll","dylib","bin"};
    static const char *dat[]={"csv","tsv","db","sqlite","sqlite3","parquet","idx","dat","rec","jsonl"};
    
    int lid = lang_for_ext(dot); if (lid >= 0) { *lang_id = lid; return C_SOURCE; }
    #define M(x) for (size_t i=0;i<sizeof(x)/sizeof(x[0]);i++) if (!strcasecmp(dot,x[i]))
    M(cfg) return C_CONFIG;
    M(doc) return C_DOC;
    M(img) return C_IMAGE;
    M(med) return C_MEDIA;
    M(arc) return C_ARCHIVE;
    M(bin) return C_BINARY;
    M(dat) return C_DATA;
    #undef M
    return C_OTHER;
}

static void tally(ProjectCounts *c, Cat cat, int lang_id, uint64_t size) {
    switch (cat) {
    case C_SOURCE: c->source++; if (lang_id>=0) c->lang_counts[lang_id]++; break;
    case C_CONFIG: c->config++; break;
    case C_DOC:    c->doc++;    break;
    case C_IMAGE:  c->image++;  break;
    case C_MEDIA:  c->media++;  break;
    case C_ARCHIVE:c->archive++;break;
    case C_BINARY: c->binary++; break;
    case C_DATA:   c->data++;   break;
    default:       c->other++;  break;
    }
    c->total_files++; c->total_bytes += size;
}

static void scan_tree(const char *dir, ProjectCounts *c, int depth) {
    if (depth > 12) return;
    DIR *d = opendir(dir); if (!d) return;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (de->d_name[0]=='.' &&
            (de->d_name[1]==0||(de->d_name[1]=='.'&&de->d_name[2]==0))) continue;
        if (!strcmp(de->d_name,".hg")||!strcmp(de->d_name,".mvcs")||
            !strcmp(de->d_name,".git")||!strcmp(de->d_name,"node_modules")||
            !strcmp(de->d_name,"build")||!strcmp(de->d_name,"target")) continue;
        char p[A_PJ_MAXPATH]; snprintf(p,sizeof p,"%s/%s",dir,de->d_name);
        struct stat st; if (lstat(p,&st)!=0) continue;
        if (S_ISDIR(st.st_mode)) { c->total_dirs++; scan_tree(p,c,depth+1); }
        else if (S_ISREG(st.st_mode)) {
            int lid; Cat cat = classify_ext(p, &lid);
            tally(c,cat,lid,(uint64_t)st.st_size);
        }
    }
    closedir(d);
}

static void pick_primary_language(ProjectCounts *c) {
    if (c->source == 0) { snprintf(c->primary_language,sizeof c->primary_language,"none"); return; }
    int best=-1; unsigned long best_n=0;
    for (int i=0;i<A_PJ_LANG_COUNT;i++)
        if (c->lang_counts[i] > best_n) { best_n = c->lang_counts[i]; best = i; }
    if (best >= 0) snprintf(c->primary_language,sizeof c->primary_language,"%s",lang_names[best]);
    else           snprintf(c->primary_language,sizeof c->primary_language,"mixed");
}

static int add_verdict(ProjectDetail *d, const char *text, Confidence cf) {
    if (d->verdict_count >= A_PJ_MAXVERDICT) return 0;
    snprintf(d->verdicts[d->verdict_count].text,256,"%s",text);
    d->verdicts[d->verdict_count].conf = cf;
    d->verdict_count++;
    return 1;
}

static void find_binary(const char *path, const char *name, ProjectDetail *d) {
    char cand[4096];
    struct stat st;
    
    // 1. Try build/<name> or <name>
    snprintf(cand, sizeof cand, "%s/build/%s", path, name);
    if (stat(cand, &st) == 0 && S_ISREG(st.st_mode)) {
        if (bin_inspect(cand, &d->binary) > 0) {
            snprintf(d->binary_path, sizeof d->binary_path, "%s", cand);
            d->has_binary = 1; return;
        }
    }
    snprintf(cand, sizeof cand, "%s/%s", path, name);
    if (stat(cand, &st) == 0 && S_ISREG(st.st_mode)) {
        if (bin_inspect(cand, &d->binary) > 0) {
            snprintf(d->binary_path, sizeof d->binary_path, "%s", cand);
            d->has_binary = 1; return;
        }
    }
    
    // 2. Scan build/ or bin/ for ANY executable ELF
    const char *dirs[] = {"build", "bin", "."};
    for (int di = 0; di < 3; di++) {
        char bd[4096]; snprintf(bd, sizeof bd, "%s/%s", path, dirs[di]);
        DIR *dir = opendir(bd);
        if (!dir) continue;
        struct dirent *de;
        while ((de = readdir(dir))) {
            if (de->d_name[0] == '.') continue;
            snprintf(cand, sizeof cand, "%s/%s", bd, de->d_name);
            if (stat(cand, &st) == 0 && S_ISREG(st.st_mode) && (st.st_mode & 0100)) {
                if (bin_inspect(cand, &d->binary) > 0) {
                    snprintf(d->binary_path, sizeof d->binary_path, "%s", cand);
                    d->has_binary = 1;
                    closedir(dir);
                    return;
                }
            }
        }
        closedir(dir);
    }
}

static void detect_architecture(ProjectDetail *d) {
    char *v = d->arch_verdict;
    v[0] = 0;
    strcat(v, "Primary: "); strcat(v, d->counts.primary_language);
    if (d->has_binary && (strstr(d->binary.gui, "GTK") || strstr(d->binary.gui, "Qt") || strstr(d->binary.gui, "X11"))) {
        strcat(v, " | GUI: "); strcat(v, d->binary.gui);
    } else {
        strcat(v, " | CLI/Headless");
    }
    if (d->counts.data > 1000) strcat(v, " | Data Engine: Flat-file DB (>1000 data files)");
    else if (d->counts.data > 0) strcat(v, " | Data: Local files");
    if (strstr(d->build_desc, "Make")) strcat(v, " | Build: Makefile");
    else if (strstr(d->build_desc, "Rust")) strcat(v, " | Build: Cargo");
    else if (strstr(d->build_desc, "CMake")) strcat(v, " | Build: CMake");
    if (d->has_binary) {
        for (int i = 0; i < d->binary.needed_count; i++) {
            if (strstr(d->binary.needed[i], "archive")) strcat(v, " | Processes: Archives");
            if (strstr(d->binary.needed[i], "sqlite")) strcat(v, " | Storage: SQLite");
            if (strstr(d->binary.needed[i], "curl")) strcat(v, " | Network: Curl");
        }
    }
}

int analyzer_project_detail(const char *path, ProjectDetail *out) {
    if (!path||!out) return -1;
    memset(out,0,sizeof *out);
    snprintf(out->path,sizeof out->path,"%s",path);
    snprintf(out->name,sizeof out->name,"%s",base_name(path));

    struct stat st;
    if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
        out->counts.binary = 1;
        out->counts.total_files = 1;
        out->counts.total_bytes = st.st_size;
        snprintf(out->counts.primary_language, sizeof out->counts.primary_language, "Binary (ELF)");
        snprintf(out->binary_path, sizeof out->binary_path, "%s", path);
        if (bin_inspect(path, &out->binary) > 0) out->has_binary = 1;
    } else {
        scan_tree(path,&out->counts,0);
        pick_primary_language(&out->counts);
    }

    for (size_t i=0;i<sizeof vcs_dirs/sizeof vcs_dirs[0];i++) {
        char p[A_PJ_MAXPATH]; snprintf(p,sizeof p,"%s/%s",path,vcs_dirs[i]);
        struct stat vst;
        if (lstat(p,&vst)==0 && S_ISDIR(vst.st_mode)) {
            char b[256]; snprintf(b,sizeof b,"Version control: %s present",vcs_dirs[i]+1);
            add_verdict(out,b,CONF_CONFIRMED);
        }
    }
    for (size_t i=0;i<sizeof markers/sizeof markers[0];i++) {
        char p[A_PJ_MAXPATH]; snprintf(p,sizeof p,"%s/%s",path,markers[i]);
        struct stat mst;
        if (lstat(p,&mst)==0) {
            char b[256]; snprintf(b,sizeof b,"Build system: %s",markers[i]);
            add_verdict(out,b,CONF_CONFIRMED);
        }
    }
    if (has_any_dir(path,test_dirs,(int)(sizeof test_dirs/sizeof test_dirs[0])))
        add_verdict(out,"Tests directory present",CONF_CONFIRMED);
    else
        add_verdict(out,"No test directory detected",CONF_INFERRED);

    if (out->counts.source > 0) {
        char b[256];
        snprintf(b,sizeof b,"Primary language: %s (%lu source files)",out->counts.primary_language,out->counts.source);
        add_verdict(out,b,CONF_CONFIRMED);
    }
    char b[256];
    snprintf(b,sizeof b,"Total: %lu files / %lu dirs / %llu bytes",
             out->counts.total_files,out->counts.total_dirs,
             (unsigned long long)out->counts.total_bytes);
    add_verdict(out,b,CONF_CONFIRMED);

    build_parse(path, out->build_desc, sizeof out->build_desc);
    if (!out->has_binary) find_binary(path, out->name, out);
    if (out->has_binary) {
        SecInfo sec; sec_inspect(out->binary_path, &sec);
        const char *pie_str    = sec.pie == 1 ? "Yes" : "No";
        const char *nx_str     = sec.nx == 1 ? "Yes" : (sec.nx == 0 ? "No" : "Unknown");
        const char *canary_str = sec.canary == 1 ? "Found" : "Not found";
        const char *relro_str  = sec.relro_full == 1 ? "Full"
                               : (sec.relro == 1 ? "Partial"
                               : (sec.relro == 0 ? "No" : "Unknown"));
        snprintf(out->sec_info, sizeof out->sec_info,
            "PIE:%s NX:%s Canary:%s(h) RELRO:%s",
            pie_str, nx_str, canary_str, relro_str);
        char bb[512];
        snprintf(bb, sizeof bb, "Binary: %s (%s, %s, %s)",
                 out->binary_path, out->binary.type, out->binary.machine, out->binary.gui);
        add_verdict(out, bb, CONF_CONFIRMED);
    }
    deps_resolve(out->name, out->dep_tree, sizeof out->dep_tree);
    detect_architecture(out);
    add_verdict(out, out->arch_verdict, CONF_CORRELATED);
    out->overall = out->verdict_count > 0 ? CONF_CONFIRMED : CONF_UNKNOWN;
    return 0;
}

static int cmp_name(const void *a, const void *b) {
    return strcmp(((const ProjectEntry*)a)->name,((const ProjectEntry*)b)->name);
}

int analyzer_list_projects(const char *root, ProjectEntry *out, int max) {
    if (!root||!out||max<=0) return -1;
    DIR *d = opendir(root); if (!d) return -1;
    struct dirent *de; int n = 0;
    while ((de = readdir(d)) && n < max) {
        if (de->d_name[0]=='.') continue;
        char p[A_PJ_MAXPATH]; snprintf(p,sizeof p,"%s/%s",root,de->d_name);
        struct stat st; if (lstat(p,&st)!=0||!S_ISDIR(st.st_mode)) continue;
        if (!is_project_dir(p)) continue;
        snprintf(out[n].path,sizeof out[n].path,"%s",p);
        snprintf(out[n].name,sizeof out[n].name,"%s",de->d_name);
        ProjectCounts c = {0}; scan_tree(p,&c,0);
        out[n].file_count = c.total_files;
        out[n].source_count = c.source;
        n++;
    }
    closedir(d);
    qsort(out,(size_t)n,sizeof *out,cmp_name);
    return n;
}

static void scan_system_bins(const char *dir, ProjectEntry *out, int *n, int max) {
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) && *n < max) {
        if (de->d_name[0] == '.') continue;
        char p[A_PJ_MAXPATH];
        snprintf(p, sizeof p, "%s/%s", dir, de->d_name);
        struct stat st;
        if (stat(p, &st) == 0 && S_ISREG(st.st_mode) && (st.st_mode & S_IXUSR)) {
            snprintf(out[*n].path, sizeof out[*n].path, "%s", p);
            snprintf(out[*n].name, sizeof out[*n].name, "%s", de->d_name);
            out[*n].file_count = 1;
            out[*n].source_count = 0;
            (*n)++;
        }
    }
    closedir(d);
}

int analyzer_list_projects_multi(const char *const *roots, int nroots, ProjectEntry *out, int max) {
    if (!roots || nroots <= 0 || !out || max <= 0) return -1;
    int n = 0;
    ProjectEntry tmp[256];
    for (int i = 0; i < nroots && n < max; i++) {
        if (!roots[i] || !*roots[i]) continue;
        int r = analyzer_list_projects(roots[i], tmp, 256);
        if (r <= 0) continue;
        for (int j = 0; j < r && n < max; j++) {
            int dup = 0;
            for (int k = 0; k < n; k++) {
                if (strcmp(out[k].path, tmp[j].path) == 0) { dup = 1; break; }
            }
            if (!dup) out[n++] = tmp[j];
        }
    }
    scan_system_bins("/usr/bin", out, &n, max);
    scan_system_bins("/usr/local/bin", out, &n, max);
    qsort(out, (size_t)n, sizeof *out, cmp_name);
    return n;
}
