/*
 * c2.c: the c2 tool, the command line and the REPL, on top of the compiler in c2.h.
 *
 *   c2                       a REPL: declarations stay, statements run, an expression shows its value
 *   c2 file.c [args...]      compile, JIT and run main(argc, argv); its result is the exit code
 *   c2 -C -b file.c > out.c  translate to C, the runtime in it   (c2 -h: every option)
 *
 * Build (MIR's sources are in 3rd/; no build system needed):
 *   cl /O2 /DNDEBUG /MT c2.c 3rd\mir.c 3rd\mir-gen.c                         (Windows: cl or clang-cl)
 *   cc -O2 -DNDEBUG -fno-tree-sra c2.c 3rd/mir.c 3rd/mir-gen.c -lm -ldl -lpthread -o c2
 * For c2 -rpmalloc: add -DC2_RPMALLOC and 3rd/c2-rpmalloc.c.
 * Built with -DC2_NO_MAIN it is the library alone, as c2.h with C2_IMPLEMENTATION is.
 */
#define C2_IMPLEMENTATION
#include "c2.h"
#include <sys/stat.h>

#ifndef C2_NO_MAIN
/* the folder of the running executable: the CLI searches it for <runtime/...> (the C² runtime) */
static void exe_dir(char *out, size_t n, const char *argv0) {
    out[0] = '\0';
#if defined(_WIN32)
    C2_DWORD k = GetModuleFileNameA(NULL, out, (C2_DWORD)n);
    if (k == 0 || k >= n) out[0] = '\0';
#elif defined(__APPLE__)
    unsigned sz = (unsigned)n;
    if (_NSGetExecutablePath(out, &sz) != 0) out[0] = '\0';
#else
    long k = (long)readlink("/proc/self/exe", out, n - 1);
    out[k > 0 ? k : 0] = '\0';
#endif
    if (!out[0]) snprintf(out, n, "%s", argv0);
    char *slash = NULL;
    for (char *p = out; *p; p++) if (*p == '/' || *p == '\\') slash = p;
    if (slash) *slash = '\0';
    else snprintf(out, n, ".");
}

/* ============================================================ c2 pkg: the package manager
   A package is a GitHub repository tagged with a topic: c2-package ones install into pkg/, the
   c2-package-dev ones into pkg/dev/ (both next to c2, or under $C2_PKG_DIR), each as pkg/<repo>/ with a
   .c2pkg file (owner/repo, topic, commit, ref): what c2 installed, and so may update or delete.  GitHub
   is the registry: its search lists them, a tarball of a commit is one.  #import "pkg/repo" then finds
   repo/repo.c2 (or repo/index.c2); #import "https://github.com/user/repo[@ref]" installs it first. */

typedef struct { char *p; size_t len, cap; } PBuf;     /* (the C heap's: c2.h's Buf is the compiler's) */
static void pb_append(PBuf *b, const char *d, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t c = b->cap ? b->cap * 2 : 4096;
        while (c < b->len + n + 1) c *= 2;
        char *np = realloc(b->p, c);
        if (!np) { fprintf(stderr, "c2 pkg: out of memory\n"); exit(1); }
        b->p = np, b->cap = c;
    }
    memcpy(b->p + b->len, d, n);
    b->len += n;
    b->p[b->len] = 0;
}
static void pb_emit(PBuf *b, const char *fmt, ...) {
    char tmp[2048];
    va_list a;
    va_start(a, fmt);
    int n = vsnprintf(tmp, sizeof tmp, fmt, a);
    va_end(a);
    pb_append(b, tmp, n < 0 ? 0 : (size_t)n < sizeof tmp ? (size_t)n : sizeof tmp - 1);
}

/* the bytes at url (malloc'd, NUL-ended; NULL: failed).  file:// reads a file (a mirror, a test);
   Windows: WinINet, loaded when first needed; elsewhere curl, then wget */
static int url_safe(const char *s) {                   /* no quotes or spaces: it goes into a command line */
    for (; *s; s++) if (!isalnum((unsigned char)*s) && !strchr("-._~:/?#[]@!$&()*+,;=%", *s)) return 0;
    return 1;
}
static char *download(const char *url, size_t *len) {
    *len = 0;
    if (!strncmp(url, "file://", 7)) {                 /* (?, &, = and : in the rest: _ in the file's name) */
        char path[2048];
        snprintf(path, sizeof path, "%s", url + 7);
        if (path[0] == '/' && isalpha((unsigned char)path[1]) && path[2] == ':') memmove(path, path + 1, strlen(path));   /* /C:/x */
        for (char *p = path; *p; p++) if (strchr("?&=", *p) || (*p == ':' && p != path + 1)) *p = '_';
        struct stat st;
        if (stat(path, &st) == 0 && (st.st_mode & S_IFMT) == S_IFDIR) strncat(path, "/index.json", sizeof path - strlen(path) - 1);
        FILE *f = fopen(path, "rb");
        if (!f) return NULL;
        PBuf b = {0};
        char tmp[65536];
        size_t n;
        while ((n = fread(tmp, 1, sizeof tmp, f)) > 0) pb_append(&b, tmp, n);
        fclose(f);
        pb_append(&b, "", 0);
        *len = b.len;
        return b.p;
    }
    if (!url_safe(url)) return NULL;
    const char *token = getenv("GITHUB_TOKEN");        /* (more than GitHub's 60 requests an hour) */
    if (token && (!*token || !url_safe(token) || !strstr(url, "github.com"))) token = NULL;
    PBuf b = {0};
#ifdef _WIN32
    static void *inet;
    typedef void *(__stdcall *open_t)(const char *, C2_DWORD, const char *, const char *, C2_DWORD);
    typedef void *(__stdcall *url_t)(void *, const char *, const char *, C2_DWORD, C2_DWORD, void *);
    typedef int (__stdcall *read_t)(void *, void *, C2_DWORD, C2_DWORD *);
    typedef int (__stdcall *query_t)(void *, C2_DWORD, void *, C2_DWORD *, C2_DWORD *);
    typedef int (__stdcall *close_t)(void *);
    if (!inet) inet = LoadLibraryA("wininet.dll");
    if (!inet) return NULL;
    open_t iopen = (open_t)GetProcAddress(inet, "InternetOpenA");
    url_t iurl = (url_t)GetProcAddress(inet, "InternetOpenUrlA");
    read_t iread = (read_t)GetProcAddress(inet, "InternetReadFile");
    query_t iquery = (query_t)GetProcAddress(inet, "HttpQueryInfoA");
    close_t iclose = (close_t)GetProcAddress(inet, "InternetCloseHandle");
    if (!iopen || !iurl || !iread || !iquery || !iclose) return NULL;
    void *net = iopen("c2", 0 /* INTERNET_OPEN_TYPE_PRECONFIG */, NULL, NULL, 0);
    if (!net) return NULL;
    char hdr[600] = "";
    if (token) snprintf(hdr, sizeof hdr, "Authorization: Bearer %s\r\n", token);
    void *h = iurl(net, url, hdr[0] ? hdr : NULL, (C2_DWORD)strlen(hdr), 0x80000000u | 0x00800000u /* RELOAD | SECURE */, NULL);
    int ok = h != NULL;
    if (ok) {
        C2_DWORD status = 0, sz = sizeof status;
        if (iquery(h, 19 | 0x20000000 /* STATUS_CODE | FLAG_NUMBER */, &status, &sz, NULL) && status >= 400) ok = 0;
        char tmp[65536];
        C2_DWORD got = 0;
        while (ok && iread(h, tmp, sizeof tmp, &got) && got > 0) pb_append(&b, tmp, got);
        iclose(h);
    }
    iclose(net);
    if (!ok) { free(b.p); return NULL; }
#else
    char cmd[4096];
    const char *tools[] = {"curl -fsSL -A c2 %s%s%s '%s' 2>/dev/null", "wget -qO- -U c2 %s%s%s '%s' 2>/dev/null"};
    for (int t = 0; t < 2 && !b.len; t++) {
        snprintf(cmd, sizeof cmd, tools[t], token ? (t ? "--header='Authorization: Bearer " : "-H 'Authorization: Bearer ") : "",
                 token ? token : "", token ? "'" : "", url);
        FILE *p = popen(cmd, "r");
        if (!p) continue;
        char tmp[65536];
        size_t n;
        while ((n = fread(tmp, 1, sizeof tmp, p)) > 0) pb_append(&b, tmp, n);
        if (pclose(p) != 0) { free(b.p); b.p = NULL; b.len = b.cap = 0; }
    }
    if (!b.len) { free(b.p); return NULL; }
#endif
    pb_append(&b, "", 0);
    *len = b.len;
    return b.p;
}

/* just enough JSON for GitHub's answers: a member of an object, a string's text */
static const char *json_ws(const char *p) { while (*p && isspace((unsigned char)*p)) p++; return p; }
static const char *json_skip(const char *p) {          /* past one value */
    p = json_ws(p);
    if (*p == '"') { for (p++; *p && *p != '"'; p++) if (*p == '\\' && p[1]) p++; return *p ? p + 1 : p; }
    if (*p == '{' || *p == '[') {
        char close = *p == '{' ? '}' : ']';
        p = json_ws(p + 1);
        while (*p && *p != close) {
            p = json_skip(p);                          /* a value, or a key and then ':' value */
            p = json_ws(p);
            if (*p == ':') p = json_skip(p + 1), p = json_ws(p);
            if (*p == ',') p = json_ws(p + 1);
        }
        return *p ? p + 1 : p;
    }
    while (*p && !strchr(",}] \t\r\n", *p)) p++;
    return p;
}
static const char *json_member(const char *obj, const char *key) {   /* obj at '{': the value of "key", or NULL */
    const char *p = json_ws(obj);
    if (*p != '{') return NULL;
    p = json_ws(p + 1);
    size_t kl = strlen(key);
    while (*p == '"') {
        const char *k = p + 1;
        const char *e = json_skip(p);
        int match = (size_t)(e - 1 - k) == kl && !strncmp(k, key, kl);
        p = json_ws(e);
        if (*p != ':') return NULL;
        p = json_ws(p + 1);
        if (match) return p;
        p = json_ws(json_skip(p));
        if (*p == ',') p = json_ws(p + 1);
    }
    return NULL;
}
static int json_text(const char *v, char *out, size_t n) {   /* a string's text ("" for null) */
    out[0] = 0;
    if (!v || *v != '"') return 0;
    size_t k = 0;
    for (v++; *v && *v != '"' && k + 1 < n; v++) {
        if (*v == '\\' && v[1]) {
            v++;
            char c = *v == 'n' ? ' ' : *v == 't' ? ' ' : *v == 'u' ? '?' : *v;
            if (*v == 'u') v += 4 <= (int)strlen(v + 1) ? 4 : 0;
            out[k++] = c;
        } else out[k++] = *v;
    }
    out[k] = 0;
    return 1;
}
static int json_has_text(const char *arr, const char *s) {   /* a ["a", "b"] array holds "s" */
    const char *p = json_ws(arr);
    if (!p || *p != '[') return 0;
    for (p = json_ws(p + 1); *p == '"'; ) {
        char t[256];
        json_text(p, t, sizeof t);
        if (!strcmp(t, s)) return 1;
        p = json_ws(json_skip(p));
        if (*p == ',') p = json_ws(p + 1);
    }
    return 0;
}

typedef struct { char root[2048]; int offline; } Pkg;
static FILE *pkg_out;                                  /* its [x] lines: stdout (c2 pkg), none (an #import) */
#define PKG_SAY(...) (pkg_out ? fprintf(pkg_out, __VA_ARGS__) : 0)
static const char *pkg_topics[2] = {"c2-package", "c2-package-dev"};
static const char *pkg_dirs[2] = {"pkg", "pkg/dev"};
static const char *pkg_api(void) { const char *a = getenv("C2_PKG_API"); return a && *a ? a : "https://api.github.com"; }
static const char *pkg_tar(void) { const char *a = getenv("C2_PKG_TAR"); return a && *a ? a : "https://codeload.github.com"; }
static int pkg_name_ok(const char *s) {                /* owner, repo, ref: no paths, no quotes */
    if (!*s || *s == '.' || *s == '-') return 0;
    for (; *s; s++) if (!isalnum((unsigned char)*s) && !strchr("-._", *s)) return 0;
    return 1;
}
static int pkg_mkdir(const char *p) {
#ifdef _WIN32
    return _mkdir(p);
#else
    return mkdir(p, 0755);
#endif
}
static int pkg_run(const char *fmt, const char *a, const char *b) {   /* a command on two checked paths */
    for (const char *s = a; *s; s++) if (*s == '"' || *s == '\'' || *s == '`' || *s == '$' || *s == '\n') return -1;
    for (const char *s = b ? b : ""; *s; s++) if (*s == '"' || *s == '\'' || *s == '`' || *s == '$' || *s == '\n') return -1;
    char cmd[8192];
    snprintf(cmd, sizeof cmd, fmt, a, b ? b : "");
    return system(cmd);
}
static void pkg_remove_tree(const char *dir) {
#ifdef _WIN32
    char d[2048];
    snprintf(d, sizeof d, "%s", dir);
    for (char *p = d; *p; p++) if (*p == '/') *p = '\\';
    pkg_run("rmdir /s /q \"%s\" >nul 2>nul%s", d, NULL);
#else
    pkg_run("rm -rf \"%s\"%s", dir, NULL);
#endif
}
/* what's installed for repo: its .c2pkg (owner/repo, topic, commit, ref) and folder; 0: nothing */
static int pkg_installed(Pkg *pk, const char *repo, char *who, char *commit, char *ref, char *folder) {
    for (int d = 0; d < 2; d++) {
        char f[2300];
        snprintf(folder, 2100, "%s/%s/%s", pk->root, pkg_dirs[d], repo);
        snprintf(f, sizeof f, "%s/.c2pkg", folder);
        FILE *fp = fopen(f, "r");
        if (!fp) continue;
        char line[4][256] = {"", "", "", ""};
        for (int i = 0; i < 4 && fgets(line[i], sizeof line[i], fp); i++) line[i][strcspn(line[i], "\r\n")] = 0;
        fclose(fp);
        if (who) strcpy(who, line[0]);
        if (commit) strcpy(commit, line[2]);
        if (ref) strcpy(ref, line[3]);
        return d + 1;
    }
    return 0;
}

/* owner/repo's topic (0 stable, 1 experimental, -1 neither), default branch, description */
static int pkg_repo_info(const char *owner, const char *repo, char *branch, char *desc, char *err) {
    char url[1024];
    snprintf(url, sizeof url, "%s/repos/%s/%s", pkg_api(), owner, repo);
    size_t n;
    char *j = download(url, &n);
    if (!j) { sprintf(err, "github.com/%s/%s: not found (or no network: curl, wget)", owner, repo); return -2; }
    json_text(json_member(j, "default_branch"), branch, 128);
    if (desc) json_text(json_member(j, "description"), desc, 512);
    const char *topics = json_member(j, "topics");
    int t = json_has_text(topics, pkg_topics[0]) ? 0 : json_has_text(topics, pkg_topics[1]) ? 1 : -1;
    free(j);
    if (!branch[0]) strcpy(branch, "HEAD");
    return t;
}

/* a repository's name that can't be a package's: "dev" (pkg/dev/ holds the experimental ones), in any case
   (Windows' and macOS's folders ignore it) */
static int pkg_repo_reserved(const char *repo) {
    return (repo[0] | 32) == 'd' && (repo[1] | 32) == 'e' && (repo[2] | 32) == 'v' && !repo[3];
}
/* install owner/repo at ref ("" its default branch): the tarball of that commit into pkg/ or pkg/dev/ */
static void pkg_real(const char *in, char *out, size_t n);
static int pkg_add(Pkg *pk, const char *owner, const char *repo, const char *ref, const char *commit_want, int quiet, char *folder_out) {
    char err[512] = "", branch[128] = "", who[300], commit[128], iref[256], folder[2100];
    if (!pkg_name_ok(owner) || !pkg_name_ok(repo) || (*ref && !pkg_name_ok(ref))) { fprintf(stderr, "c2 pkg: '%s/%s%s%s' isn't a user/repo[@ref]\n", owner, repo, *ref ? "@" : "", ref); return 1; }
    if (pkg_repo_reserved(repo)) { fprintf(stderr, "c2 pkg: %s/%s: 'dev' can't be a package's name (pkg/dev/ is the experimental ones' folder)\n", owner, repo); return 1; }
    int have = pkg_installed(pk, repo, who, commit, iref, folder);
    char me[300];
    snprintf(me, sizeof me, "%s/%s", owner, repo);
    if (have && strcmp(who, me)) { fprintf(stderr, "c2 pkg: %s is %s's already (in %s): c2 pkg del %s first\n", repo, who, folder, who); return 1; }
    if (have && !strcmp(iref, ref) && (!commit_want || !strcmp(commit, commit_want))) {
        if (!quiet) PKG_SAY("[x] %s: already in %s\n", me, pkg_dirs[have - 1]);
        if (folder_out) strcpy(folder_out, folder);
        return 0;
    }
    if (pk->offline) { fprintf(stderr, "c2 pkg: %s isn't installed, and --offline\n", me); return 1; }
    int topic = pkg_repo_info(owner, repo, branch, NULL, err);
    int no_api = topic == -2;                          /* GitHub's API didn't answer (60 requests an hour per address
                                                          without $GITHUB_TOKEN; CI machines share theirs): the
                                                          tarball alone, from codeload, which has no such limit */
    if (no_api) fprintf(stderr, "c2 pkg: warning: GitHub's API didn't answer about %s (its limit: 60 requests an hour, "
                                "more with $GITHUB_TOKEN): downloading it without its topic, into pkg/dev/\n", me);
    else if (topic < 0) fprintf(stderr, "c2 pkg: warning: %s has neither topic (%s, %s): into pkg/dev/, as experimental\n", me, pkg_topics[0], pkg_topics[1]);
    int d = topic == 0 ? 0 : 1;
    char sha[128] = "";
    if (commit_want && *commit_want) snprintf(sha, sizeof sha, "%s", commit_want);
    else if (no_api) snprintf(sha, sizeof sha, "%s", *ref ? ref : "HEAD");   /* (codeload takes a branch or tag too) */
    else {
        char url[1024];
        snprintf(url, sizeof url, "%s/repos/%s/%s/commits/%s", pkg_api(), owner, repo, *ref ? ref : branch);
        size_t n;
        char *j = download(url, &n);
        if (j) json_text(json_member(j, "sha"), sha, sizeof sha), free(j);
        if (!sha[0] || !pkg_name_ok(sha)) { fprintf(stderr, "c2 pkg: %s: no commit for '%s'\n", me, *ref ? ref : branch); return 1; }
    }
    char url[1024], dir[2100], tmpdir[2200], tgz[2300];
    snprintf(url, sizeof url, "%s/%s/%s/tar.gz/%s", pkg_tar(), owner, repo, sha);
    size_t n;
    char *tar = download(url, &n);
    if (!tar || n < 2) {
        free(tar);
        if (no_api) fprintf(stderr, "c2 pkg: %s\n", err);   /* (not there either: no such repository, or no network) */
        else fprintf(stderr, "c2 pkg: %s: the download of %.12s failed\n", me, sha);
        return 1;
    }
    pkg_mkdir(pk->root);
    char root[2048];                                   /* (its real path: tar won't unpack through a link, as */
    pkg_real(pk->root, root, sizeof root);             /* C:\prj\c2 -> C:\prj\compiler.c is) */
    snprintf(dir, sizeof dir, "%s/%s", root, pkg_dirs[0]);
    pkg_mkdir(dir);                                    /* (pkg/, then pkg/dev/ in it) */
    snprintf(dir, sizeof dir, "%s/%s", root, pkg_dirs[d]);
    pkg_mkdir(dir);
    snprintf(dir, sizeof dir, "%s/%s/%s", root, pkg_dirs[d], repo);
    snprintf(tmpdir, sizeof tmpdir, "%s.new", dir);
    snprintf(tgz, sizeof tgz, "%s.tar.gz", dir);
    FILE *f = fopen(tgz, "wb");
    int ok = f && fwrite(tar, 1, n, f) == n;
    if (f) fclose(f);
    free(tar);
    pkg_remove_tree(tmpdir);
    ok = ok && pkg_mkdir(tmpdir) == 0 && pkg_run("tar -xzf \"%s\" -C \"%s\" --strip-components=1", tgz, tmpdir) == 0;
    remove(tgz);
    if (!ok) { pkg_remove_tree(tmpdir); fprintf(stderr, "c2 pkg: %s: couldn't unpack it (tar)\n", me); return 1; }
    char meta[2400];
    snprintf(meta, sizeof meta, "%s/.c2pkg", tmpdir);
    f = fopen(meta, "w");
    if (f) fprintf(f, "%s\n%s\n%s\n%s\n", me, topic < 0 ? "" : pkg_topics[topic], sha, ref), fclose(f);
    if (have) pkg_remove_tree(folder);                 /* (an update: the old one out, the new one in) */
    if (rename(tmpdir, dir) != 0) { pkg_remove_tree(tmpdir); fprintf(stderr, "c2 pkg: %s: couldn't move it into %s\n", me, dir); return 1; }
    PKG_SAY("[x] %s %s %.12s into %s/%s\n", have ? "updated" : "added", me, sha, pkg_dirs[d], repo);
    if (folder_out) strcpy(folder_out, dir);
    return 0;
}

static int pkg_del(Pkg *pk, const char *owner, const char *repo) {
    char who[300], folder[2100], me[300];
    snprintf(me, sizeof me, "%s/%s", owner, repo);
    if (!pkg_name_ok(repo) || !pkg_installed(pk, repo, who, NULL, NULL, folder) || (*owner && strcmp(who, me))) {
        PKG_SAY("[ ] %s: not installed by c2 pkg\n", me);
        return 0;
    }
    pkg_remove_tree(folder);
    PKG_SAY("[x] deleted %s\n", who);
    return 0;
}

static int pkg_syn(Pkg *pk, const char *owner, const char *repo) {   /* a newer commit of its ref: in */
    char who[300], commit[128], ref[256], folder[2100], branch[128] = "", err[512] = "", sha[128] = "";
    if (!pkg_name_ok(repo) || !pkg_installed(pk, repo, who, commit, ref, folder)) { PKG_SAY("[ ] %s/%s: not installed\n", owner, repo); return 0; }
    char o[256];
    snprintf(o, sizeof o, "%.*s", (int)strcspn(who, "/"), who);
    if (pkg_repo_info(o, repo, branch, NULL, err) == -2) { fprintf(stderr, "c2 pkg: %s\n", err); return 1; }
    char url[1024];
    snprintf(url, sizeof url, "%s/repos/%s/%s/commits/%s", pkg_api(), o, repo, *ref ? ref : branch);
    size_t n;
    char *j = download(url, &n);
    if (j) json_text(json_member(j, "sha"), sha, sizeof sha), free(j);
    if (!sha[0]) { fprintf(stderr, "c2 pkg: %s: no commit for '%s'\n", who, *ref ? ref : branch); return 1; }
    if (!strcmp(sha, commit)) { PKG_SAY("[x] synced %s (%.12s)\n", who, sha); return 0; }
    return pkg_add(pk, o, repo, ref, sha, 1, NULL);
}

/* the packages GitHub lists under both topics: "owner/repo\tdescription\ttopic" lines */
static char *pkg_list(void) {
    PBuf out = {0};
    for (int t = 0; t < 2; t++) {
        char url[1024];
        snprintf(url, sizeof url, "%s/search/repositories?q=topic:%s&sort=name&order=asc&per_page=100", pkg_api(), pkg_topics[t]);
        size_t n;
        char *j = download(url, &n);
        if (!j) continue;
        const char *items = json_member(j, "items");
        if (items && *items == '[') {
            for (const char *p = json_ws(items + 1); *p == '{'; ) {
                char name[300], desc[512];
                json_text(json_member(p, "full_name"), name, sizeof name);
                json_text(json_member(p, "description"), desc, sizeof desc);
                if (name[0]) pb_emit(&out, "%s\t%s\t%d\n", name, desc, t);
                p = json_ws(json_skip(p));
                if (*p == ',') p = json_ws(p + 1);
            }
        }
        free(j);
    }
    pb_append(&out, "", 0);
    return out.p;
}

/* c2 pkg new name: a package's folder, ready to push to GitHub and tag */
static int pkg_new(const char *name) {
    int ok = pkg_name_ok(name);
    for (const char *c = name; ok && *c; c++) ok = isalnum((unsigned char)*c) || *c == '_';   /* (a C name: its */
    if (!ok || isdigit((unsigned char)name[0])) {                                                 /* functions' prefix) */
        fprintf(stderr, "c2 pkg new: '%s': a package's name is a C name (letters, digits, _)\n", name);
        return 1;
    }
    if (pkg_repo_reserved(name)) { fprintf(stderr, "c2 pkg new: 'dev' can't be a package's name (pkg/dev/ is the experimental ones' folder)\n"); return 1; }
    struct stat st;
    if (stat(name, &st) == 0) { fprintf(stderr, "c2 pkg new: %s already exists\n", name); return 1; }
    if (pkg_mkdir(name) != 0) { fprintf(stderr, "c2 pkg new: can't make %s/\n", name); return 1; }
    static const struct { const char *file, *text; } files[] = {   /* (each %s: the name) */
        {"%s/%s.c2",
         "// %s: what it is, in a line.  #import \"pkg/%s\" (after c2 pkg add you/%s),\n"
         "// or #import \"https://github.com/you/%s\"\n"
         "\n"
         "// what the module offers is [[export]]ed: the rest is its own\n"
         "[[export]] int %s_twice(int x) { return 2 * x; }\n"},
        {"%s/demo.c2",
         "// c2 demo.c2: %s at work\n"
         "#import \"%s\"\n"
         "int main() {\n"
         "    printf(\"%%d\\n\", %s_twice(21));\n"
         "    return 0;\n"
         "}\n"},
        {"%s/test.c2",
         "// c2 test.c2: its checks (an exit code that isn't 0: a failure)\n"
         "#import \"%s\"\n"
         "#import \"runtime/unittest\"\n"
         "int main() {\n"
         "    suite(\"%s\");\n"
         "    test_eq(%s_twice(21), 42);\n"
         "    test_eq(%s_twice(0), 0);\n"
         "}\n"},
        {"%s/README.md",
         "# %s\n"
         "\n"
         "A C² module.  Install it with `c2 pkg add you/%s`, then `#import \"pkg/%s\"`; or import it by its URL:\n"
         "\n"
         "```c\n#import \"https://github.com/you/%s\"\n```\n"
         "\n"
         "Publish: push this folder as a GitHub repository named `%s`, and add the topic `c2-package-dev`\n"
         "(or `c2-package` once it is) in the repository's About settings.  `c2 pkg dir` lists it then.\n"},
    };
    for (size_t i = 0; i < sizeof files / sizeof files[0]; i++) {
        char path[600];
        snprintf(path, sizeof path, files[i].file, name, name);
        FILE *f = fopen(path, "w");
        if (!f) { fprintf(stderr, "c2 pkg new: can't write %s\n", path); return 1; }
        fprintf(f, files[i].text, name, name, name, name, name, name, name);
        fclose(f);
        printf("  %s\n", path);
    }
    printf("[x] %s/: try it (cd %s, c2 demo.c2, c2 test.c2); publishing: docs/PACKAGES.md\n", name, name);
    return 0;
}

/* a folder's real path, links and junctions followed (as given, if that fails) */
#if defined(_WIN32) && !defined(__C2C__)
__declspec(dllimport) void *__stdcall CreateFileA(const char *, C2_DWORD, C2_DWORD, void *, C2_DWORD, C2_DWORD, void *);
__declspec(dllimport) C2_DWORD __stdcall GetFinalPathNameByHandleA(void *, char *, C2_DWORD, C2_DWORD);
__declspec(dllimport) int __stdcall CloseHandle(void *);
#endif
static void pkg_real(const char *in, char *out, size_t n) {
    snprintf(out, n, "%s", in);
#if defined(_WIN32) && !defined(__C2C__)
    void *h = CreateFileA(in, 0, 7 /* share all */, NULL, 3 /* OPEN_EXISTING */, 0x02000000 /* BACKUP_SEMANTICS: a folder */, NULL);
    if (h == (void *)(intptr_t)-1) return;
    char buf[2048];
    C2_DWORD k = GetFinalPathNameByHandleA(h, buf, sizeof buf, 0);
    CloseHandle(h);
    if (k == 0 || k >= sizeof buf) return;
    const char *r = buf;
    if (!strncmp(r, "\\\\?\\UNC\\", 8)) { snprintf(out, n, "\\\\%s", r + 8); return; }
    if (!strncmp(r, "\\\\?\\", 4)) r += 4;          /* \\?\C:\... -> C:\... */
    snprintf(out, n, "%s", r);
#elif !defined(__C2C__)
    char *r = realpath(in, NULL);
    if (r) snprintf(out, n, "%s", r), free(r);
#endif
}
static int pkg_one(Pkg *pk, const char *cmd, const char *spec);
static int pkg_is_source(const char *s);
static int pkg_scan(Pkg *pk, const char *path, char (*seen)[1024], int *nseen);
static int file_exists(const char *path);
static int pkg_main(Pkg *pk, int argc, char **argv) {
    const char *cmd = argc > 0 ? argv[0] : "";
    if (!strcmp(cmd, "dir") || !strcmp(cmd, "list")) {
        char *l = pkg_list();
        if (!l[0]) { fprintf(stderr, "c2 pkg: no list from GitHub (no network: curl, wget?)\n"); free(l); return 1; }
        for (char *line = l; *line; ) {
            char *e = strchr(line, '\n');
            *e = 0;
            char *t1 = strchr(line, '\t'), *t2 = strrchr(line, '\t');
            *t1 = 0, *t2 = 0;
            const char *repo = strchr(line, '/') ? strchr(line, '/') + 1 : line;
            char who[300] = "";
            int have = pkg_installed(pk, repo, who, NULL, NULL, (char[2100]){0}) && !strcmp(who, line);
            PKG_SAY("[%c] %-7s %-32s %s\n", have ? 'x' : ' ', pkg_dirs[t2[1] - '0'], line, t1 + 1);
            line = e + 1;
        }
        free(l);
        return 0;
    }
    if (!strcmp(cmd, "new") && argc == 2) return pkg_new(argv[1]);
    if ((strcmp(cmd, "add") && strcmp(cmd, "del") && strcmp(cmd, "syn")) || argc < 2) {
        fprintf(stderr, "c2 pkg dir                          the packages (GitHub topics %s: pkg/, %s: pkg/dev/)\n"
                        "c2 pkg add|del|syn user/repo[@ref]  install (a branch, tag or commit), remove, update one\n"
                        "c2 pkg add|del|syn *                every listed one (add), every installed one (del, syn)\n"
                        "c2 pkg add|del|syn @list.txt        each user/repo in the file\n"
                        "c2 pkg add main.c2                  each package the program #imports by URL, at the refs it names\n"
                        "c2 pkg new name                     a package to publish: name/ with name.c2, a demo, a test, a README\n"
                        "  into %s (or $C2_PKG_DIR); then #import \"pkg/repo\" (or \"pkg/dev/repo\")\n", pkg_topics[0], pkg_topics[1], pk->root);
        return 1;
    }
    int rc = 0;
    for (int i = 1; i < argc; i++) {
        const char *spec = argv[i];
        if (spec[0] == '@') {                          /* @list.txt: one per line */
            FILE *f = fopen(spec + 1, "r");
            if (!f) { fprintf(stderr, "c2 pkg: can't read %s\n", spec + 1); rc = 1; continue; }
            char line[512];
            while (fgets(line, sizeof line, f)) {
                line[strcspn(line, "\r\n#")] = 0;
                char *s = line;
                while (isspace((unsigned char)*s)) s++;
                if (*s) rc |= pkg_one(pk, cmd, s);
            }
            fclose(f);
        } else if (!strcmp(spec, "*")) {
            if (!strcmp(cmd, "add")) {
                char *l = pkg_list();
                for (char *line = l; *line; ) {
                    char *e = strchr(line, '\n');
                    *e = 0;
                    line[strcspn(line, "\t")] = 0;
                    rc |= pkg_one(pk, cmd, line);
                    line = e + 1;
                }
                free(l);
            } else {
                for (int d = 0; d < 2; d++) {          /* what's installed: each folder's .c2pkg */
                    char cmdl[2300], dir[2100];
                    snprintf(dir, sizeof dir, "%s/%s", pk->root, pkg_dirs[d]);
#ifdef _WIN32
                    struct _finddata_t fd;
                    snprintf(cmdl, sizeof cmdl, "%s\\*", dir);
                    long long h = _findfirst(cmdl, &fd);
                    if (h == -1) continue;
                    do {
                        char who[300];
                        if ((fd.attrib & _A_SUBDIR) && fd.name[0] != '.' && pkg_installed(pk, fd.name, who, NULL, NULL, (char[2100]){0}))
                            rc |= pkg_one(pk, cmd, who);
                    } while (_findnext(h, &fd) == 0);
                    _findclose(h);
#else
                    snprintf(cmdl, sizeof cmdl, "ls \"%s\" 2>/dev/null", dir);
                    FILE *p = popen(cmdl, "r");
                    char name[512];
                    while (p && fgets(name, sizeof name, p)) {
                        char who[300];
                        name[strcspn(name, "\r\n")] = 0;
                        if (pkg_name_ok(name) && pkg_installed(pk, name, who, NULL, NULL, (char[2100]){0})) rc |= pkg_one(pk, cmd, who);
                    }
                    if (p) pclose(p);
#endif
                }
            }
        } else if (!strcmp(cmd, "add") && pkg_is_source(spec) && !strstr(spec, "github.com/")) {   /* c2 pkg add main.c2 */
            static char seen[256][1024];
            int nseen = 0;
            rc |= pkg_scan(pk, spec, seen, &nseen);
        } else rc |= pkg_one(pk, cmd, spec);
    }
    return rc;
}
/* c2 pkg add main.c2: each package the program #imports by URL (at the refs it names), the program's own
   modules (#import "x": x.c2 next to it) searched too, and each package's main file (its dependencies) */
static char *pkg_read(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    PBuf b = {0};
    char chunk[4096];
    size_t n;
    while ((n = fread(chunk, 1, sizeof chunk, f)) > 0) pb_append(&b, chunk, n);
    fclose(f);
    pb_append(&b, "", 1);
    return b.p;
}
static int pkg_is_source(const char *s) {
    size_t n = strlen(s);
    static const char *ext[] = {".c2", ".c", ".h2", ".h", ".md", ".txt"};
    for (size_t i = 0; i < sizeof ext / sizeof ext[0]; i++) {
        size_t e = strlen(ext[i]);
        if (n > e && !strcmp(s + n - e, ext[i])) return 1;
    }
    return 0;
}
static int pkg_scan(Pkg *pk, const char *path, char (*seen)[1024], int *nseen) {
    for (int i = 0; i < *nseen; i++) if (!strcmp(seen[i], path)) return 0;
    if (*nseen < 256) snprintf(seen[(*nseen)++], 1024, "%s", path);
    char *text = pkg_read(path);
    if (!text) { fprintf(stderr, "c2 pkg: can't read %s\n", path); return 1; }
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", path);
    char *sl = strrchr(dir, '/'), *bs = strrchr(dir, '\\');
    if (bs > sl) sl = bs;
    if (sl) sl[1] = 0; else dir[0] = 0;
    int rc = 0;
    for (char *l = text; *l; ) {
        char *e = strchr(l, '\n');
        if (e) *e = 0;
        char *p = l;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#') {
            p++;
            while (*p == ' ' || *p == '\t') p++;
            if (!strncmp(p, "import", 6) && (p[6] == ' ' || p[6] == '\t')) {
                p += 6;
                while (*p == ' ' || *p == '\t') p++;
                char *q = *p == '"' ? strchr(p + 1, '"') : NULL;
                if (q) {
                    char name[1024];
                    snprintf(name, sizeof name, "%.*s", (int)(q - p - 1), p + 1);
                    if (!strncmp(name, "https://", 8) || !strncmp(name, "http://", 7)) {
                        const char *spec = strstr(name, "github.com/");
                        if (!spec) { fprintf(stderr, "%s: only github.com/user/repo packages: %s\n", path, name); rc = 1; }
                        else if (pkg_one(pk, "add", spec)) rc = 1;
                        else {                         /* its dependencies: its main file's #imports */
                            char repo[256], who[300], folder[2100], main_file[2400];
                            const char *r = strchr(spec + 11, '/');
                            snprintf(repo, sizeof repo, "%.*s", r ? (int)strcspn(r + 1, "@/") : 0, r ? r + 1 : "");
                            if (*repo && pkg_installed(pk, repo, who, NULL, NULL, folder)) {
                                snprintf(main_file, sizeof main_file, "%s/%s.c2", folder, repo);
                                if (!file_exists(main_file)) snprintf(main_file, sizeof main_file, "%s/index.c2", folder);
                                if (file_exists(main_file)) rc |= pkg_scan(pk, main_file, seen, nseen);
                            }
                        }
                    } else if (strncmp(name, "pkg/", 4)) {   /* the program's own module */
                        char f[2200];
                        const char *base = strrchr(name, '/') ? strrchr(name, '/') + 1 : name;
                        const char *try_[3] = {"%s%s", "%s%s.c2", "%s%s/%s.c2"};
                        for (int k = 0; k < 3; k++) {
                            snprintf(f, sizeof f, try_[k], dir, name, base);
                            if (pkg_is_source(f) && file_exists(f)) { rc |= pkg_scan(pk, f, seen, nseen); break; }
                        }
                    }
                }
            }
        }
        if (!e) break;
        l = e + 1;
    }
    free(text);
    return rc;
}

static int pkg_one(Pkg *pk, const char *cmd, const char *spec) {   /* user/repo[@ref] */
    char owner[256] = "", repo[256] = "", ref[256] = "";
    if (!strncmp(spec, "https://github.com/", 19)) spec += 19;
    else if (!strncmp(spec, "github.com/", 11)) spec += 11;
    const char *slash = strchr(spec, '/'), *at = strchr(spec, '@');
    if (!slash) { fprintf(stderr, "c2 pkg: '%s' isn't a user/repo\n", spec); return 1; }
    snprintf(owner, sizeof owner, "%.*s", (int)(slash - spec), spec);
    snprintf(repo, sizeof repo, "%.*s", at ? (int)(at - slash - 1) : (int)strlen(slash + 1), slash + 1);
    if (at) snprintf(ref, sizeof ref, "%s", at + 1);
    size_t rl = strlen(repo);
    if (rl > 4 && !strcmp(repo + rl - 4, ".git")) repo[rl - 4] = 0;
    if (rl && repo[strlen(repo) - 1] == '/') repo[strlen(repo) - 1] = 0;
    if (!strcmp(cmd, "add")) return pkg_add(pk, owner, repo, ref, NULL, 0, NULL);
    if (!strcmp(cmd, "del")) return pkg_del(pk, owner, repo);
    return pkg_syn(pk, owner, repo);
}

/* #import "https://github.com/user/repo[@ref]": the folder the installed package is in, installed first if
   it's missing or at another ref (as c2 pkg add would; said on stderr).  When that fails: an error
   naming the c2 pkg add to run.  To pin a version, the program says it: @tag, @branch or @commit. */
static const char *pkg_fetch(void *user, const char *url) {
    Pkg *pk = user;
    static char out[2600];
    const char *s = url;
    if (!strncmp(s, "https://", 8)) s += 8; else if (!strncmp(s, "http://", 7)) s += 7;
    if (strncmp(s, "github.com/", 11)) { snprintf(out, sizeof out, "!only github.com/user/repo modules (for now)"); return out; }
    s += 11;
    char owner[256], repo[256], ref[256] = "", who[300], commit[128] = "", iref[256], folder[2100];
    const char *slash = strchr(s, '/'), *at = strchr(s, '@');
    if (!slash) { snprintf(out, sizeof out, "!github.com/user/repo expected"); return out; }
    snprintf(owner, sizeof owner, "%.*s", (int)(slash - s), s);
    snprintf(repo, sizeof repo, "%.*s", at ? (int)(at - slash - 1) : (int)strlen(slash + 1), slash + 1);
    if (at) snprintf(ref, sizeof ref, "%s", at + 1);
    if (!pkg_name_ok(owner) || !pkg_name_ok(repo) || (*ref && !pkg_name_ok(ref))) { snprintf(out, sizeof out, "!not a github.com/user/repo[@ref]"); return out; }
    char me[800];
    snprintf(me, sizeof me, "%s/%s%s%s", owner, repo, *ref ? "@" : "", ref);
    int have = pkg_installed(pk, repo, who, commit, iref, folder);
    char got[800];
    snprintf(got, sizeof got, "%s%s%s", who, *iref ? "@" : "", iref);
    if (!have || strcmp(got, me)) {
        fprintf(stderr, "c2: fetching github.com/%s%s%s\n", me, have ? ", replacing " : "", have ? got : "");
        if (pkg_add(pk, owner, repo, ref, NULL, 1, folder)) {
            snprintf(out, sizeof out, "!couldn't install it (above): c2 pkg add %s", me);
            return out;
        }
    }
    snprintf(out, sizeof out, "%s", folder);
    return out;
}

/* c2 without sources: a read-eval-print loop, as python's or lua's.  Each input is compiled with the
   earlier ones that declared something (as "<session>", the new one as "<repl>"); a declaration joins
   them, anything else runs once in a function of its own; an expression without a ';' prints its value.
   The session's globals persist across the recompiles (hot reload), and each initializer runs once. */
typedef struct { char *text; } ReplChunk;
static ReplChunk *repl_chunks;
static int repl_nchunks, repl_cap;

static int repl_ident(char c) { return isalnum((unsigned char)c) || c == '_'; }

/* how deep text leaves its brackets open (outside strings, characters and comments): more lines wanted */
static int repl_depth(const char *t) {
    int depth = 0;
    for (const char *p = t; *p; p++) {
        if (*p == '"' || *p == '\'') {
            char q = *p++;
            while (*p && *p != q) { if (*p == '\\' && p[1]) p++; p++; }
            if (!*p) return depth + 1;                 /* an open string: more to come */
        } else if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; if (!*p) break; }
        else if (p[0] == '/' && p[1] == '*') {
            const char *e = strstr(p + 2, "*/");
            if (!e) return depth + 1;
            p = e + 1;
        } else if (*p == '(' || *p == '[' || *p == '{') depth++;
        else if (*p == ')' || *p == ']' || *p == '}') depth--;
    }
    return depth;
}

/* a control statement still waiting for its body (for (...) on a line of its own) */
static int repl_unfinished(const char *t) {
    while (isspace((unsigned char)*t)) t++;
    static const char *kw[] = {"if", "for", "while", "switch", "do", "else", NULL};
    int control = 0;
    for (int k = 0; kw[k] && !control; k++) {
        size_t n = strlen(kw[k]);
        control = !strncmp(t, kw[k], n) && !repl_ident(t[n]);
    }
    size_t n = strlen(t);
    while (n && isspace((unsigned char)t[n - 1])) n--;
    if (n && strchr("+-*/%&|^=<>,?:.", t[n - 1]) && !(n >= 2 && t[n - 2] == t[n - 1] && strchr("+-", t[n - 1])))
        return 1;                                      /* 1 + ...: an operator still waiting for its operand (not x++) */
    return control && n && t[n - 1] != ';' && t[n - 1] != '}';
}

/* does the chunk declare name at its outermost level (a function, a global, a typedef; inner: an enumerator)?
   Its declarator, not a use: followed by ( = ; , [ and before any '=' of its declaration; a tag, defined:
   struct name { */
static int repl_declares(const char *t, const char *name, int inner) {
    size_t n = strlen(name);
    int depth = 0, after_eq = 0;
    for (const char *p = t; *p; p++) {
        if (*p == '"' || *p == '\'') { char q = *p++; while (*p && *p != q) { if (*p == '\\' && p[1]) p++; p++; } if (!*p) break; }
        else if (*p == '{' || *p == '(' || *p == '[') depth++;
        else if (*p == '}' || *p == ')' || *p == ']') depth--;
        else if (*p == '=' && depth == 0) after_eq = 1;
        else if ((*p == ';' || *p == ',') && depth == 0) after_eq = 0;
        else if (!strncmp(p, name, n) && !repl_ident(p[n]) && (p == t || !repl_ident(p[-1]))) {
            const char *z = p + n, *a = p;
            while (isspace((unsigned char)*z)) z++;
            while (a > t && isspace((unsigned char)a[-1])) a--;
            if (inner) { if (depth > 0 && (*z == ',' || *z == '=' || *z == '}')) return 1; continue; }
            if (depth != 0 || after_eq || (a > t && (a[-1] == '.' || a[-1] == '>'))) continue;
            int tag = (a - t >= 6 && !strncmp(a - 6, "struct", 6)) || (a - t >= 5 && !strncmp(a - 5, "union", 5))
                   || (a - t >= 4 && !strncmp(a - 4, "enum", 4));
            if (tag ? *z == '{' : (*z && strchr("(=;,[", *z) != NULL)) return 1;
        }
    }
    return 0;
}

/* a call (f(x); at the prompt is never C's old implicit-int declaration of f) */
static int repl_call_first(const char *t) {
    static const char *types[] = {"struct", "union", "enum", "typedef", "static", "extern", "const", "volatile", "unsigned",
                                  "signed", "void", "char", "short", "int", "long", "float", "double", "auto", "let",
                                  "inline", "register", "_Bool", "bool", NULL};
    const char *e = t;
    while (repl_ident(*e)) e++;
    if (e == t) return 0;
    for (int k = 0; types[k]; k++) if ((size_t)(e - t) == strlen(types[k]) && !strncmp(t, types[k], e - t)) return 0;
    while (isspace((unsigned char)*e)) e++;
    if (*e != '(') return 0;
    int depth = 0;                                     /* array(int) a;: a type, then what it declares */
    for (; *e; e++) {
        if (*e == '(') depth++;
        else if (*e == ')' && --depth == 0) break;
    }
    if (!*e) return 1;
    for (e++; isspace((unsigned char)*e) || *e == '*'; e++) {}
    return !repl_ident(*e);
}

/* (its memory outlives each compile, which frees the compiler's own: not malloc's tracked kind) */
static void repl_add(Buf *b, const char *data, size_t len) {
    if (b->len + len + 1 >= b->cap) b->p = (char *)(realloc)(b->p, b->cap = (b->len + len) * 2 + 256);
    memcpy(b->p + b->len, data, len);
    b->p[b->len += len] = '\0';
}
static void repl_cat(Buf *b, const char *a, const char *text, const char *z) {
    repl_add(b, a, strlen(a));
    repl_add(b, text, strlen(text));
    repl_add(b, z, strlen(z));
}

static char *repl_source(const char *input, const char *step, int at) {   /* the session, the new input at at */
    Buf b = {0};
    for (int i = 0; i <= repl_nchunks; i++) {
        if (input && i == at) repl_cat(&b, "#line 1 \"<repl>\"\n", input, "\n");
        if (i < repl_nchunks) repl_cat(&b, "#line 1 \"<session>\"\n", repl_chunks[i].text, "\n");
    }
    if (step) repl_cat(&b, "#line 1 \"<repl>\"\nvoid __c2_repl_step(void) {\n#line 1 \"<repl>\"\n", step, "\n}\n");
    return b.p;
}

static const char *repl_try(C2 *cc, const char *input, const char *step, int at) {   /* "": compiled, and kept */
    char *src = repl_source(input, step, at);
    const char *err = C2_compile(cc, "repl.c2", src);   /* (.c2: the C² language; a failure changes nothing) */
    (free)(src);
    return err;
}

static void repl_call(void *ud) { ((void (*)(void))ud)(); }

static void repl_run(C2 *cc) {
    void *fn = C2_get(cc, "__c2_repl_step");
    if (!fn) return;
    const char *crash = C2_guard(cc, repl_call, fn);
    fflush(stdout);
    if (*crash) fprintf(stderr, "%s", crash);
    int code;
    if (C2_exited(cc, &code)) exit(code);
}

static void repl_warnings(C2 *cc) {   /* the new input's warnings (the session's were shown before) */
    const char *e = C2_errors(cc);
    while (*e) {
        const char *nl = strchr(e, '\n');
        size_t len = nl ? (size_t)(nl - e + 1) : strlen(e);
        if (!strncmp(e, "<repl>:", 7)) fprintf(stderr, "%.*s", (int)len, e);
        e += len;
    }
}

/* the name an error says is declared twice (NULL: not such an error); *inner: an enumerator's */
static int repl_redeclared(const char *err, char *name, size_t size, int *inner) {
    static const char *redecl[] = {"redefinition of '", "conflicting types for '", "conflicting declaration of '",
                                   "conflicting return type for '", "redeclared as", "' redefined", "conflicting typedef '",
                                   "redefinition of enumerator '", "redefinition of struct ", "redefinition of union ",
                                   "redefinition of enum ", NULL};
    const char *hit = NULL;
    for (int k = 0; redecl[k] && !hit; k++) hit = strstr(err, redecl[k]);
    if (!hit || strncmp(err, "<repl>:", 7)) return 0;
    const char *q = strchr(err, '\''), *q2 = q ? strchr(q + 1, '\'') : NULL;
    const char *tag = hit + strlen("redefinition of ");
    if (!strncmp(hit, "redefinition of ", 16) && (!strncmp(tag, "struct ", 7) || !strncmp(tag, "union ", 6) || !strncmp(tag, "enum ", 5))) {
        q = strchr(tag, ' ');                          /* redefinition of struct Hero, ...: the tag */
        for (q2 = q + 1; repl_ident(*q2); q2++) {}
    }
    if (!q || !q2 || q2 - q - 1 <= 0 || (size_t)(q2 - q - 1) >= size) return 0;
    snprintf(name, size, "%.*s", (int)(q2 - q - 1), q + 1);
    *inner = strstr(hit, "enumerator") != NULL;        /* (an enumerator: inside its enum's braces) */
    return 1;
}

static void repl_insert(int at, const char *text) {
    if (repl_nchunks == repl_cap)
        repl_chunks = (ReplChunk *)(realloc)(repl_chunks, (size_t)(repl_cap = repl_cap * 2 + 8) * sizeof *repl_chunks);
    memmove(repl_chunks + at + 1, repl_chunks + at, (size_t)(repl_nchunks - at) * sizeof *repl_chunks);
    repl_chunks[at].text = strdup(text);
    repl_nchunks++;
}

/* a declaration joins the session: 1.  One that declares a name again replaces, in its place, the earlier
   input that declared it (a function, a type, a global: its new value), as python's would.  0: *err */
static int repl_declare(C2 *cc, const char *in, char **err_out) {
    const char *err = repl_try(cc, in, NULL, repl_nchunks);
    int at = repl_nchunks;
    ReplChunk gone[8];
    int ngone = 0, gone_at[8];
    char name[200];
    int inner;
    while (*err && ngone < 8 && repl_redeclared(err, name, sizeof name, &inner)) {
        int i = repl_nchunks - 1;
        while (i >= 0 && !repl_declares(repl_chunks[i].text, name, inner)) i--;
        if (i < 0) break;
        gone[ngone] = repl_chunks[i];
        gone_at[ngone++] = i;
        memmove(repl_chunks + i, repl_chunks + i + 1, (size_t)(repl_nchunks - i - 1) * sizeof *repl_chunks);
        repl_nchunks--;
        if (at > i) at--;
        if (i < at) at = i;
        err = repl_try(cc, in, NULL, at);
    }
    if (!*err) {
        for (int k = 0; k < ngone; k++) (free)(gone[k].text);
        repl_warnings(cc);
        repl_insert(at, in);
        return 1;
    }
    for (int k = ngone - 1; k >= 0; k--) {             /* no better: the session as it was */
        memmove(repl_chunks + gone_at[k] + 1, repl_chunks + gone_at[k], (size_t)(repl_nchunks - gone_at[k]) * sizeof *repl_chunks);
        repl_chunks[gone_at[k]] = gone[k];
        repl_nchunks++;
    }
    if (ngone) err = repl_try(cc, in, NULL, repl_nchunks);   /* (its first message) */
    *err_out = strdup(err);
    return 0;
}

static int repl_statement(C2 *cc, const char *step, char **err_out) {   /* runs once: 1 */
    const char *err = repl_try(cc, NULL, step, 0);
    if (*err) { if (err_out) *err_out = strdup(err); return 0; }
    repl_warnings(cc);
    repl_run(cc);
    return 1;
}

static void repl_input(C2 *cc, char *in) {
    size_t n = strlen(in);
    while (n && isspace((unsigned char)in[n - 1])) in[--n] = '\0';
    for (;;) {                                         /* (comments alone: nothing) */
        while (*in && isspace((unsigned char)*in)) in++;
        if (in[0] == '/' && in[1] == '/') { while (*in && *in != '\n') in++; continue; }
        if (in[0] == '/' && in[1] == '*' && strstr(in + 2, "*/")) { in = strstr(in + 2, "*/") + 2; continue; }
        break;
    }
    n = strlen(in);
    if (!n) return;
    char *derr = NULL, *serr = NULL;
    if (in[0] == '#') {                                /* #include, #define: for what follows */
        if (!repl_declare(cc, in, &derr)) fprintf(stderr, "%s", derr);
        (free)(derr);
        return;
    }
    if (in[n - 1] != ';' && in[n - 1] != '}') {        /* an expression: its value shown */
        Buf b = {0}, s = {0};
        repl_cat(&b, "auto __repl_value = (", in, "\n);\n__repl_value.print();");
        char *eerr = NULL;
        repl_cat(&s, "", in, ";");                     /* else a void call, or a declaration: with its ';' */
        if (!repl_statement(cc, b.p, &eerr) && (repl_call_first(in) || !repl_declare(cc, s.p, &derr))
            && !repl_statement(cc, s.p, NULL))
            fprintf(stderr, "%s", eerr);
        (free)(b.p); (free)(s.p); (free)(eerr); (free)(derr);
        return;
    }
    if (repl_call_first(in)) {                         /* f(x);: a statement */
        if (!repl_statement(cc, in, &serr)) fprintf(stderr, "%s", serr);
        (free)(serr);
        return;
    }
    if (repl_declare(cc, in, &derr)) { (free)(derr); return; }
    int type_def = !strncmp(in, "typedef", 7) && !repl_ident(in[7]);   /* struct S { ... }; is never a statement */
    static const char *tags[] = {"struct", "union", "enum", NULL};
    for (int j = 0; tags[j]; j++)
        if (!strncmp(in, tags[j], strlen(tags[j])) && !repl_ident(in[strlen(tags[j])]) && strchr(in, '{')) type_def = 1;
    if (!type_def && repl_statement(cc, in, &serr)) { (free)(derr); return; }
    /* neither: the more telling message (the statement's, unless it read as a declaration) */
    fprintf(stderr, "%s", !serr || !strstr(derr, "type expected") ? derr : serr);
    (free)(derr); (free)(serr);
}


/* ============================================================ the REPL's line editor
   Raw keys, edited in place, as readline/bash/emacs do:  Ctrl-A/E start/end, Ctrl-B/F or arrows a
   character, Alt-B/F or Ctrl-arrows a word, Ctrl-P/N or up/down the history, Ctrl-D/Delete and
   Backspace/Ctrl-H a character, Ctrl-K/U/W/Alt-D kill (Ctrl-Y yanks it back), Ctrl-T transposes,
   Ctrl-L clears the screen, Ctrl-C drops the input, Ctrl-D on an empty line (Ctrl-Z on Windows) quits.
   Any other escape sequence is read whole and ignored, never echoed.  History: ~/.c2_history (500 lines).
   Not a terminal (a pipe, TERM=dumb): plain lines, as before. */
static char **le_hist;
static int le_nhist, le_cap_hist, le_skip_lf;
static char le_kill[4096];

static int le_utf8(unsigned cp, unsigned char *o) {
    if (cp < 0x80) { o[0] = (unsigned char)cp; return 1; }
    if (cp < 0x800) { o[0] = (unsigned char)(0xC0 | cp >> 6); o[1] = (unsigned char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) { o[0] = (unsigned char)(0xE0 | cp >> 12); o[1] = (unsigned char)(0x80 | (cp >> 6 & 0x3F)); o[2] = (unsigned char)(0x80 | (cp & 0x3F)); return 3; }
    o[0] = (unsigned char)(0xF0 | cp >> 18); o[1] = (unsigned char)(0x80 | (cp >> 12 & 0x3F));
    o[2] = (unsigned char)(0x80 | (cp >> 6 & 0x3F)); o[3] = (unsigned char)(0x80 | (cp & 0x3F));
    return 4;
}

#ifdef _WIN32
static void *le_in, *le_out;
static C2_DWORD le_in_mode, le_out_mode;
static unsigned char le_pend[8];
static int le_npend, le_ipend;
static int le_raw_on(void) {
    le_in = GetStdHandle((C2_DWORD)-10);          /* STD_INPUT_HANDLE */
    le_out = GetStdHandle((C2_DWORD)-11);
    if (!GetConsoleMode(le_in, &le_in_mode) || !GetConsoleMode(le_out, &le_out_mode)) return 0;
    /* no PROCESSED (1: Ctrl-C a key), LINE (2), ECHO (4) input; VIRTUAL_TERMINAL_INPUT (0x200): arrows as
       escape sequences; output: VIRTUAL_TERMINAL_PROCESSING (4) */
    if (!SetConsoleMode(le_in, (le_in_mode & ~0x7ul) | 0x200)) return 0;
    SetConsoleMode(le_out, le_out_mode | 0x4 | 0x1);
    return 1;
}
static void le_raw_off(void) { SetConsoleMode(le_in, le_in_mode); SetConsoleMode(le_out, le_out_mode); }
static int le_getc(void) {                             /* the next byte of UTF-8, -1 at the end */
    if (le_ipend < le_npend) return le_pend[le_ipend++];
    unsigned short w[1];
    C2_DWORD n = 0;
    if (!ReadConsoleW(le_in, w, 1, &n, NULL) || !n) return -1;
    unsigned cp = w[0];
    if (cp >= 0xD800 && cp < 0xDC00) {                 /* a surrogate pair: one code point */
        unsigned short lo;
        if (ReadConsoleW(le_in, &lo, 1, &n, NULL) && n && lo >= 0xDC00 && lo < 0xE000)
            cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00u);
    }
    le_npend = le_utf8(cp, le_pend);
    le_ipend = 0;
    return le_pend[le_ipend++];
}
static int le_cols(void) {
    short info[11];                                    /* srWindow.Left, Right: [5], [7] */
    return GetConsoleScreenBufferInfo(le_out, info) && info[7] > info[5] ? info[7] - info[5] + 1 : 80;
}
#else
static struct termios le_orig;
static int le_raw_on(void) {
    if (tcgetattr(0, &le_orig)) return 0;
    struct termios t = le_orig;
    t.c_iflag &= ~(tcflag_t)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    t.c_cflag |= CS8;
    t.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN | ISIG);
    t.c_cc[VMIN] = 1;
    t.c_cc[VTIME] = 0;
    return tcsetattr(0, TCSADRAIN, &t) == 0;           /* (DRAIN: pasted lines wait, not flushed) */
}
static void le_raw_off(void) { tcsetattr(0, TCSADRAIN, &le_orig); }
static int le_getc(void) {
    unsigned char c;
    ssize_t n;
    do n = read(0, &c, 1); while (n < 0 && errno == EINTR);
    return n == 1 ? c : -1;
}
static int le_cols(void) {
    struct winsize ws;
    return ioctl(1, TIOCGWINSZ, &ws) == 0 && ws.ws_col ? ws.ws_col : 80;
}
#endif

static int le_cps(const char *s, int n) {              /* code points: columns, near enough */
    int c = 0;
    for (int i = 0; i < n; i++) c += ((unsigned char)s[i] & 0xC0) != 0x80;
    return c;
}
static int le_prev(const char *b, int pos) { do pos--; while (pos > 0 && ((unsigned char)b[pos] & 0xC0) == 0x80); return pos < 0 ? 0 : pos; }
static int le_next(const char *b, int len, int pos) { do pos++; while (pos < len && ((unsigned char)b[pos] & 0xC0) == 0x80); return pos > len ? len : pos; }
static int le_word(char c) { return isalnum((unsigned char)c) || c == '_' || ((unsigned char)c & 0x80); }

static void le_refresh(const char *prompt, const char *b, int len, int pos) {
    int cols = le_cols(), pl = le_cps(prompt, (int)strlen(prompt)), start = 0;
    while (start < pos && pl + le_cps(b + start, pos - start) >= cols) start = le_next(b, len, start);   /* (long: it scrolls) */
    int end = start;
    while (end < len && pl + le_cps(b + start, le_next(b, len, end) - start) < cols) end = le_next(b, len, end);
    char o[8192];                                      /* (one write: no flicker) */
    int col = pl + le_cps(b + start, pos - start);
    int n = snprintf(o, sizeof o, "\r%s%.*s\x1b[0K\r", prompt, end - start, b + start);
    if (col && n < (int)sizeof o) snprintf(o + n, sizeof o - (size_t)n, "\x1b[%dC", col);
    fputs(o, stdout);
    fflush(stdout);
}

static void le_set(char *b, int *len, int *pos, const char *text, int cap) {
    int n = (int)strlen(text);
    if (n > cap - 1) n = cap - 1;
    memcpy(b, text, (size_t)n);
    b[n] = 0;
    *len = *pos = n;
}

static void le_kill_text(const char *s, int n) {
    if (n > (int)sizeof le_kill - 1) n = (int)sizeof le_kill - 1;
    memcpy(le_kill, s, (size_t)n);
    le_kill[n] = 0;
}

/* one line, edited: 1 (b has it, no newline), 0 at the end of input, 2 for Ctrl-C */
static int le_read(const char *prompt, char *b, int cap) {
    int len = 0, pos = 0, hidx = le_nhist, ret = 1;
    char stash[4096] = "";
    b[0] = 0;
    fputs(prompt, stdout);
    fflush(stdout);
    for (;;) {
        int c = le_getc();
        if (c == '\n' && le_skip_lf) { le_skip_lf = 0; continue; }   /* (Windows: a pasted \r\n) */
        le_skip_lf = 0;
        if (c < 0) { ret = len ? 1 : 0; break; }
        if (c == '\r' || c == '\n') { le_skip_lf = c == '\r'; break; }
        int mv = 0;                                    /* a motion or edit to do: */
        enum { NONE, LEFT, RIGHT, HOME, END, UP, DOWN, DEL, BS, WLEFT, WRIGHT, KILLEND, KILLHOME, KILLWB, KILLWF };
        if (c == 27) {                                 /* an escape sequence: read whole, used or dropped */
            int c1 = le_getc();
            if (c1 == '[') {                           /* CSI: parameters, intermediates, a final byte */
                char par[32];
                int np = 0, f;
                while ((f = le_getc()) >= 0x20 && f < 0x40) if (np < 31) par[np++] = (char)f;
                par[np] = 0;
                int mod = strchr(par, ';') ? atoi(strchr(par, ';') + 1) : 1;   /* 3 Alt, 5 Ctrl */
                if (f == 'A') mv = UP; else if (f == 'B') mv = DOWN;
                else if (f == 'C') mv = mod >= 3 ? WRIGHT : RIGHT;
                else if (f == 'D') mv = mod >= 3 ? WLEFT : LEFT;
                else if (f == 'H') mv = HOME; else if (f == 'F') mv = END;
                else if (f == '~') {
                    int k = atoi(par);
                    if (k == 1 || k == 7) mv = HOME; else if (k == 4 || k == 8) mv = END; else if (k == 3) mv = DEL;
                }                                      /* (anything else: dropped) */
            } else if (c1 == 'O') {                    /* SS3: one byte */
                int f = le_getc();
                if (f == 'A') mv = UP; else if (f == 'B') mv = DOWN; else if (f == 'C') mv = RIGHT;
                else if (f == 'D') mv = LEFT; else if (f == 'H') mv = HOME; else if (f == 'F') mv = END;
            } else if (c1 == 'b' || c1 == 'B') mv = WLEFT;
            else if (c1 == 'f' || c1 == 'F') mv = WRIGHT;
            else if (c1 == 'd' || c1 == 'D') mv = KILLWF;
            else if (c1 == 127 || c1 == 8) mv = KILLWB;
            else if (c1 < 0) { ret = len ? 1 : 0; break; }
        } else if (c == 1) mv = HOME;
        else if (c == 5) mv = END;
        else if (c == 2) mv = LEFT;
        else if (c == 6) mv = RIGHT;
        else if (c == 16) mv = UP;
        else if (c == 14) mv = DOWN;
        else if (c == 127 || c == 8) mv = BS;
        else if (c == 11) mv = KILLEND;
        else if (c == 21) mv = KILLHOME;
        else if (c == 23) mv = KILLWB;
        else if (c == 4) { if (!len) { ret = 0; break; } mv = DEL; }
#ifdef _WIN32
        else if (c == 26 && !len) { ret = 0; break; }  /* Ctrl-Z: the end, as cmd has it */
#endif
        else if (c == 3) { fputs("^C", stdout); len = 0; b[0] = 0; ret = 2; break; }
        else if (c == 12) { fputs("\x1b[H\x1b[2J", stdout); }
        else if (c == 20) {                            /* Ctrl-T: the two characters before the cursor swap */
            if (pos == len && pos) pos = le_prev(b, pos);
            if (pos > 0 && pos < len) {
                int a = le_prev(b, pos), e = le_next(b, len, pos);
                char t[8], u[8];
                int na = pos - a, nb = e - pos;
                memcpy(t, b + a, (size_t)na); memcpy(u, b + pos, (size_t)nb);
                memcpy(b + a, u, (size_t)nb); memcpy(b + a + nb, t, (size_t)na);
                pos = e;
            }
        } else if (c == 25) {                          /* Ctrl-Y: what was killed */
            int n = (int)strlen(le_kill);
            if (len + n < cap) { memmove(b + pos + n, b + pos, (size_t)(len - pos + 1)); memcpy(b + pos, le_kill, (size_t)n); len += n; pos += n; }
        } else if (c == 9) {                           /* Tab: spaces to the next 4th column */
            int n = 4 - le_cps(b, pos) % 4;
            if (len + n < cap) { memmove(b + pos + n, b + pos, (size_t)(len - pos + 1)); memset(b + pos, ' ', (size_t)n); len += n; pos += n; }
        } else if (c >= 32) {                          /* text (UTF-8: the bytes of one character together) */
            unsigned char ch[4] = {(unsigned char)c};
            int n = 1, need = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
            while (n < need) { int d = le_getc(); if (d < 0) break; ch[n++] = (unsigned char)d; }
            if (len + n < cap) { memmove(b + pos + n, b + pos, (size_t)(len - pos + 1)); memcpy(b + pos, ch, (size_t)n); len += n; pos += n; }
        }                                              /* (other control keys: nothing) */
        switch (mv) {
        case LEFT: if (pos) pos = le_prev(b, pos); break;
        case RIGHT: if (pos < len) pos = le_next(b, len, pos); break;
        case HOME: pos = 0; break;
        case END: pos = len; break;
        case WLEFT: while (pos && !le_word(b[pos - 1])) pos--; while (pos && le_word(b[pos - 1])) pos--; break;
        case WRIGHT: while (pos < len && !le_word(b[pos])) pos++; while (pos < len && le_word(b[pos])) pos++; break;
        case DEL: if (pos < len) { int e = le_next(b, len, pos); memmove(b + pos, b + e, (size_t)(len - e + 1)); len -= e - pos; } break;
        case BS: if (pos) { int a = le_prev(b, pos); memmove(b + a, b + pos, (size_t)(len - pos + 1)); len -= pos - a; pos = a; } break;
        case KILLEND: le_kill_text(b + pos, len - pos); b[len = pos] = 0; break;
        case KILLHOME: le_kill_text(b, pos); memmove(b, b + pos, (size_t)(len - pos + 1)); len -= pos; pos = 0; break;
        case KILLWB: {
            int a = pos;
            while (a && !le_word(b[a - 1])) a--;
            while (a && le_word(b[a - 1])) a--;
            le_kill_text(b + a, pos - a);
            memmove(b + a, b + pos, (size_t)(len - pos + 1)); len -= pos - a; pos = a;
            break;
        }
        case KILLWF: {
            int e = pos;
            while (e < len && !le_word(b[e])) e++;
            while (e < len && le_word(b[e])) e++;
            le_kill_text(b + pos, e - pos);
            memmove(b + pos, b + e, (size_t)(len - e + 1)); len -= e - pos;
            break;
        }
        case UP: case DOWN:
            if (mv == UP && hidx > 0) { if (hidx == le_nhist) snprintf(stash, sizeof stash, "%s", b); le_set(b, &len, &pos, le_hist[--hidx], cap); }
            else if (mv == DOWN && hidx < le_nhist) { hidx++; le_set(b, &len, &pos, hidx == le_nhist ? stash : le_hist[hidx], cap); }
            break;
        }
        le_refresh(prompt, b, len, pos);
    }
    if (ret != 2) le_refresh(prompt, b, len, len);
    fputs("\n", stdout);
    fflush(stdout);
    return ret;
}

static int home_path(char *out, size_t n, const char *name) {   /* ~/name (%USERPROFILE%\\name) */
#ifdef _WIN32
    const char *h = getenv("USERPROFILE");
    if (!h || !*h) return 0;
    snprintf(out, n, "%s\\%s", h, name);
#else
    const char *h = getenv("HOME");
    if (!h || !*h) return 0;
    snprintf(out, n, "%s/%s", h, name);
#endif
    return 1;
}

/* c2's own files, where the system keeps such things: the prelude is configuration ($XDG_CONFIG_HOME/c2,
   ~/.config/c2), the history state ($XDG_STATE_HOME/c2, ~/.local/state/c2); on Windows both in
   %APPDATA%\\c2.  make: create the folders (to write) */
static int c2_dir_path(char *out, size_t n, int state, const char *name, int make) {
#ifdef _WIN32
    const char *base = getenv("APPDATA");
    if (!base || !*base) return 0;
    snprintf(out, n, "%s\\c2", base);
    if (make) _mkdir(out);
    size_t l = strlen(out);
    snprintf(out + l, n - l, "\\%s", name);
#else
    const char *x = getenv(state ? "XDG_STATE_HOME" : "XDG_CONFIG_HOME"), *h = getenv("HOME");
    if (x && *x) snprintf(out, n, "%s/c2", x);
    else if (h && *h) snprintf(out, n, "%s/%s/c2", h, state ? ".local/state" : ".config");
    else return 0;
    if (make)                                          /* (mkdir -p) */
        for (char *p = out + 1;; p++) {
            if (*p == '/' || !*p) { char c = *p; *p = 0; mkdir(out, 0755); *p = c; }
            if (!*p) break;
        }
    size_t l = strlen(out);
    snprintf(out + l, n - l, "/%s", name);
#endif
    return 1;
}
static int file_exists(const char *path) { FILE *f = fopen(path, "rb"); if (f) fclose(f); return f != NULL; }

static void le_add_history(const char *line) {
    if (!*line || (le_nhist && !strcmp(le_hist[le_nhist - 1], line))) return;
    if (le_nhist == 500) { (free)(le_hist[0]); memmove(le_hist, le_hist + 1, (size_t)--le_nhist * sizeof *le_hist); }
    if (le_nhist == le_cap_hist) {
        le_cap_hist = le_cap_hist ? 2 * le_cap_hist : 64;
        le_hist = (char **)(realloc)(le_hist, (size_t)le_cap_hist * sizeof *le_hist);
    }
    size_t n = strlen(line);
    le_hist[le_nhist] = (char *)(malloc)(n + 1);
    memcpy(le_hist[le_nhist++], line, n + 1);
}

static void le_history(int save) {                     /* the history file: read at the start, written at the end */
    char path[1100], old[1100];
    if (!c2_dir_path(path, sizeof path, 1, "history", save)) return;
    if (!save && !file_exists(path) && home_path(old, sizeof old, ".c2_history")) strcpy(path, old);   /* (its old place) */
    if (!save) {
        FILE *f = fopen(path, "rb");
        char line[4096];
        while (f && fgets(line, sizeof line, f)) { line[strcspn(line, "\r\n")] = 0; le_add_history(line); }
        if (f) fclose(f);
        return;
    }
    FILE *f = fopen(path, "wb");
    for (int i = 0; f && i < le_nhist; i++) fprintf(f, "%s\n", le_hist[i]);
    if (f) fclose(f);
}

static int repl_no_prelude;                            /* c2 --no-prelude */

/* the prelude: ~/.config/c2/prelude.c2 ($XDG_CONFIG_HOME/c2/; %APPDATA%\c2\prelude.c2), when there is one
   (or ~/.prelude.c2, its old place), #import'ed at the start of every REPL session, after the runtime: your
   debug printers and helpers ([[export]] them, #export macros) */
static void repl_prelude(C2 *cc, int tty) {
    char path[1100];
    if (repl_no_prelude) return;
    if (!c2_dir_path(path, sizeof path, 0, "prelude.c2", 0) || !file_exists(path))
        if (!home_path(path, sizeof path, ".prelude.c2") || !file_exists(path)) return;
    char in[1200];
    snprintf(in, sizeof in, "#import \"%s\"\n", path);   /* a module: its macros, #export'ed */
    if (tty) printf("(prelude: %s)\n", path);
    repl_input(cc, in);
}

/* c2 --each README.md: each ```c / ```c2 block with a ```text block after it is a program of its own
   (```c2 cont: joined to the one before), run, and what it prints compared with that block.  Lines
   there like "x.c2:3: warning: ..." are the compiler's, not the program's: left out. */
static int each_capture_begin(FILE **tf, int *saved) {
    fflush(stdout);
    *tf = tmpfile();
    if (!*tf) return 0;
#ifdef _WIN32
    *saved = _dup(_fileno(stdout));
    _dup2(_fileno(*tf), _fileno(stdout));
#else
    *saved = dup(fileno(stdout));
    dup2(fileno(*tf), fileno(stdout));
#endif
    return 1;
}
static char *each_capture_end(FILE *tf, int saved) {
    fflush(stdout);
#ifdef _WIN32
    _dup2(saved, _fileno(stdout));
    _close(saved);
#else
    dup2(saved, fileno(stdout));
    close(saved);
#endif
    long n = ftell(tf);
    if (n < 0) n = 0;
    char *out = (malloc)((size_t)n + 1);
    rewind(tf);
    n = (long)fread(out, 1, (size_t)n, tf);
    out[n] = 0;
    fclose(tf);
    return out;
}
static int each_is_message(const char *l, const char *e) {   /* "name:12: warning: ..." */
    const char *c = l;
    while (c < e && *c != ':' && *c != ' ') c++;
    if (c >= e || *c != ':' || c == l) return 0;
    c++;
    if (c >= e || !isdigit((unsigned char)*c)) return 0;
    while (c < e && isdigit((unsigned char)*c)) c++;
    return e - c > 8 && (!strncmp(c, ": warning", 9) || !strncmp(c, ": error", 7) || !strncmp(c, ": note", 6));
}
static char *each_expected(const char *t) {           /* the block's text, the compiler's lines left out */
    size_t n = strlen(t);
    char *o = (malloc)(n + 1), *w = o;
    for (const char *l = t; *l; ) {
        const char *e = strchr(l, '\n');
        if (!e) e = l + strlen(l);
        if (!each_is_message(l, e)) {
            for (const char *c = l; c < e; c++) if (*c != '\r') *w++ = *c;
            if (*e) *w++ = '\n';
        }
        l = *e ? e + 1 : e;
    }
    *w = 0;
    return o;
}
#ifdef _WIN32
#define MKDIR_(p) _mkdir(p)
#define RMDIR_(p) _rmdir(p)
#else
#include <sys/stat.h>
#define MKDIR_(p) mkdir((p), 0777)
#define RMDIR_(p) rmdir(p)
#endif
/* a C2 set up as cc is (its options, -I, -D, -load): one per program */
static C2 *each_c2(C2 *cc) {
    C2 *n = C2_new();
    n->interp = cc->interp, n->debug = cc->debug, n->deterministic = cc->deterministic, n->verbose = cc->verbose;
    n->opt_level = cc->opt_level, n->lazy = cc->lazy, n->jobs = cc->jobs, n->sandbox = cc->sandbox, n->rpmalloc = cc->rpmalloc, n->no_runtime = cc->no_runtime, n->rt_lean = cc->rt_lean;
    for (int i = 0; i < cc->ndefs; i++) C2_define(n, cc->defs[i][0], cc->defs[i][1]);
    for (int i = 0; i < cc->nincs; i++) C2_include_dir(n, cc->incs[i]);
    if (cc->structs_of) C2_set_structs(n, cc->structs_of);
    for (int i = 0; i < cc->nlibs; i++) if (!cc->libs[i].unloaded) C2_load(n, cc->libs[i].header, cc->libs[i].path);
    return n;
}
typedef struct { C2 *c2; const char *arg0; } EachRun;
static void each_main(void *ud) { EachRun *r = ud; char *av[2] = {(char *)r->arg0, NULL}; C2_run_main(r->c2, 1, av); }

/* a block `// file: lib/greet.c2`: written where the programs are compiled, so they #import it; what
   was made is listed, to be removed after */
static char *each_made[256];
static int neach_made;
static void each_note(const char *p) { if (neach_made < 256) each_made[neach_made++] = str_dup(p); }
static int each_write(const char *dir, const char *name, const char *body) {
    char path[4200];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    for (char *c = path + strlen(dir) + 1; *c; c++)    /* its folders */
        if (*c == '/') { *c = 0; if (MKDIR_(path) == 0) each_note(path); *c = '/'; }
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fputs(body, f);
    fclose(f);
    each_note(path);
    return 1;
}
static void each_clean(const char *dir) {              /* the files, then the folders, newest first */
    for (int i = neach_made - 1; i >= 0; i--) { if (remove(each_made[i]) != 0) RMDIR_(each_made[i]); }
    RMDIR_(dir);
}

static int run_each(C2 *cc, const char *path, int force) {
    char *text = read_file_n(path, NULL);
    if (!text) { fprintf(stderr, "c2 --each: cannot open '%s'\n", path); return 1; }
    LitBlock *b;
    int n = lit_blocks(text, &b), any_c2 = force == 2, nfiles = 0;
    for (int i = 0; i < n; i++) any_c2 |= b[i].c2, nfiles += b[i].file && !b[i].skip;
    if (force == 1) any_c2 = 0;
    char vpath[4200], dir[4000] = "";                  /* compiled as a file next to it, so #import finds its folder; */
    snprintf(vpath, sizeof vpath, "%s%s", path, any_c2 ? ".c2" : ".c");   /* with file blocks: in a folder of */
    if (nfiles) {                                      /* their own, with them (#line: messages still name it) */
        char tmp[3000];
#ifdef _WIN32
        const char *t = getenv("TEMP");
#else
        const char *t = getenv("TMPDIR");
#endif
        snprintf(tmp, sizeof tmp, "%s", t && *t ? t : (HOST_WIN ? "." : "/tmp"));
        for (int k = 0; k < 1000 && !dir[0]; k++) {
            snprintf(dir, sizeof dir, "%s/c2-each-%u-%d", tmp, (unsigned)((long long)now_ms() % 100000), k);
            if (MKDIR_(dir) != 0) dir[0] = 0;
        }
        if (!dir[0]) { fprintf(stderr, "c2 --each: no temporary folder\n"); return 1; }
        snprintf(vpath, sizeof vpath, "%s/example%s", dir, any_c2 ? ".c2" : ".c");
    }
    int run = 0, failed = 0, notrun = 0;
    for (int i = 0; i < n; i++) {
        if (b[i].skip) continue;
        if (b[i].file) {                               /* `// file: NAME`: for the programs after it */
            const char *nl = strchr(b[i].code, '\n');
            char name[1024];
            snprintf(name, sizeof name, "%.*s", (int)((nl ? nl : b[i].code + strlen(b[i].code)) - (b[i].code + 8)), b[i].code + 8);
            char *nm = name;
            while (*nm == ' ') nm++;
            for (char *e = nm + strlen(nm); e > nm && isspace((unsigned char)e[-1]); ) *--e = 0;
            if (dir[0] && !strstr(nm, "..")) each_write(dir, nm, nl ? nl + 1 : "");
            continue;
        }
        if (b[i].cont) continue;
        int last = i;                                  /* the ```c2 cont blocks after it (skipped ones between) */
        for (int k = i + 1; k < n; k++) {
            if (b[k].skip || b[k].file) continue;
            if (!b[k].cont) break;
            last = k;
        }
        const char *want = b[last].expect;
        if (!want) { notrun++; continue; }
        Buf src = {0};
        for (int k = i; k <= last; k++) {
            if (b[k].skip || b[k].file) continue;
            lit_line(&src, b[k].line, path);
            buf_emit(&src, "%s", b[k].code);
            if (src.len && src.p[src.len - 1] != '\n') buf_emit(&src, "\n");
        }
        char *code = (malloc)(src.len + 1);
        memcpy(code, src.p, src.len + 1);
        cc_free(src.p);
        run++;
        C2 *one = each_c2(cc);
        FILE *tf;
        int saved;
        if (!each_capture_begin(&tf, &saved)) { fprintf(stderr, "c2 --each: no temporary file\n"); (free)(code); C2_delete(one); break; }
        int echo = diag_echo;
        diag_echo = 0;
        unit_alias = path;
        int ok = compile_unit(one, code, vpath, 0) == 0 && C2_get(one, "main");
        unit_alias = NULL;
        diag_echo = echo;
        const char *crash = "";
        if (ok) { EachRun r = {one, path}; crash = C2_guard(one, each_main, &r); }
        char *why = str_dup(!ok ? (one->errors && *one->errors ? one->errors : "no main()\n") : crash);
        C2_delete(one);                                /* (its atexit() handlers run here: a test summary) */
        char *got = each_capture_end(tf, saved);
        char *exp = each_expected(want);
        if (!ok) {
            failed++;
            fprintf(stderr, "%s:%d: the program doesn't compile:\n%s", path, b[i].line, why);
        } else if (*why) {
            failed++;
            fprintf(stderr, "%s:%d: the program crashed: %s\n", path, b[i].line, why);
        } else if (strcmp(got, exp)) {
            failed++;
            const char *g = got, *x = exp;
            int ln = 0;
            while (*g && *g == *x) { if (*g == '\n') ln++; g++, x++; }
            while (g > got && g[-1] != '\n') g--, x--;
            fprintf(stderr, "%s:%d: the output differs from the block's, at its line %d:\n  shown: %.*s\n  got:   %.*s\n",
                    path, b[last].expect_line + ln, ln + 1, (int)strcspn(x, "\n"), x, (int)strcspn(g, "\n"), g);
        }
        (free)(got), (free)(exp), (free)(code), free(why);
    }
    lit_free(b, n);                                    /* (text: the compiler's memory, freed by a compile) */
    fprintf(stderr, "c2 --each %s: %d of %d programs print what the text shows", path, run - failed, run);
    if (notrun) fprintf(stderr, " (%d block%s without an output block not run)", notrun, notrun == 1 ? "" : "s");
    fprintf(stderr, "\n");
    if (dir[0]) each_clean(dir);
    return failed ? 1 : 0;
}

static int repl(C2 *cc) {
#ifdef _WIN32
    int tty = _isatty(_fileno(stdin));
#else
    int tty = isatty(fileno(stdin));
#endif
    repl_on = 1;
    diag_echo = 0;
    if (tty) printf("C² REPL: declarations stay, statements run, an expression without ';' shows its value.  "
                    "Ctrl-%s to quit.\n", 
#ifdef _WIN32
                    "Z, Enter"
#else
                    "D"
#endif
                    );
    const char *err = repl_try(cc, "", NULL, 0);
    if (*err) { fprintf(stderr, "%s", err); return 1; }
    repl_prelude(cc, tty);
    const char *term = getenv("TERM");
    int edit = tty && !(term && !strcmp(term, "dumb"));
    if (edit) le_history(0);
    Buf in = {0};
    repl_add(&in, "", 0);
    char line[4096];
    for (;;) {
        if (edit && le_raw_on()) {                     /* raw only while a line is edited: a program runs as usual */
            int got = le_read(in.len ? ".. " : "> ", line, (int)sizeof line - 1);
            le_raw_off();
            if (got == 0) break;
            if (got == 2) { in.len = 0; in.p[0] = '\0'; continue; }   /* Ctrl-C: the input so far, dropped */
            le_add_history(line);
            strcat(line, "\n");
        } else {
            if (tty) { printf(in.len ? ".. " : "> "); fflush(stdout); }
            if (!fgets(line, sizeof line, stdin)) break;
        }
        repl_add(&in, line, strlen(line));
        size_t n = in.len;
        while (n && isspace((unsigned char)in.p[n - 1])) n--;
        if (n && in.p[n - 1] == '\\') { in.p[n - 1] = ' '; continue; }   /* a continued line */
        if (in.p[0] != '#' && (repl_depth(in.p) > 0 || repl_unfinished(in.p))) continue;   /* the next line too */
        if (!strcmp(in.p, "quit\n") || !strcmp(in.p, "exit\n") || !strcmp(in.p, "quit") || !strcmp(in.p, "exit")) break;
        repl_input(cc, in.p);
        fflush(stdout);
        in.len = 0;
        in.p[0] = '\0';
    }
    if (tty) printf("\n");
    if (edit && !cc->sandbox) le_history(1);
    (free)(in.p);
    return 0;
}

static char *stats_text, *stats_lists;               /* --stats; --stats-code, --stats-data */
static void print_stats(void) {                        /* the compile's report, the program's counters, the listings */
    fflush(stdout);
    if (stats_text) {
        Buf b = {0};
        run_stats(&b);
        fputs(stats_text, stderr);
        if (b.p) fputs(b.p, stderr);
        cc_free(b.p);
    }
    if (stats_lists) fputs(stats_lists, stderr);
}

static void say_error(const char *msg) {               /* (one of the command's own: in --json too) */
    C2Diagnostic d = {"", 0, 0, 2, msg};
    if (diag_json) json_message(stderr, &d, 1); else fprintf(stderr, "%s\n", msg);
}
static int c2_main(int argc, char **argv) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);                        /* "C²" prints as C² in the console (chcp 65001, silently) */
#endif
    static Pkg pkg;                                    /* c2 pkg ...; #import "https://..." */
    {
        const char *pd = getenv("C2_PKG_DIR");
        if (pd && *pd) snprintf(pkg.root, sizeof pkg.root, "%s", pd);
        else exe_dir(pkg.root, sizeof pkg.root, argv[0]);
    }
    if (argc >= 2 && !strcmp(argv[1], "--self-test")) {   /* (MIR's build is checked when it's built: this runs it anyway) */
        const char *report;
        const char *err = C2_self_test(&report);
        printf("%s\n", report);
        return *err ? 1 : 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "pkg")) {
        int k = 2;
        if (k < argc && !strcmp(argv[k], "--offline")) pkg.offline = 1, k++;
        pkg_out = stdout;
        return pkg_main(&pkg, argc - k, argv + k);
    }
    int mode = 0;   /* 0: run (API), 'S': print text, 'T': run via text, 'A': print via API, 'E': preprocess */
    const char *input = NULL;
    C2 *cc = C2_new();
    C2_crash_handler(1);                               /* a crash says where (the function; with -g the line and the stack) */
    C2_set_lazy(cc, 1);                                /* the c2 tool: each function compiled at its first call */
    C2_runtime(cc, 2);                                 /* and the runtime's modules as the program uses them (not the REPL's) */
    int help = 0, want_stats = 0, want_trace = 0, want_each = 0, twice = 0;   /* twice: --twice (tests: the runtime's snapshot) */
    const char *target = NULL;                         /* --target windows|macos|linux|all (c2 -C) */
    int want_rt = 0;                                   /* -b */
    int argi = 1;                                      /* (half the time to start a program; -eager: all first) */
    for (int i = 1; i < argc && argv[i][0] == '-'; i++) if (!strcmp(argv[i], "--json")) diag_json = 1;   /* (before one that's wrong) */
    for (; argi < argc && !input; argi++) {
        const char *a = argv[argi];
        if (strcmp(a, "-S") == 0) mode = 'S';
        else if (!strcmp(a, "--version") || !strcmp(a, "-version")) {   /* "c2 1.0.7": for scripts */
            printf("c2 %c.%c.%s%s\n", C2_BUILD[0], C2_BUILD[1], &C2_BUILD[2], C2_STATE);
            return 0;
        }
        else if (!strcmp(a, "-h") || !strcmp(a, "-help") || !strcmp(a, "--help") || !strcmp(a, "-?")) help = 1;
        else if (strcmp(a, "-T") == 0) mode = 'T';
        else if (strcmp(a, "-A") == 0) mode = 'A';
        else if (strcmp(a, "-E") == 0) mode = 'E';
        else if (strcmp(a, "-C") == 0) mode = 'C';
        else if ((!strcmp(a, "--target") || !strcmp(a, "-target")) && argi + 1 < argc) target = argv[++argi];
        else if (!strncmp(a, "--target=", 9)) target = a + 9;
#ifndef NO_MIR
        else if (strcmp(a, "-prefix") == 0 && argi + 1 < argc) snprintf(c_prefix, sizeof c_prefix, "%s", argv[++argi]);
        else if (strncmp(a, "-prefix=", 8) == 0) snprintf(c_prefix, sizeof c_prefix, "%s", a + 8);
#endif
#ifndef NO_MIR
        else if (!strcmp(a, "-b") || !strcmp(a, "--bootstrap") || !strcmp(a, "-Crt") || !strcmp(a, "-Cruntime"))   /* (-Crt: its old name) */
            want_rt = 1;                       /* c2_rt.c; with -C: in the output, one file to compile */
#endif
        else if (strcmp(a, "-rpmalloc") == 0 && !C2_rpmalloc(cc, 1))
            fprintf(stderr, "c2: warning: this c2 has no rpmalloc (build with -DC2_RPMALLOC and 3rd/c2-rpmalloc.c): the C library's malloc\n");
        else if (!strcmp(a, "--stats") || !strcmp(a, "-stats")) want_stats |= 1;
        else if (!strcmp(a, "--stats-code")) want_stats |= 2;
        else if (!strcmp(a, "--stats-data")) want_stats |= 4;
        else if (!strcmp(a, "--each") || !strcmp(a, "-each")) want_each = 1;
        else if (!strcmp(a, "-x") && argi + 1 < argc) {   /* -x c2 / -x c: a literate file's ```c blocks' language */
            const char *l = argv[++argi];
            lit_lang = !strcmp(l, "c2") ? 2 : !strcmp(l, "c") ? 1 : -1;
            if (lit_lang < 0) { fprintf(stderr, "-x: c or c2\n"); return 1; }
        }
        else if (strcmp(a, "--twice") == 0) twice = 1;
        else if (!strcmp(a, "--json") || !strcmp(a, "-json")) diag_json = 1;
        else if (!strcmp(a, "--no-prelude") || !strcmp(a, "-noprelude")) repl_no_prelude = 1;   /* the REPL without ~/.prelude.c2 */
        else {                                         /* those of C2_set_options */
            const char *err = "";
            int k = c2_option(cc, argc, argv, &argi, &err);
            if (k < 0) { say_error(err); return 1; }
            FILE *f = !k && a[0] == '-' && a[1] ? fopen(a, "rb") : NULL;
            if (!k && a[0] == '-' && a[1] && !f) {
                char msg[400];
                snprintf(msg, sizeof msg, "%sunknown option '%.300s' (c2 --help: all of them)", diag_json ? "" : "c2: ", a);
                say_error(msg);
                return 1;
            }
            if (f) fclose(f);
            if (!k) input = a;
        }
    }
    want_trace = (cc->trace != NULL) | (cc->profile != NULL) << 1;
    int units_end = argi;                              /* c2 main.c2 util.c more.c2 [--] args: the program's */
    while (input && units_end < argc) {                /* other files, up to the first other argument */
        const char *a = argv[units_end];
        if (!strcmp(a, "--")) { units_end++; break; }
        FILE *probe = (ends_with(a, ".c") || ends_with(a, ".c2")) ? fopen(a, "rb") : NULL;
        if (!probe) break;
        fclose(probe);
        C2_add_file(cc, a);
        units_end++;
    }
    int units_skipped = units_end - argi;              /* (argv[0] stays the main file's name) */
    argi = units_end;
    if (!input && (help || mode)) {                    /* (no sources and nothing else asked: the REPL) */
        fprintf(stderr, "usage: %s [-S | -T | -A | -E | -C | -i] [-Idir] [-Dname[=value]] [-load header.h,library] [-lname] [file.c|file.c2|file.md [more.c|more.c2...] [--] [program arguments...]]\n"
                        "  no file: a REPL (an interactive prompt)   --version prints c2 and its number\n  (none) JIT and run   -i interpret (no machine code generator)\n"
                        "  -C translate to C (compile it with c2_rt.c, the output of -b or --bootstrap)   -C -b the same, the runtime in it: one file\n"
                        "  --target windows|macos|linux  with -C: for that OS only (default: all three, each under its #if)\n"
                        "  --target wasm  with -C: for emscripten (emcc -sMEMORY64=1)\n"
                        "  -prefix ui_  with -C: name what the C defines ui_... (ui_init, ui_main, no main()), so scripts link together\n"
                        "  -O0..-O3 optimization level (default -O2)        -eager generate every function before main (default: at its first call)\n"
                        "  -noruntime a .c2 program without the runtime   --no-prelude the REPL without ~/.config/c2/prelude.c2\n"
                        "  -sandbox no deleting, renaming or writing files, starting programs or loading libraries (C2_sandbox)\n"
                        "  -jN      N threads make the machine code (default: one per core for a big program, one for the rest; -j1: one)\n"
                        "  -rpmalloc the program's malloc and free are rpmalloc's: faster with many small blocks or threads\n"
                        "  -g keep a script call stack: crashes print it (with -C: #line, for a C debugger)\n"
                        "  -g='main.c2,scripts/*': for those files only; -g='!3rd/*': all but those (the rest: full speed, not in the call stack)\n"
                        "  -gg as -g, and check indexes: a[i] past the end of an array(T), or of an array of known length,\n"
                        "     stops; a NULL pointer is named; in .c files, a signed overflow or a bad shift stops\n"
                        "  --json: errors and warnings as JSON, one a line, on stderr: file, line, column, severity, message, notes (for editors)\n"
                        "  -v, --verbose: errors show their line, the #include chain, and where a missing header was looked for\n"
                        "  --structs: before main(), each struct and union as packed C on stdout, its gaps written as members: offsets, sizes, what\n"
                        "           the gaps take; --structs='hero_*,Enemy': only those; --structs='**': the runtime's and the system's too\n"
                        "  --trace: each call of the program's functions as it happens, with its arguments, on stderr\n"
                        "           --trace='hero_*,main': only those; --trace='**': the runtime's too; --trace={}: structs' fields too\n"
                        "  -p, --profile: where the time goes: a table on stderr every 10 seconds and at the end (self, total, calls)\n"
                        "           --profile=5: every 5 seconds (0: at the end only); --profile=5,'hero_*': those functions\n"
                        "  --stats: when the program ends, a report of the compile (time, lines, functions, data, symbols)\n"
                        "           and of the run: memory, files, console, sockets, main() calls, time, exit code\n"
                        "  --stats-code, --stats-data: its functions, its globals: file:line, declaration, MIR size or bytes\n"
                        "  more.c, more.c2: the program's other files, each as its own translation unit (static names its own)\n"
                        "  file.md, file.txt: a literate program, its ```c and ```c2 blocks (```c2 skip: not that one)\n"
                        "  --each file.md  each block with a ```text block after it run, and checked against it\n"
                        "  -x c2 | -x c  a literate file's ```c blocks are C² | C (default: C² when one block is ```c2)\n"
                        "  --self-test  compile and run a small program with c2 and compare with the C compiler's build of it\n"
                        "               (c2 runs it at every start, and stops when it fails: a badly built c2; this prints it)\n"
                        "  c2 pkg dir | add | del | syn ...  packages: GitHub repositories tagged c2-package (pkg/), c2-package-dev (pkg/dev/)\n"
                        "  -det deterministic: the same results on every machine (math functions, division by 0, float to int; C2_set_deterministic)\n"
                        "  -S print MIR   -E preprocess   -T/-A run/print through the other MIR path\n"
                        "  -load header.h,library  declarations from the header, functions from the library (no extension)\n"
                        "  -lname  a library's functions (-lSDL3: SDL3.dll, libSDL3.so...): #pragma comment(lib, \"name\") without the pragma\n", argv[0]);
        return 1;
    }
#ifdef NO_MIR
    if (mode != 'S' && mode != 'E') {
        fprintf(stderr, "note: built without MIR, printing MIR text instead (-S)\n");
        mode = 'S';
    }
#endif
    diag_echo = 1;                                     /* messages go straight to stderr */
    char here[4096];
    exe_dir(here, sizeof here, argv[0]);
    C2_set_fetch(cc, pkg_fetch, &pkg);                 /* #import "https://github.com/u/m": the installed one */
    if (strcmp(pkg.root, here)) C2_include_dir(cc, pkg.root);   /* ($C2_PKG_DIR: #import "pkg/repo" there too) */
    snprintf(lib_dirs[1], sizeof lib_dirs[1], "%.1000s/", here);   /* libraries next to c2 too */
    C2_include_dir(cc, here);                          /* last: <runtime/string.h2>, <runtime/array.h2> */
#ifndef NO_MIR
    if (want_rt && mode != 'C') { c_print_runtime(stdout, 0); return 0; }   /* c2_rt.c: what c2 -C output is compiled with */
    if (want_rt && !input) { fprintf(stderr, "c2 -C -b: a file to translate expected\n"); return 1; }
    if (want_rt) {                                     /* c2 -C -b: the runtime first, its c2_rt() static, */
        if (c_prefix[0])                               /* so each such file keeps its own and they still link */
            fprintf(stderr, "c2: note: -C -b -prefix: each file carries its own runtime (~90 KB); -C, and one c2_rt.c (c2 -b), share one\n");
        c_print_runtime(stdout, 1);
        c_embed = 1;
    }
#endif
    if (!input) { if (!cc->no_runtime) C2_runtime(cc, 1); return repl(cc); }
    if (want_each) return run_each(cc, input, lit_lang);
    if (want_trace && mode && mode != 'T' && mode != 'S') fprintf(stderr, "c2: warning: %s is for a program that runs here: not with -%c\n", want_trace & 1 ? "--trace" : "--profile", mode);
    if ((want_stats & 1) && (mode == 0 || mode == 'T')) C2_set_stats(cc, 1);   /* (before compiling: what it links counts) */
    int both = mode == 'C';                            /* c2 -C: Windows', macOS' and Linux's translations, each */
    if (target) {                                      /* under its #if, so the C builds on any of them */
        if (!strcmp(target, "windows")) set_target(OS_WINDOWS), both = 0;
        else if (!strcmp(target, "macos") || !strcmp(target, "mac")) set_target(OS_MACOS), both = 0;
        else if (!strcmp(target, "linux") || !strcmp(target, "posix")) set_target(OS_LINUX), both = 0;
        else if (!strcmp(target, "wasm")) {
            if (mode != 'C' && mode != 'E' && mode != 'S') { fprintf(stderr, "--target wasm: for c2 -C (then emcc -sMEMORY64=1)\n"); return 1; }
            set_target(OS_LINUX), tgt_wasm = 1, both = 0;
        }
        else if (!strcmp(target, "all") || !strcmp(target, "both")) both = mode == 'C';
        else if (!strcmp(target, "host")) both = 0;
        else { fprintf(stderr, "--target: windows, macos, linux, wasm, all (c2 -C's default) or host\n"); return 1; }
        if (TGT_CROSS && mode != 'C' && mode != 'E' && mode != 'S') {
            fprintf(stderr, "--target %s: for c2 -C (-E, -S): this OS runs only its own\n", target);
            return 1;
        }
    }
    if (both) {                                        /* this OS's first (its messages), then the others' */
        static const char *const os_name[] = {"Linux", "Windows", "macOS"};
        FILE *part[3] = {tmpfile(), tmpfile(), tmpfile()};   /* by OS_ */
        if (!part[0] || !part[1] || !part[2]) { fprintf(stderr, "c2 -C: no temporary file\n"); return 1; }
        c_dest = part[HOST_OS];
        if (compile_unit(cc, NULL, input, mode) != 0) {
            for (int i = units_end; !diag_json && i < argc && strcmp(argv[i], "--"); i++)   /* gcc's habit */
                if (!strncmp(argv[i], "-l", 2) || !strncmp(argv[i], "-I", 2) || !strncmp(argv[i], "-D", 2)) {
                    fprintf(stderr, "  (%s came after the file: that's an argument for the program. c2's own options go before it)\n", argv[i]);
                    break;
                }
            return 1;
        }
        int echo = diag_echo, cross_ok = 1;
        diag_echo = 0;                                 /* (its warnings were said once) */
        cross_sys_header[0] = 0;
        for (int os = 0; os < 3 && cross_ok; os++) {
            if (os == HOST_OS) continue;
            set_target(os);
            c_dest = part[os];
            cross_ok = compile_unit(cc, NULL, input, mode) == 0;
        }
        diag_echo = echo;
        set_target(HOST_OS);
        c_dest = NULL;
        if (!cross_ok && !cross_sys_header[0]) { fputs(cc->errors ? cc->errors : "", stderr); return 1; }
        char cbuf[65536];
        size_t got;
        static const char *const os_test[] = {"!defined(_WIN32) && !defined(__APPLE__)", "defined(_WIN32)", "defined(__APPLE__)"};
        if (!cross_ok) {                               /* a header only this OS has: this OS's translation only */
            fprintf(stderr, "c2: note: <%s>, another system's header (or this one's only), isn't translated for every OS: the C is for %s only (it stops at compile time on the others)\n",
                    cross_sys_header, os_name[HOST_OS]);
            printf("#if !(%s)\n#error \"c2 -C translated this on %s, with <%s>: translate it again on this OS\"\n#endif\n",
                   os_test[HOST_OS], os_name[HOST_OS], cross_sys_header);
            rewind(part[HOST_OS]);
            while ((got = fread(cbuf, 1, sizeof cbuf, part[HOST_OS])) > 0) fwrite(cbuf, 1, got, stdout);
        } else {
            static const int order[] = {OS_WINDOWS, OS_MACOS, OS_LINUX};
            printf("/* c2 -C: three translations, Windows', macOS' and Linux's (other systems): the C compiler takes one */\n");
            for (int k = 0; k < 3; k++) {
                printf(k == 0 ? "#if defined(_WIN32)\n" : k == 1 ? "#elif defined(__APPLE__)\n" : "#else /* Linux, and the others */\n");
                rewind(part[order[k]]);
                while ((got = fread(cbuf, 1, sizeof cbuf, part[order[k]])) > 0) fwrite(cbuf, 1, got, stdout);
            }
            printf("#endif\n");
        }
        fclose(part[0]); fclose(part[1]); fclose(part[2]);
    } else {
        if (twice && (mode == 0 || mode == 'T')) {   /* (tests: another instance first, as a host's; then this one, */
            if (!cc->no_runtime) C2_runtime(cc, 1);    /* from the runtime's snapshot it left) */
            C2 *w = each_c2(cc);
            int echo = diag_echo;
            diag_echo = 0;
            compile_unit(w, "int main(void) { return 0; }\n", input, mode);   /* (another program: same folder, flags) */
            diag_echo = echo;
            C2_delete(w);
        }
        if (compile_unit(cc, NULL, input, mode) != 0) {
            for (int i = units_end; !diag_json && i < argc && strcmp(argv[i], "--"); i++)   /* gcc's habit */
                if (!strncmp(argv[i], "-l", 2) || !strncmp(argv[i], "-I", 2) || !strncmp(argv[i], "-D", 2)) {
                    fprintf(stderr, "  (%s came after the file: that's an argument for the program. c2's own options go before it)\n", argv[i]);
                    break;
                }
            return 1;
        }
    }
    if (want_stats && cc->stats) {                     /* --stats...: printed when the program ends (exit() too) */
        if (want_stats & 1) stats_text = str_dup(cc->stats);
        if (want_stats & 6) {
            Buf l = {0};
            if (want_stats & 2) buf_emit(&l, "%s", C2_stats_code(cc));
            if (want_stats & 4) buf_emit(&l, "%s", C2_stats_data(cc));
            stats_lists = str_dup(l.p ? l.p : "");
            cc_free(l.p);
        }
        atexit(print_stats);
    }
    diag_echo = 0;                                     /* (a program that compiles scripts itself: it shows their messages) */
    int ret = 0;
    if (mode == 0 || mode == 'T') {
        if (!C2_get(cc, "main")) { say_error(diag_json ? "no main function" : "error: no main function"); return 1; }
        if (units_skipped) argv[argi - 1] = (char *)input;
        if (*C2_structs(cc)) fputs(C2_structs(cc), stdout), fflush(stdout);
        ret = C2_run_main(cc, argc - argi + 1, argv + argi - 1);
        c2_run.exit_code = ret, c2_run.returned = 1;
#ifndef NO_MIR
        host_atexit_run(cc->ctx);                      /* as a native program ends: its code and data stay until the process does, */
#endif
        return ret;                                    /* since a library's thread may still be calling it (SDL's audio) */
    }
    C2_delete(cc);
    return ret;   /* in run modes: main()'s result, like c2m -eg */
}

/* c2 needs an 8 MB stack (the parser recurses; MSVC's unoptimized frames are big).  Make.bat links with
   /STACK:8388608; a plain `cl c2.c 3rd\mir.c 3rd\mir-gen.c` gets Windows' 1 MB and would crash in
   silence (a stack overflow says nothing): then c2 runs on a thread of its own with 8 MB. */
#if defined(_WIN32) && !defined(__C2C__)
__declspec(dllimport) void __stdcall GetCurrentThreadStackLimits(size_t *low, size_t *high);
__declspec(dllimport) void *__stdcall CreateThread(void *, size_t, C2_DWORD (__stdcall *)(void *), void *, C2_DWORD, C2_DWORD *);
__declspec(dllimport) C2_DWORD __stdcall WaitForSingleObject(void *, C2_DWORD);
static int c2_argc, c2_ret;
static char **c2_argv;
static C2_DWORD __stdcall c2_thread(void *unused) { (void)unused; c2_ret = c2_main(c2_argc, c2_argv); return 0; }
int main(int argc, char **argv) {
    size_t lo = 0, hi = 0;
    GetCurrentThreadStackLimits(&lo, &hi);
    if (hi - lo < ((size_t)8 << 20) - 65536) {
        c2_argc = argc, c2_argv = argv;
        void *t = CreateThread(NULL, (size_t)8 << 20, c2_thread, NULL, 0x00010000 /* STACK_SIZE_PARAM_IS_A_RESERVATION */, NULL);
        if (t) { WaitForSingleObject(t, 0xFFFFFFFF); CloseHandle(t); return c2_ret; }
    }
    return c2_main(argc, argv);
}
#else
int main(int argc, char **argv) { return c2_main(argc, argv); }
#endif
#endif /* C2_NO_MAIN */
