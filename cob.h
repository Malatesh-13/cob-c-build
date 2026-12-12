#ifdef COB_IMPLEMENTATION
#ifndef _XOPEN_SOURCE
#define _XOPEN_SOURCE 700
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#define _DEFAULT_SOURCE
#endif

#ifndef COB_H_
#define COB_H_

#ifndef COBDEF
#define COBDEF
#endif

#ifndef COB_ASSERT
#include <assert.h>
#define COB_ASSERT assert
#endif

#ifndef COB_REALLOC
#include <stdlib.h>
#define COB_REALLOC realloc
#endif

#ifndef COB_FREE
#include <stdlib.h>
#define COB_FREE free
#endif

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

#define COB_VERSION_MAJOR 0
#define COB_VERSION_MINOR 1
#define COB_VERSION_PATCH 0

#define COB_HASH_BYTES        32
#define COB_HASH_HEX_CHARS    64

#ifndef COB_MAX_DEPS
#define COB_MAX_DEPS          256
#endif
#ifndef COB_MAX_TASKS
#define COB_MAX_TASKS         8192
#endif
#ifndef COB_MAX_FLAGS
#define COB_MAX_FLAGS         512
#endif
#ifndef COB_MAX_PATH
#define COB_MAX_PATH          4096
#endif
#ifndef COB_MAX_DEP_TASKS
#define COB_MAX_DEP_TASKS     64
#endif
#ifndef COB_MAX_SCAN_DEPTH
#define COB_MAX_SCAN_DEPTH    1000
#endif

#define COB_ERR_OK            0
#define COB_ERR_IO            (-1)
#define COB_ERR_FATAL         (-1)

#define COB_PROBE_COMPILE_ONLY        0
#define COB_PROBE_COMPILE_AND_RUN     1
#define COB_PROBE_FORCE_RUN           2

typedef struct Cob Cob;
typedef struct CobTask CobTask;
typedef struct CobFlags CobFlags;
typedef struct CobConfig CobConfig;
typedef struct CobCLI CobCLI;

typedef struct CobTraceEntry {
    char     output[COB_MAX_PATH];
    uint8_t  input_hash[COB_HASH_BYTES];
    uint8_t  cmd_hash[COB_HASH_BYTES];
    uint8_t  dep_hash[COB_HASH_BYTES];
    uint8_t  composite_hash[COB_HASH_BYTES];
    uint8_t  ast_hash[COB_HASH_BYTES]; /* LLVM Clang AST / Semantic Token Hash */
} CobTraceEntry;

typedef int (*cob_probe_fn)(CobConfig *cfg, const char *tmpdir);

typedef struct { const char **paths; size_t count; } CobObjs;

typedef enum {
    COB_LOG_INFO,
    COB_LOG_WARNING,
    COB_LOG_ERROR,
} Cob_Log_Level;

typedef struct CobTask {
    const char   *input;
    const char   *output;
    const char   *command;
    char          command_buf[2048];

    const char   *deps[COB_MAX_DEPS];
    size_t        dep_count;

    uint8_t       input_hash[COB_HASH_BYTES];
    uint8_t       cmd_hash[COB_HASH_BYTES];
    uint8_t       dep_hash[COB_HASH_BYTES];
    uint8_t       composite_hash[COB_HASH_BYTES];
    uint8_t       stored_hash[COB_HASH_BYTES];
    uint8_t       ast_hash[COB_HASH_BYTES]; /* LLVM Clang AST / Semantic Token Hash */
    bool          is_llvm_hit;

    bool          needs_rebuild;
    const char   *stale_reason;

    int           topo_index;
    int           dep_task_ids[COB_MAX_DEP_TASKS];
    int           dep_task_count;

    int           exit_code;
    bool          completed;

    CobFlags   *flags;              /* compile/link flags used to build command */
    bool          is_custom;          /* use pre-set command string (cob_custom_task) */
} CobTask;

typedef struct CobFlags {
    const char   *cflags[COB_MAX_FLAGS];
    size_t        cflag_count;
    const char   *includes[COB_MAX_FLAGS];
    size_t        include_count;
    const char   *defines[COB_MAX_FLAGS];
    size_t        define_count;
    const char   *ldflags[COB_MAX_FLAGS];
    size_t        ldflag_count;
} CobFlags;

typedef struct CobConfig {
    const char   *cc;
    const char   *ar;
    const char   *sysroot;
    const char   *host;
    const char   *target;
    bool          cross_compiling;

    struct { const char *key; const char *value; } probes[128];
    size_t        probe_count;

    const char   *cache_path;
    bool          cache_valid;
    uint8_t       cc_hash[COB_HASH_BYTES];

    struct {
        const char     *name;
        cob_probe_fn  fn;
        int             flags;
    }             probe_reg[32];
    size_t        probe_reg_count;
} CobConfig;

typedef struct CobCLI {
    bool          explain;
    bool          no_color;
    bool          dry_run;
    int           jobs;
    const char   *explain_file;
    const char   *what_affects;
    bool          clean;
    bool          reconfigure;
    bool          verbose;
    bool          llvm_ast;   /* --llvm-ast or --semantic-hash */
    bool          visualize;  /* --visualize or --graph */
} CobCLI;

struct Cob {
    CobTask    *tasks;
    size_t        task_count;
    size_t        task_cap;

    CobConfig  *config;
    CobCLI      cli;

    const char   *build_dir;
    const char   *source_root;

    CobTraceEntry *traces;
    size_t        trace_count;
    size_t        trace_cap;

    double        t_configure;
    double        t_compile;
    double        t_link;
    double        t_total;

    int           error_count;
    bool          fatal;
};

/* Lifecycle */
COBDEF Cob *cob_new(int argc, char **argv);
COBDEF void   cob_free(Cob *f);
COBDEF int    cob_build(Cob *f);
COBDEF int    cob_clean(Cob *f);

/* Hashing */
COBDEF int    cob_hash_file(const char *path, uint8_t out[COB_HASH_BYTES]);
COBDEF int    cob_hash_string(const void *buf, size_t len, uint8_t out[COB_HASH_BYTES]);
COBDEF void   cob_hash_hex(const uint8_t hash[COB_HASH_BYTES], char *hex_out);

/* Paths / FS */
COBDEF char  *cob_path_join(Cob *f, const char *a, const char *b);
COBDEF bool   cob_mkdir_p(const char *path);
COBDEF int    cob_file_exists(const char *path);
COBDEF char  *cob_shell_quote(Cob *f, const char *s);

/* CLI */
COBDEF void   cob_cli_parse(Cob *f, int argc, char **argv);

/* Dependency scanner */
COBDEF size_t cob_scan_deps(Cob *f, const char *source_path, CobFlags *flags,
                                const char **out_paths, size_t out_cap);
COBDEF char  *cob_resolve_include(Cob *f, const char *including_file, const char *header_name,
                                      CobFlags *flags);
COBDEF void   cob_scan_all_deps(Cob *f, CobFlags *flags);

/* Trace store */
COBDEF int    cob_trace_load(Cob *f);
COBDEF int    cob_trace_save(Cob *f);
COBDEF bool   cob_trace_lookup(Cob *f, const char *output, uint8_t out[COB_HASH_BYTES]);
COBDEF void   cob_trace_update(Cob *f, const char *output, const uint8_t hash[COB_HASH_BYTES]);

/* Logging */
COBDEF void   cob_log(Cob_Log_Level level, const char *fmt, ...) __attribute__((format(printf, 2, 3)));

/* Configure */
COBDEF CobConfig *cob_configure(Cob *f, const char *cc, const char *target);
COBDEF void         cob_probe_add(CobConfig *cfg, const char *name, cob_probe_fn fn, int flags);
COBDEF const char  *cob_config_get(CobConfig *cfg, const char *key);
COBDEF int          cob_config_has(CobConfig *cfg, const char *key);
COBDEF void         cob_reconfigure(Cob *f);
COBDEF int          cob_probe_compile(CobConfig *cfg, const char *tmpdir,
                                          const char *name, const char *source,
                                          const char *extra_flags);

/* Rebuild */
COBDEF void cob_self_check(int argc, char **argv);
#define COB_GO_REBUILD(argc, argv) cob_self_check((argc), (argv))

#define COB_GLOB_LINK(f, pattern, flags, output) \
    do { CobObjs cob__objs_ = {0}; \
         cob_compile_glob((f), (pattern), (flags), &cob__objs_); \
         cob_link((f), (output), cob__objs_, (flags)); } while(0)

/* Flags */
COBDEF CobFlags *cob_flags_new(Cob *f);
COBDEF void        cob_flags_add_cflag(CobFlags *fl, const char *flag);
COBDEF void        cob_flags_add_include(CobFlags *fl, const char *path);
COBDEF void        cob_flags_add_define(CobFlags *fl, const char *name, const char *value);
COBDEF void        cob_flags_add_ldflag(CobFlags *fl, const char *flag);
COBDEF CobFlags *cob_flags_merge(CobFlags *base, CobFlags *overlay);

/* Build graph */
COBDEF int  cob_compile(Cob *f, const char *input, const char *output, CobFlags *flags);
COBDEF int  cob_compile_glob(Cob *f, const char *pattern, CobFlags *flags, CobObjs *outputs);
COBDEF int  cob_link(Cob *f, const char *output, CobObjs inputs, CobFlags *flags);
COBDEF int  cob_archive(Cob *f, const char *output, CobObjs inputs);
COBDEF int  cob_custom_task(Cob *f, const char *command, const char *output,
                                const char **depends_on, size_t dep_count);
COBDEF int  cob_dag_sort(Cob *f);
COBDEF void cob_mark_stale(Cob *f);
COBDEF bool cob_task_needs_rebuild(Cob *f, CobTask *task);

COBDEF void cob_what_affects(Cob *f, const char *file);
COBDEF void cob_explain_task(Cob *f, CobTask *task);

/* Graph Visualization & LLVM Integration */
COBDEF int  cob_graph_export_dot(Cob *f, const char *path);
COBDEF int  cob_graph_export_html(Cob *f, const char *path);
COBDEF void cob_enable_llvm_ast(Cob *f, bool enable);
COBDEF void cob_enable_visualizer(Cob *f, bool enable);

#endif /* COB_H_ */

#ifdef COB_IMPLEMENTATION

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#ifndef COB_DA_INIT_CAP
#define COB_DA_INIT_CAP 256
#endif

#ifndef COB_TEMP_CAPACITY
#define COB_TEMP_CAPACITY (8 * 1024 * 1024)
#endif

#define COB_UNUSED(x) (void)(x)
#define COB_ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

#ifdef _WIN32
#error "COB requires a POSIX host."
#endif

#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <glob.h>

#define cob_da_reserve(da, need) do { \
    if ((need) > (da)->capacity) { \
        if ((da)->capacity == 0) (da)->capacity = COB_DA_INIT_CAP; \
        while ((need) > (da)->capacity) (da)->capacity *= 2; \
        (da)->items = (typeof((da)->items))COB_REALLOC((da)->items, (da)->capacity * sizeof(*(da)->items)); \
        COB_ASSERT((da)->items); \
    } \
} while (0)

#define cob_da_append(da, item) do { \
    cob_da_reserve((da), (da)->count + 1); \
    (da)->items[(da)->count++] = (item); \
} while (0)

static size_t cob__temp_size;
static char cob__temp[COB_TEMP_CAPACITY];

static char *cob__temp_alloc(size_t n)
{
    COB_ASSERT(cob__temp_size + n <= COB_TEMP_CAPACITY);
    char *p = cob__temp + cob__temp_size;
    cob__temp_size += n;
    return p;
}

static char *cob__temp_strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = cob__temp_alloc(n);
    memcpy(d, s, n);
    return d;
}

static char *cob__temp_sprintf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    va_list ap2;
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap2);
    va_end(ap2);
    COB_ASSERT(n >= 0);
    char *buf = cob__temp_alloc((size_t)n + 1);
    vsnprintf(buf, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return buf;
}

static size_t cob__temp_save(void) { return cob__temp_size; }

static void cob__temp_rewind(size_t mark) { cob__temp_size = mark; }

static char *cob__strdup_path(const char *s);
static void cob__self_check_impl(Cob *f, int argc, char **argv);

static void cob__trace_append(Cob *f, CobTraceEntry ent)
{
    if (f->trace_count >= f->trace_cap) {
        f->trace_cap = f->trace_cap ? f->trace_cap * 2 : COB_DA_INIT_CAP;
        f->traces = (CobTraceEntry *)COB_REALLOC(f->traces, f->trace_cap * sizeof(*f->traces));
        COB_ASSERT(f->traces);
    }
    f->traces[f->trace_count++] = ent;
}

COBDEF void cob_log(Cob_Log_Level level, const char *fmt, ...)
{
    const char *tag = "INFO";
    switch (level) {
    case COB_LOG_WARNING: tag = "WARNING"; break;
    case COB_LOG_ERROR:   tag = "ERROR";   break;
    default: break;
    }
    fprintf(stderr, "[%s] ", tag);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

typedef uint8_t  Cob__Byte;
typedef uint32_t Cob__Word;

typedef struct {
    Cob__Byte data[64];
    Cob__Word datalen;
    unsigned long long bitlen;
    Cob__Word state[8];
} Cob__SHA256_CTX;

static const Cob__Word cob__sha256_k[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

#define COB__ROTR(x,n) (((x) >> (n)) | ((x) << (32-(n))))
#define COB__CH(x,y,z)  (((x) & (y)) ^ (~(x) & (z)))
#define COB__MAJ(x,y,z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define COB__EP0(x) (COB__ROTR(x,2) ^ COB__ROTR(x,13) ^ COB__ROTR(x,22))
#define COB__EP1(x) (COB__ROTR(x,6) ^ COB__ROTR(x,11) ^ COB__ROTR(x,25))
#define COB__SIG0(x) (COB__ROTR(x,7) ^ COB__ROTR(x,18) ^ ((x) >> 3))
#define COB__SIG1(x) (COB__ROTR(x,17) ^ COB__ROTR(x,19) ^ ((x) >> 10))

static void cob__sha256_transform(Cob__SHA256_CTX *ctx, const Cob__Byte data[])
{
    Cob__Word a, b, c, d, e, f, g, h, i, j, t1, t2, m[64];

    for (i = 0, j = 0; i < 16; ++i, j += 4)
        m[i] = ((Cob__Word)data[j] << 24) | ((Cob__Word)data[j+1] << 16) |
               ((Cob__Word)data[j+2] << 8) | (Cob__Word)data[j+3];
    for (; i < 64; ++i)
        m[i] = COB__SIG1(m[i-2]) + m[i-7] + COB__SIG0(m[i-15]) + m[i-16];

    a = ctx->state[0]; b = ctx->state[1]; c = ctx->state[2]; d = ctx->state[3];
    e = ctx->state[4]; f = ctx->state[5]; g = ctx->state[6]; h = ctx->state[7];

    for (i = 0; i < 64; ++i) {
        t1 = h + COB__EP1(e) + COB__CH(e,f,g) + cob__sha256_k[i] + m[i];
        t2 = COB__EP0(a) + COB__MAJ(a,b,c);
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}

static void cob__sha256_init(Cob__SHA256_CTX *ctx)
{
    ctx->datalen = 0;
    ctx->bitlen = 0;
    ctx->state[0] = 0x6a09e667; ctx->state[1] = 0xbb67ae85;
    ctx->state[2] = 0x3c6ef372; ctx->state[3] = 0xa54ff53a;
    ctx->state[4] = 0x510e527f; ctx->state[5] = 0x9b05688c;
    ctx->state[6] = 0x1f83d9ab; ctx->state[7] = 0x5be0cd19;
}

static void cob__sha256_update(Cob__SHA256_CTX *ctx, const Cob__Byte *data, size_t len)
{
    for (size_t idx = 0; idx < len; ++idx) {
        ctx->data[ctx->datalen] = data[idx];
        ctx->datalen++;
        if (ctx->datalen == 64) {
            cob__sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
}

static void cob__sha256_final(Cob__SHA256_CTX *ctx, Cob__Byte hash[])
{
    Cob__Word i = ctx->datalen;

    if (ctx->datalen < 56) {
        ctx->data[i++] = 0x80;
        while (i < 56) ctx->data[i++] = 0x00;
    } else {
        ctx->data[i++] = 0x80;
        while (i < 64) ctx->data[i++] = 0x00;
        cob__sha256_transform(ctx, ctx->data);
        memset(ctx->data, 0, 56);
    }

    ctx->bitlen += ctx->datalen * 8;
    ctx->data[63] = (Cob__Byte)(ctx->bitlen);
    ctx->data[62] = (Cob__Byte)(ctx->bitlen >> 8);
    ctx->data[61] = (Cob__Byte)(ctx->bitlen >> 16);
    ctx->data[60] = (Cob__Byte)(ctx->bitlen >> 24);
    ctx->data[59] = (Cob__Byte)(ctx->bitlen >> 32);
    ctx->data[58] = (Cob__Byte)(ctx->bitlen >> 40);
    ctx->data[57] = (Cob__Byte)(ctx->bitlen >> 48);
    ctx->data[56] = (Cob__Byte)(ctx->bitlen >> 56);
    cob__sha256_transform(ctx, ctx->data);

    for (i = 0; i < 4; ++i) {
        hash[i]      = (Cob__Byte)((ctx->state[0] >> (24 - i * 8)) & 0xff);
        hash[i + 4]  = (Cob__Byte)((ctx->state[1] >> (24 - i * 8)) & 0xff);
        hash[i + 8]  = (Cob__Byte)((ctx->state[2] >> (24 - i * 8)) & 0xff);
        hash[i + 12] = (Cob__Byte)((ctx->state[3] >> (24 - i * 8)) & 0xff);
        hash[i + 16] = (Cob__Byte)((ctx->state[4] >> (24 - i * 8)) & 0xff);
        hash[i + 20] = (Cob__Byte)((ctx->state[5] >> (24 - i * 8)) & 0xff);
        hash[i + 24] = (Cob__Byte)((ctx->state[6] >> (24 - i * 8)) & 0xff);
        hash[i + 28] = (Cob__Byte)((ctx->state[7] >> (24 - i * 8)) & 0xff);
    }
}

COBDEF int cob_hash_string(const void *buf, size_t len, uint8_t out[COB_HASH_BYTES])
{
    Cob__SHA256_CTX ctx;
    cob__sha256_init(&ctx);
    if (len > 0) {
        COB_ASSERT(buf);
        cob__sha256_update(&ctx, (const Cob__Byte *)buf, len);
    }
    cob__sha256_final(&ctx, out);
    return COB_ERR_OK;
}

COBDEF void cob_hash_hex(const uint8_t hash[COB_HASH_BYTES], char *hex_out)
{
    static const char *hex = "0123456789abcdef";
    for (int i = 0; i < COB_HASH_BYTES; ++i) {
        hex_out[i * 2]     = hex[(hash[i] >> 4) & 0xf];
        hex_out[i * 2 + 1] = hex[hash[i] & 0xf];
    }
    hex_out[COB_HASH_HEX_CHARS] = '\0';
}

COBDEF int cob_hash_file(const char *path, uint8_t out[COB_HASH_BYTES])
{
    memset(out, 0, COB_HASH_BYTES);
    FILE *fp = fopen(path, "rb");
    if (!fp) return COB_ERR_IO;

    Cob__SHA256_CTX ctx;
    cob__sha256_init(&ctx);
    Cob__Byte chunk[65536];
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), fp)) > 0)
        cob__sha256_update(&ctx, chunk, n);
    if (ferror(fp)) {
        fclose(fp);
        memset(out, 0, COB_HASH_BYTES);
        return COB_ERR_IO;
    }
    fclose(fp);
    cob__sha256_final(&ctx, out);
    return COB_ERR_OK;
}

COBDEF int cob_file_exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

COBDEF bool cob_mkdir_p(const char *path)
{
    char buf[COB_MAX_PATH];
    snprintf(buf, sizeof(buf), "%s", path);
    size_t len = strlen(buf);
    if (len == 0) return false;
    if (buf[len - 1] == '/') buf[len - 1] = '\0';

    for (char *p = buf + 1; *p; ++p) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(buf, 0755) != 0 && errno != EEXIST) return false;
            *p = '/';
        }
    }
    if (mkdir(buf, 0755) != 0 && errno != EEXIST) return false;
    return true;
}

COBDEF char *cob_path_join(Cob *f, const char *a, const char *b)
{
    COB_UNUSED(f);
    size_t la = strlen(a), lb = strlen(b);
    bool slash = la > 0 && a[la - 1] == '/';
    size_t need = la + lb + (slash ? 1 : 2);
    char *out = cob__temp_alloc(need);
    if (slash)
        snprintf(out, need, "%s%s", a, b);
    else
        snprintf(out, need, "%s/%s", a, b);
    return out;
}

COBDEF char *cob_shell_quote(Cob *f, const char *s)
{
    COB_UNUSED(f);
    size_t extra = 3;
    for (const char *p = s; *p; ++p)
        if (*p == '\'') extra += 3;
        else extra += 1;
    char *out = cob__temp_alloc(extra);
    char *w = out;
    *w++ = '\'';
    for (const char *p = s; *p; ++p) {
        if (*p == '\'') {
            *w++ = '\'';
            *w++ = '\\';
            *w++ = '\'';
            *w++ = '\'';
        } else {
            *w++ = *p;
        }
    }
    *w++ = '\'';
    *w = '\0';
    return out;
}

/* CLI */

static bool cob__is_tty(void)
{
    return isatty(STDOUT_FILENO);
}

COBDEF void cob_cli_parse(Cob *f, int argc, char **argv)
{
    f->cli.jobs = 0;
    for (int i = 1; i < argc; ++i) {
        const char *a = argv[i];
        if (strcmp(a, "--explain") == 0) {
            f->cli.explain = true;
            if (i + 1 < argc && argv[i + 1][0] != '-')
                f->cli.explain_file = cob__temp_strdup(argv[++i]);
        } else if (strcmp(a, "--no-color") == 0) {
            f->cli.no_color = true;
        } else if (strcmp(a, "--dry-run") == 0) {
            f->cli.dry_run = true;
        } else if (strcmp(a, "--clean") == 0) {
            f->cli.clean = true;
        } else if (strcmp(a, "--reconfigure") == 0) {
            f->cli.reconfigure = true;
        } else if (strcmp(a, "--verbose") == 0) {
            f->cli.verbose = true;
        } else if (strcmp(a, "--llvm-ast") == 0 || strcmp(a, "--semantic-hash") == 0) {
            f->cli.llvm_ast = true;
        } else if (strcmp(a, "--visualize") == 0 || strcmp(a, "--graph") == 0) {
            f->cli.visualize = true;
        } else if (strncmp(a, "-j", 2) == 0) {
            int n = 0;
            if (a[2] == '\0' && i + 1 < argc)
                n = atoi(argv[++i]);
            else
                n = atoi(a + 2);
            if (n <= 0) {
                cob_log(COB_LOG_WARNING, "-j %d invalid; using 1", n);
                n = 1;
            }
            f->cli.jobs = n;
        } else if (strcmp(a, "--what-affects") == 0 && i + 1 < argc) {
            f->cli.what_affects = cob__temp_strdup(argv[++i]);
        }
    }
    if (!f->cli.no_color && !cob__is_tty())
        f->cli.no_color = true;
}

COBDEF void cob_enable_llvm_ast(Cob *f, bool enable) { if (f) f->cli.llvm_ast = enable; }
COBDEF void cob_enable_visualizer(Cob *f, bool enable) { if (f) f->cli.visualize = enable; }

static bool cob__dep_list_has(const char **paths, size_t count, const char *path)
{
    for (size_t i = 0; i < count; ++i)
        if (strcmp(paths[i], path) == 0) return true;
    return false;
}

static bool cob__stack_has(const char **stack, size_t depth, const char *path)
{
    for (size_t i = 0; i < depth; ++i)
        if (strcmp(stack[i], path) == 0) return true;
    return false;
}

static char *cob__dir_of(Cob *f, const char *path)
{
    COB_UNUSED(f);
    const char *slash = strrchr(path, '/');
    if (!slash) return cob__temp_strdup(".");
    size_t n = (size_t)(slash - path);
    if (n == 0) return cob__temp_strdup("/");
    char *d = cob__temp_alloc(n + 1);
    memcpy(d, path, n);
    d[n] = '\0';
    return d;
}

COBDEF char *cob_resolve_include(Cob *f, const char *including_file, const char *header_name,
                                     CobFlags *flags)
{
    COB_UNUSED(f);
    char candidates[COB_MAX_FLAGS + 2][COB_MAX_PATH];
    size_t nc = 0;

    if (header_name[0] == '/') {
        snprintf(candidates[nc++], COB_MAX_PATH, "%s", header_name);
    } else {
        char *idir = cob__dir_of(f, including_file);
        snprintf(candidates[nc++], COB_MAX_PATH, "%s/%s", idir, header_name);
    }

    if (flags) {
        for (size_t i = 0; i < flags->include_count && nc < COB_ARRAY_LEN(candidates); ++i) {
            const char *inc = flags->includes[i];
            size_t len = strlen(inc);
            if (len > 0 && inc[len - 1] == '/')
                snprintf(candidates[nc++], COB_MAX_PATH, "%s%s", inc, header_name);
            else
                snprintf(candidates[nc++], COB_MAX_PATH, "%s/%s", inc, header_name);
        }
    }

    for (size_t i = 0; i < nc; ++i) {
        char resolved[COB_MAX_PATH];
        if (realpath(candidates[i], resolved))
            return cob__temp_strdup(resolved);
        if (cob_file_exists(candidates[i]))
            return cob__temp_strdup(candidates[i]);
    }
    return NULL;
}

static void cob__scan_line_includes(const char *line, char names[][COB_MAX_PATH], size_t *name_count)
{
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '#') return;

    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (strncmp(p, "include", 7) != 0) return;

    p += 7;
    while (*p == ' ' || *p == '\t') p++;
    if (*name_count >= COB_MAX_DEPS) return;

    if (*p != '"') return;

    p++;
    const char *end = strchr(p, '"');
    if (!end) return;

    size_t len = (size_t)(end - p);
    if (len >= COB_MAX_PATH) len = COB_MAX_PATH - 1;
    memcpy(names[*name_count], p, len);
    names[*name_count][len] = '\0';
    (*name_count)++;
}

static size_t cob__scan_deps_rec(Cob *f, const char *path, CobFlags *flags,
                                   const char **out_paths, size_t out_cap, size_t out_count,
                                   const char **stack, size_t depth, bool *cycle_warned)
{
    if (depth >= COB_MAX_SCAN_DEPTH) {
        cob_log(COB_LOG_WARNING, "include depth limit (%d) at %s", COB_MAX_SCAN_DEPTH, path);
        return out_count;
    }

    char resolved[COB_MAX_PATH];
    if (!realpath(path, resolved)) {
        if (!cob_file_exists(path)) {
            cob_log(COB_LOG_WARNING, "cannot read source for deps: %s", path);
            return out_count;
        }
        snprintf(resolved, sizeof(resolved), "%s", path);
    }

    if (cob__stack_has(stack, depth, resolved)) {
        if (!*cycle_warned) {
            cob_log(COB_LOG_WARNING, "circular #include detected at %s", resolved);
            *cycle_warned = true;
        }
        return out_count;
    }

    stack[depth] = cob__temp_strdup(resolved);

    FILE *fp = fopen(resolved, "rb");
    if (!fp) {
        cob_log(COB_LOG_WARNING, "cannot open %s: %s", resolved, strerror(errno));
        return out_count;
    }

    char line[COB_MAX_PATH * 2];
    while (fgets(line, sizeof(line), fp)) {
        char names[COB_MAX_DEPS][COB_MAX_PATH];
        size_t nnames = 0;
        cob__scan_line_includes(line, names, &nnames);
        for (size_t i = 0; i < nnames; ++i) {
            char *hdr = cob_resolve_include(f, resolved, names[i], flags);
            if (!hdr) {
                cob_log(COB_LOG_WARNING, "header not found: %s (included from %s)", names[i], resolved);
                continue;
            }
            char hdr_resolved[COB_MAX_PATH];
            if (!realpath(hdr, hdr_resolved))
                snprintf(hdr_resolved, sizeof(hdr_resolved), "%s", hdr);

            if (!cob__dep_list_has(out_paths, out_count, hdr_resolved) && out_count < out_cap)
                out_paths[out_count++] = cob__temp_strdup(hdr_resolved);

            out_count = cob__scan_deps_rec(f, hdr_resolved, flags, out_paths, out_cap, out_count,
                                             stack, depth + 1, cycle_warned);
        }
    }
    fclose(fp);
    return out_count;
}

COBDEF size_t cob_scan_deps(Cob *f, const char *source_path, CobFlags *flags,
                                const char **out_paths, size_t out_cap)
{
    const char *stack[COB_MAX_SCAN_DEPTH + 1];
    memset(stack, 0, sizeof(stack));
    bool cycle_warned = false;
    return cob__scan_deps_rec(f, source_path, flags, out_paths, out_cap, 0, stack, 0, &cycle_warned);
}

COBDEF void cob_scan_all_deps(Cob *f, CobFlags *flags)
{
    for (size_t t = 0; t < f->task_count; ++t) {
        CobTask *task = &f->tasks[t];
        if (!task->input) continue;
        CobFlags *fl = task->flags ? task->flags : flags;
        const char *buf[COB_MAX_DEPS];
        size_t n = cob_scan_deps(f, task->input, fl, buf, COB_MAX_DEPS);
        task->dep_count = n < COB_MAX_DEPS ? n : COB_MAX_DEPS;
        for (size_t i = 0; i < task->dep_count; ++i)
            task->deps[i] = buf[i];
    }
}

static bool cob__trace_parse_hex(const char *s, uint8_t out[COB_HASH_BYTES])
{
    if (strlen(s) != COB_HASH_HEX_CHARS) return false;
    for (int i = 0; i < COB_HASH_BYTES; ++i) {
        unsigned v = 0;
        for (int d = 0; d < 2; ++d) {
            char c = s[i * 2 + d];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
            else return false;
        }
        out[i] = (uint8_t)v;
    }
    return true;
}

COBDEF int cob_trace_load(Cob *f)
{
    char path[COB_MAX_PATH];
    snprintf(path, sizeof(path), "%s/traces", f->build_dir);
    FILE *fp = fopen(path, "r");
    if (!fp) {
        f->trace_count = 0;
        return COB_ERR_OK;
    }

    char line[COB_MAX_PATH + (COB_HASH_HEX_CHARS * 4) + 64];
    bool warned = false;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';

        char *tokens[6] = {0};
        size_t ntok = 0;
        char *saveptr = NULL;
        for (char *tok = strtok_r(line, " \t", &saveptr);
             tok && ntok < COB_ARRAY_LEN(tokens);
             tok = strtok_r(NULL, " \t", &saveptr))
        {
            tokens[ntok++] = tok;
        }

        if (ntok < 2) {
            if (!warned) {
                cob_log(COB_LOG_WARNING, "corrupt trace line, ignoring bad entries");
                warned = true;
            }
            continue;
        }

        CobTraceEntry ent;
        memset(&ent, 0, sizeof(ent));

        if (ntok >= 6 &&
            cob__trace_parse_hex(tokens[0], ent.input_hash) &&
            cob__trace_parse_hex(tokens[1], ent.cmd_hash) &&
            cob__trace_parse_hex(tokens[2], ent.dep_hash) &&
            cob__trace_parse_hex(tokens[3], ent.composite_hash) &&
            cob__trace_parse_hex(tokens[4], ent.ast_hash))
        {
            snprintf(ent.output, sizeof(ent.output), "%s", tokens[5]);
            cob__trace_append(f, ent);
            continue;
        }

        if (ntok >= 5 &&
            cob__trace_parse_hex(tokens[0], ent.input_hash) &&
            cob__trace_parse_hex(tokens[1], ent.cmd_hash) &&
            cob__trace_parse_hex(tokens[2], ent.dep_hash) &&
            cob__trace_parse_hex(tokens[3], ent.composite_hash))
        {
            snprintf(ent.output, sizeof(ent.output), "%s", tokens[4]);
            cob__trace_append(f, ent);
            continue;
        }

        if (cob__trace_parse_hex(tokens[0], ent.composite_hash)) {
            snprintf(ent.output, sizeof(ent.output), "%s", tokens[1]);
            cob__trace_append(f, ent);
            continue;
        }
    }
    fclose(fp);
    return COB_ERR_OK;
}

COBDEF bool cob_trace_lookup(Cob *f, const char *output, uint8_t out[COB_HASH_BYTES])
{
    for (size_t i = 0; i < f->trace_count; ++i) {
        if (strcmp(f->traces[i].output, output) == 0) {
            memcpy(out, f->traces[i].composite_hash, COB_HASH_BYTES);
            return true;
        }
    }
    return false;
}

COBDEF void cob_trace_update(Cob *f, const char *output, const uint8_t hash[COB_HASH_BYTES])
{
    for (size_t i = 0; i < f->trace_count; ++i) {
        if (strcmp(f->traces[i].output, output) == 0) {
            memset(f->traces[i].input_hash, 0, COB_HASH_BYTES);
            memset(f->traces[i].cmd_hash, 0, COB_HASH_BYTES);
            memset(f->traces[i].dep_hash, 0, COB_HASH_BYTES);
            memcpy(f->traces[i].composite_hash, hash, COB_HASH_BYTES);
            return;
        }
    }
    CobTraceEntry ent;
    memset(&ent, 0, sizeof(ent));
    snprintf(ent.output, sizeof(ent.output), "%s", output);
    memcpy(ent.composite_hash, hash, COB_HASH_BYTES);
    cob__trace_append(f, ent);
}

static void cob__trace_update_task(Cob *f, const CobTask *task)
{
    for (size_t i = 0; i < f->trace_count; ++i) {
        if (strcmp(f->traces[i].output, task->output) == 0) {
            memcpy(f->traces[i].input_hash, task->input_hash, COB_HASH_BYTES);
            memcpy(f->traces[i].cmd_hash, task->cmd_hash, COB_HASH_BYTES);
            memcpy(f->traces[i].dep_hash, task->dep_hash, COB_HASH_BYTES);
            memcpy(f->traces[i].composite_hash, task->composite_hash, COB_HASH_BYTES);
            memcpy(f->traces[i].ast_hash, task->ast_hash, COB_HASH_BYTES);
            return;
        }
    }
    CobTraceEntry ent;
    memset(&ent, 0, sizeof(ent));
    snprintf(ent.output, sizeof(ent.output), "%s", task->output);
    memcpy(ent.input_hash, task->input_hash, COB_HASH_BYTES);
    memcpy(ent.cmd_hash, task->cmd_hash, COB_HASH_BYTES);
    memcpy(ent.dep_hash, task->dep_hash, COB_HASH_BYTES);
    memcpy(ent.composite_hash, task->composite_hash, COB_HASH_BYTES);
    memcpy(ent.ast_hash, task->ast_hash, COB_HASH_BYTES);
    cob__trace_append(f, ent);
}

COBDEF int cob_trace_save(Cob *f)
{
    if (!cob_mkdir_p(f->build_dir)) {
        cob_log(COB_LOG_WARNING, "could not create %s", f->build_dir);
        return COB_ERR_IO;
    }

    char tmp[COB_MAX_PATH];
    char final[COB_MAX_PATH];
    snprintf(tmp, sizeof(tmp), "%s/traces.tmp", f->build_dir);
    snprintf(final, sizeof(final), "%s/traces", f->build_dir);

    FILE *fp = fopen(tmp, "w");
    if (!fp) {
        cob_log(COB_LOG_WARNING, "could not write %s: %s", tmp, strerror(errno));
        return COB_ERR_IO;
    }

    fprintf(fp, "# .cob/traces — COB trace store\n");
    fprintf(fp, "# format: <input_hash> <cmd_hash> <dep_hash> <composite_hash> <ast_hash> <output>\n");
    for (size_t i = 0; i < f->trace_count; ++i) {
        char input_hex[COB_HASH_HEX_CHARS + 1];
        char cmd_hex[COB_HASH_HEX_CHARS + 1];
        char dep_hex[COB_HASH_HEX_CHARS + 1];
        char comp_hex[COB_HASH_HEX_CHARS + 1];
        char ast_hex[COB_HASH_HEX_CHARS + 1];
        cob_hash_hex(f->traces[i].input_hash, input_hex);
        cob_hash_hex(f->traces[i].cmd_hash, cmd_hex);
        cob_hash_hex(f->traces[i].dep_hash, dep_hex);
        cob_hash_hex(f->traces[i].composite_hash, comp_hex);
        cob_hash_hex(f->traces[i].ast_hash, ast_hex);
        fprintf(fp, "%s %s %s %s %s %s\n",
                input_hex, cmd_hex, dep_hex, comp_hex, ast_hex, f->traces[i].output);
    }
    fclose(fp);

    if (rename(tmp, final) != 0) {
        cob_log(COB_LOG_WARNING, "could not rename trace file: %s", strerror(errno));
        return COB_ERR_IO;
    }
    return COB_ERR_OK;
}

static void cob__task_ensure_cap(Cob *f)
{
    if (f->task_count < f->task_cap) return;
    f->task_cap *= 2;
    f->tasks = (CobTask *)COB_REALLOC(f->tasks, f->task_cap * sizeof(CobTask));
    COB_ASSERT(f->tasks);
}

static const char *cob__default_cc(Cob *f)
{
    if (f && f->config && f->config->cc)
        return f->config->cc;
    const char *cc = getenv("CC");
    return cc && cc[0] ? cc : "cc";
}

/* ---- toolchain identity -------------------------------------------------
   The digest of the compiler *binary* is folded into every compile/link
   command hash, so upgrading or swapping the compiler invalidates objects
   even when its name and flags are unchanged. Resolved once per process. */
static bool cob__toolchain_digest(Cob *f, uint8_t out[COB_HASH_BYTES])
{
    static uint8_t cached[COB_HASH_BYTES];
    static char    cached_for[COB_MAX_PATH + 1];
    static bool    have = false, ok = false;
    const char *cc = cob__default_cc(f);
    if (have && strcmp(cached_for, cc) == 0) {
        memcpy(out, cached, COB_HASH_BYTES);
        return ok;
    }
    char path[COB_MAX_PATH + 1] = {0};
    if (strchr(cc, '/')) {
        snprintf(path, sizeof(path), "%s", cc);
    } else {
        const char *pathenv = getenv("PATH");
        char *copy = pathenv ? strdup(pathenv) : NULL;
        for (char *save = NULL, *dir = copy ? strtok_r(copy, ":", &save) : NULL;
             dir; dir = strtok_r(NULL, ":", &save)) {
            snprintf(path, sizeof(path), "%s/%s", dir, cc);
            if (access(path, X_OK) == 0) break;
            path[0] = '\0';
        }
        free(copy);
    }
    memset(cached, 0, COB_HASH_BYTES);
    ok = path[0] && cob_hash_file(path, cached) == COB_ERR_OK;
    snprintf(cached_for, sizeof(cached_for), "%s", cc);
    have = true;
    memcpy(out, cached, COB_HASH_BYTES);
    return ok;
}

/* H_cmd = SHA256(command || H_cc) for compiler-driven tasks; custom tasks
   run arbitrary commands and are hashed on the command text alone. */
static void cob__hash_command(Cob *f, const CobTask *task, const char *cmd,
                              uint8_t out[COB_HASH_BYTES])
{
    size_t n = strlen(cmd);
    uint8_t cc[COB_HASH_BYTES];
    if (task->is_custom || !cob__toolchain_digest(f, cc)) {
        cob_hash_string(cmd, n, out);
        return;
    }
    char *buf = malloc(n + COB_HASH_BYTES);
    memcpy(buf, cmd, n);
    memcpy(buf + n, cc, COB_HASH_BYTES);
    cob_hash_string(buf, n + COB_HASH_BYTES, out);
    free(buf);
}

static char *cob__default_output_path(Cob *f, const char *input)
{
    const char *base = strrchr(input, '/');
    base = base ? base + 1 : input;
    const char *dot = strrchr(base, '.');
    size_t stem_len = dot ? (size_t)(dot - base) : strlen(base);
    char stem[COB_MAX_PATH];
    if (stem_len >= sizeof(stem)) stem_len = sizeof(stem) - 1;
    memcpy(stem, base, stem_len);
    stem[stem_len] = '\0';
    return cob_path_join(f, f->build_dir, cob__temp_sprintf("%s.o", stem));
}

static bool cob__hash_is_zero(const uint8_t h[COB_HASH_BYTES])
{
    for (int i = 0; i < COB_HASH_BYTES; ++i)
        if (h[i] != 0) return false;
    return true;
}

static const CobTraceEntry *cob__trace_find(Cob *f, const char *output)
{
    for (size_t i = 0; i < f->trace_count; ++i)
        if (strcmp(f->traces[i].output, output) == 0)
            return &f->traces[i];
    return NULL;
}

static char *cob__flags_to_cmd_part(Cob *f, CobFlags *fl, bool include_ldflags)
{
    if (!fl) return cob__temp_strdup("");
    char *acc = cob__temp_strdup("");
    for (size_t i = 0; i < fl->include_count; ++i) {
        acc = cob__temp_sprintf("%s -I%s", acc, cob_shell_quote(f, fl->includes[i]));
    }
    for (size_t i = 0; i < fl->cflag_count; ++i) {
        acc = cob__temp_sprintf("%s %s", acc, fl->cflags[i]);
    }
    for (size_t i = 0; i < fl->define_count; ++i) {
        acc = cob__temp_sprintf("%s -D%s", acc, fl->defines[i]);
    }
    if (include_ldflags) {
        for (size_t i = 0; i < fl->ldflag_count; ++i) {
            acc = cob__temp_sprintf("%s %s", acc, fl->ldflags[i]);
        }
    }
    return acc;
}

static bool cob__output_is_archive(const char *path)
{
    size_t n = strlen(path);
    return n > 2 && path[n - 2] == '.' && path[n - 1] == 'a';
}

static char *cob__task_build_command(Cob *f, CobTask *task)
{
    if (cob__output_is_archive(task->output)) {
        char *objs = cob__temp_strdup("");
        for (int i = 0; i < task->dep_task_count; ++i) {
            CobTask *dep = &f->tasks[task->dep_task_ids[i]];
            objs = cob__temp_sprintf("%s %s", objs, cob_shell_quote(f, dep->output));
        }
        const char *ar = (f->config && f->config->ar) ? f->config->ar : "ar";
        return cob__temp_sprintf("%s rcs %s%s", ar, cob_shell_quote(f, task->output), objs);
    }

    const char *cc = cob__default_cc(f);
    char *fpart = cob__flags_to_cmd_part(f, task->flags, !task->input);
    if (task->input) {
        return cob__temp_sprintf("%s -c -o %s %s %s",
            cc,
            cob_shell_quote(f, task->output),
            cob_shell_quote(f, task->input),
            fpart);
    }
    char *objs = cob__temp_strdup("");
    for (int i = 0; i < task->dep_task_count; ++i) {
        CobTask *dep = &f->tasks[task->dep_task_ids[i]];
        objs = cob__temp_sprintf("%s %s", objs, cob_shell_quote(f, dep->output));
    }
    return cob__temp_sprintf("%s -o %s%s%s",
        cc,
        cob_shell_quote(f, task->output),
        objs,
        fpart);
}

static void cob__hash_dep_aggregate(const char * const *paths, size_t count, uint8_t out[COB_HASH_BYTES])
{
    if (count == 0) {
        memset(out, 0, COB_HASH_BYTES);
        return;
    }
    uint8_t buf[COB_MAX_DEPS * COB_HASH_BYTES];
    size_t off = 0;
    for (size_t i = 0; i < count; ++i) {
        uint8_t h[COB_HASH_BYTES];
        if (cob_hash_file(paths[i], h) != COB_ERR_OK)
            memset(h, 0, COB_HASH_BYTES);
        memcpy(buf + off, h, COB_HASH_BYTES);
        off += COB_HASH_BYTES;
    }
    cob_hash_string(buf, off, out);
}

static void cob__hash_composite(const uint8_t a[COB_HASH_BYTES],
                                  const uint8_t b[COB_HASH_BYTES],
                                  const uint8_t c[COB_HASH_BYTES],
                                  uint8_t out[COB_HASH_BYTES])
{
    uint8_t buf[COB_HASH_BYTES * 3];
    memcpy(buf, a, COB_HASH_BYTES);
    memcpy(buf + COB_HASH_BYTES, b, COB_HASH_BYTES);
    memcpy(buf + 2 * COB_HASH_BYTES, c, COB_HASH_BYTES);
    cob_hash_string(buf, sizeof(buf), out);
}

static bool cob__hash_eq(const uint8_t a[COB_HASH_BYTES], const uint8_t b[COB_HASH_BYTES])
{
    return memcmp(a, b, COB_HASH_BYTES) == 0;
}

static int cob__hash_build_driver(const char *src, uint8_t out[COB_HASH_BYTES])
{
    uint8_t src_hash[COB_HASH_BYTES];
    uint8_t dep_hash[COB_HASH_BYTES];
    uint8_t zero[COB_HASH_BYTES] = {0};
    int tmark = cob__temp_save();

    if (cob_hash_file(src, src_hash) != COB_ERR_OK) {
        cob__temp_rewind(tmark);
        return COB_ERR_IO;
    }

    const char *deps[COB_MAX_DEPS];
    size_t dep_count = cob_scan_deps(NULL, src, NULL, deps, COB_MAX_DEPS);
    cob__hash_dep_aggregate(deps, dep_count, dep_hash);
    cob__hash_composite(src_hash, dep_hash, zero, out);
    cob__temp_rewind(tmark);
    return COB_ERR_OK;
}

static int cob__llvm_semantic_hash(Cob *f, const char *source_path, CobFlags *flags, uint8_t out[COB_HASH_BYTES])
{
    COB_UNUSED(f);
    memset(out, 0, COB_HASH_BYTES);
    if (!source_path || !cob_file_exists(source_path))
        return COB_ERR_IO;

    char cmd[COB_MAX_PATH + 1024];
    char inc_flags[2048] = {0};
    if (flags) {
        for (size_t i = 0; i < flags->include_count; ++i) {
            strncat(inc_flags, " -I", sizeof(inc_flags) - strlen(inc_flags) - 1);
            strncat(inc_flags, flags->includes[i], sizeof(inc_flags) - strlen(inc_flags) - 1);
        }
        for (size_t i = 0; i < flags->define_count; ++i) {
            strncat(inc_flags, " -D", sizeof(inc_flags) - strlen(inc_flags) - 1);
            strncat(inc_flags, flags->defines[i], sizeof(inc_flags) - strlen(inc_flags) - 1);
        }
    }

    snprintf(cmd, sizeof(cmd), "clang -fsyntax-only -Xclang -dump-tokens%s %s 2>&1 1>/dev/null", inc_flags, source_path);
    FILE *pipe = popen(cmd, "r");
    if (!pipe) {
        return cob_hash_file(source_path, out);
    }

    Cob__SHA256_CTX ctx;
    cob__sha256_init(&ctx);

    char line[1024];
    size_t token_count = 0;
    while (fgets(line, sizeof(line), pipe)) {
        char *loc = strstr(line, "Loc=<");
        if (loc) {
            while (loc > line && (*(loc - 1) == '\t' || *(loc - 1) == ' ')) loc--;
            *loc = '\0';
        }
        size_t len = strlen(line);
        if (len > 0) {
            cob__sha256_update(&ctx, (const Cob__Byte *)line, len);
            cob__sha256_update(&ctx, (const Cob__Byte *)"\n", 1);
            token_count++;
        }
    }
    pclose(pipe);

    if (token_count == 0) {
        return cob_hash_file(source_path, out);
    }

    cob__sha256_final(&ctx, out);
    return COB_ERR_OK;
}

COBDEF bool cob_task_needs_rebuild(Cob *f, CobTask *task)
{
    task->stale_reason = NULL;

    if (task->input) {
        if (cob_hash_file(task->input, task->input_hash) != COB_ERR_OK) {
            task->stale_reason = "input unreadable";
            return true;
        }
    } else {
        memset(task->input_hash, 0, COB_HASH_BYTES);
        uint8_t parts[COB_MAX_DEP_TASKS * COB_HASH_BYTES];
        size_t off = 0;
        for (int i = 0; i < task->dep_task_count; ++i) {
            CobTask *dep = &f->tasks[task->dep_task_ids[i]];
            uint8_t h[COB_HASH_BYTES];
            if (cob_hash_file(dep->output, h) != COB_ERR_OK)
                memset(h, 0, COB_HASH_BYTES);
            memcpy(parts + off, h, COB_HASH_BYTES);
            off += COB_HASH_BYTES;
        }
        if (off > 0)
            cob_hash_string(parts, off, task->input_hash);
    }

    {
        size_t tmark = cob__temp_save();
        const char *cmd = task->is_custom && task->command ? task->command
                          : cob__task_build_command(f, task);
        const char *cmd_for_hash = cmd ? cmd : "";
        cob__hash_command(f, task, cmd_for_hash, task->cmd_hash);
        snprintf(task->command_buf, sizeof(task->command_buf), "%s", cmd ? cmd : "");
        task->command = task->command_buf;
        cob__temp_rewind(tmark);
    }

    cob__hash_dep_aggregate(task->deps, task->dep_count, task->dep_hash);
    cob__hash_composite(task->input_hash, task->cmd_hash, task->dep_hash, task->composite_hash);

    const CobTraceEntry *stored = cob__trace_find(f, task->output);
    if (!stored) {
        task->stale_reason = "no prior trace (first build)";
        memset(task->stored_hash, 0, COB_HASH_BYTES);
        return true;
    }
    memcpy(task->stored_hash, stored->composite_hash, COB_HASH_BYTES);
    memcpy(task->ast_hash, stored->ast_hash, COB_HASH_BYTES);

    /* Output artifact must exist on disk! */
    if (!cob_file_exists(task->output)) {
        task->stale_reason = "output artifact missing on disk";
        return true;
    }

    if (cob__hash_eq(task->composite_hash, stored->composite_hash))
        return false;

    /* LLVM Clang AST / Semantic Token Invariance Check (cHash Dietrich 2017) */
    if (f->cli.llvm_ast && task->input && !cob__hash_is_zero(stored->ast_hash)) {
        bool cmd_ok = cob__hash_is_zero(stored->cmd_hash) || cob__hash_eq(task->cmd_hash, stored->cmd_hash);
        bool dep_ok = cob__hash_is_zero(stored->dep_hash) || cob__hash_eq(task->dep_hash, stored->dep_hash);
        if (cmd_ok && dep_ok) {
            uint8_t curr_ast[COB_HASH_BYTES];
            if (cob__llvm_semantic_hash(f, task->input, task->flags, curr_ast) == COB_ERR_OK) {
                if (cob__hash_eq(curr_ast, stored->ast_hash)) {
                    task->is_llvm_hit = true;
                    task->stale_reason = "semantic match (LLVM AST unchanged, comments/formatting ignored)";
                    cob_log(COB_LOG_INFO, "[LLVM-AST] %s: raw text changed, but LLVM AST is identical -> Cache Hit! (cHash filter)", task->input);
                    return false;
                }
            }
        }
    }

    if (!cob__hash_is_zero(stored->input_hash) &&
        !cob__hash_eq(task->input_hash, stored->input_hash)) {
        task->stale_reason = "input hash changed";
    } else if (!cob__hash_is_zero(stored->cmd_hash) &&
               !cob__hash_eq(task->cmd_hash, stored->cmd_hash)) {
        task->stale_reason = "command changed";
    } else if (!cob__hash_is_zero(stored->dep_hash) &&
               !cob__hash_eq(task->dep_hash, stored->dep_hash)) {
        task->stale_reason = "dependency hash changed";
    } else {
        task->stale_reason = "composite hash changed";
    }
    return true;
}

static void cob__refresh_task_composite(Cob *f, CobTask *task)
{
    if (task->input) {
        if (cob_hash_file(task->input, task->input_hash) != COB_ERR_OK)
            memset(task->input_hash, 0, COB_HASH_BYTES);
    } else {
        uint8_t parts[COB_MAX_DEP_TASKS * COB_HASH_BYTES];
        size_t off = 0;
        for (int i = 0; i < task->dep_task_count; ++i) {
            CobTask *dep = &f->tasks[task->dep_task_ids[i]];
            uint8_t h[COB_HASH_BYTES];
            if (cob_hash_file(dep->output, h) != COB_ERR_OK)
                memset(h, 0, COB_HASH_BYTES);
            memcpy(parts + off, h, COB_HASH_BYTES);
            off += COB_HASH_BYTES;
        }
        if (off > 0)
            cob_hash_string(parts, off, task->input_hash);
        else
            memset(task->input_hash, 0, COB_HASH_BYTES);
    }

    {
        size_t tmark = cob__temp_save();
        const char *cmd = task->is_custom && task->command ? task->command
                          : cob__task_build_command(f, task);
        const char *cmd_for_hash = cmd ? cmd : "";
        cob__hash_command(f, task, cmd_for_hash, task->cmd_hash);
        if (!task->is_custom) {
            snprintf(task->command_buf, sizeof(task->command_buf), "%s", cmd_for_hash);
            task->command = task->command_buf;
        }
        cob__temp_rewind(tmark);
    }
    cob__hash_dep_aggregate(task->deps, task->dep_count, task->dep_hash);
    cob__hash_composite(task->input_hash, task->cmd_hash, task->dep_hash, task->composite_hash);
}

COBDEF void cob_mark_stale(Cob *f)
{
    cob_scan_all_deps(f, NULL);
    for (size_t i = 0; i < f->task_count; ++i)
        f->tasks[i].needs_rebuild = cob_task_needs_rebuild(f, &f->tasks[i]);

    /* Propagate staleness transitively forward through DAG */
    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0; i < f->task_count; ++i) {
            if (f->tasks[i].needs_rebuild) continue;
            for (int d = 0; d < f->tasks[i].dep_task_count; ++d) {
                int p = f->tasks[i].dep_task_ids[d];
                if (p >= 0 && (size_t)p < f->task_count && f->tasks[p].needs_rebuild) {
                    f->tasks[i].needs_rebuild = true;
                    f->tasks[i].stale_reason = "prerequisite task rebuilt";
                    changed = true;
                    break;
                }
            }
        }
    }
}

static int cob__task_index_by_output(Cob *f, const char *output)
{
    for (size_t i = 0; i < f->task_count; ++i)
        if (strcmp(f->tasks[i].output, output) == 0)
            return (int)i;
    return -1;
}

COBDEF int cob_dag_sort(Cob *f)
{
    size_t n = f->task_count;
    if (n > COB_MAX_TASKS) {
        cob_log(COB_LOG_ERROR, "too many tasks (%zu)", n);
        return -1;
    }

    int *in_deg = (int *)calloc(n, sizeof(int));
    int *dep_count = (int *)calloc(n, sizeof(int));
    int *dependents = (int *)calloc(n * COB_MAX_DEP_TASKS, sizeof(int));
    int *queue = (int *)calloc(n > 0 ? n : 1, sizeof(int));
    if (!in_deg || !dep_count || !dependents || !queue) {
        COB_FREE(in_deg);
        COB_FREE(dep_count);
        COB_FREE(dependents);
        COB_FREE(queue);
        cob_log(COB_LOG_ERROR, "out of memory in cob_dag_sort");
        return -1;
    }

    for (size_t i = 0; i < n; ++i) {
        in_deg[i] = f->tasks[i].dep_task_count;
        for (int d = 0; d < f->tasks[i].dep_task_count; ++d) {
            int p = f->tasks[i].dep_task_ids[d];
            if (p < 0 || (size_t)p >= n) {
                cob_log(COB_LOG_ERROR, "task %zu has invalid dependency id %d", i, p);
                COB_FREE(in_deg);
                COB_FREE(dep_count);
                COB_FREE(dependents);
                COB_FREE(queue);
                return -1;
            }
            if (dep_count[p] < COB_MAX_DEP_TASKS)
                dependents[(size_t)p * COB_MAX_DEP_TASKS + (size_t)dep_count[p]++] = (int)i;
        }
    }

    int qhead = 0, qtail = 0;
    for (size_t i = 0; i < n; ++i)
        if (in_deg[i] == 0)
            queue[qtail++] = (int)i;

    int sorted = 0;
    while (qhead < qtail) {
        int u = queue[qhead++];
        f->tasks[u].topo_index = sorted++;
        for (int k = 0; k < dep_count[u]; ++k) {
            int v = dependents[(size_t)u * COB_MAX_DEP_TASKS + (size_t)k];
            if (--in_deg[v] == 0)
                queue[qtail++] = v;
        }
    }

    if ((size_t)sorted != n) {
        cob_log(COB_LOG_ERROR, "DAG cycle detected in task dependencies");
        COB_FREE(in_deg);
        COB_FREE(dep_count);
        COB_FREE(dependents);
        COB_FREE(queue);
        return -1;
    }
    COB_FREE(in_deg);
    COB_FREE(dep_count);
    COB_FREE(dependents);
    COB_FREE(queue);
    return 0;
}

static void cob__explain_task_hashes(Cob *f, CobTask *task)
{
    char old_hex[COB_HASH_HEX_CHARS + 1];
    char new_hex[COB_HASH_HEX_CHARS + 1];
    cob_hash_hex(task->stored_hash, old_hex);
    cob_hash_hex(task->composite_hash, new_hex);

    const char *y = f->cli.no_color ? "" : "\x1b[33m";
    const char *ro = f->cli.no_color ? "" : "\x1b[31m";
    const char *gn = f->cli.no_color ? "" : "\x1b[32m";
    const char *rs = f->cli.no_color ? "" : "\x1b[0m";

    printf("REBUILD %s\n", task->output);
    printf("  %sReason:%s %s\n", y, rs, task->stale_reason ? task->stale_reason : "unknown");
    if (task->input)
        printf("  Input:  %s\n", task->input);
    printf("  Old:    %s%s%s\n", ro, old_hex, rs);
    printf("  New:    %s%s%s\n", gn, new_hex, rs);
}

#define COB_MAX_JOBS 32
#define COB_MAX_ARGV   512
#define COB_JOB_BUF    (256 * 1024)

static volatile sig_atomic_t cob__interrupted;
static pid_t cob__child_pids[COB_MAX_JOBS];
static int cob__child_pids_count;

static void cob__sigint_handler(int sig)
{
    COB_UNUSED(sig);
    cob__interrupted = 1;
    for (int i = 0; i < cob__child_pids_count; ++i)
        if (cob__child_pids[i] > 0)
            kill(cob__child_pids[i], SIGTERM);
}

typedef struct {
    int    task_id;
    pid_t  pid;
    int    pipe_fd;
    char  *buf;
    size_t len;
    size_t cap;
} Cob__RunningJob;

static int cob__detect_jobs(void)
{
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    if (n < 1) n = 1;
    if (n > 32) n = 32;
    return (int)n;
}

static int cob__argv_from_command(const char *cmd, char **argv, int max_argv)
{
    char *copy = cob__temp_strdup(cmd ? cmd : "");
    int n = 0;
    char *p = copy;
    while (*p && n + 1 < max_argv) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;

        char *tok = cob__temp_alloc(strlen(p) + 1);
        char *w = tok;
        bool in_single = false;
        bool in_double = false;

        while (*p) {
            char c = *p;
            if (!in_double && c == '\'') {
                in_single = !in_single;
                p++;
                continue;
            }
            if (!in_single && c == '"') {
                in_double = !in_double;
                p++;
                continue;
            }
            if (c == '\\' && p[1]) {
                if (in_single) {
                    *w++ = c;
                } else {
                    *w++ = p[1];
                    p += 2;
                    continue;
                }
            } else if (!in_single && !in_double && (c == ' ' || c == '\t')) {
                break;
            } else {
                *w++ = c;
            }
            p++;
        }
        *w = '\0';
        argv[n++] = tok;
        while (*p == ' ' || *p == '\t') p++;
    }
    argv[n] = NULL;
    return n;
}

static int cob__task_build_argv(Cob *f, CobTask *task, char **argv, int max_argv)
{
    int n = 0;

    if (task->is_custom && task->command)
        return cob__argv_from_command(task->command, argv, max_argv);

    if (cob__output_is_archive(task->output)) {
        if (f->config && f->config->ar) argv[n++] = (char *)f->config->ar;
        else argv[n++] = (char *)"ar";
        argv[n++] = (char *)"rcs";
        argv[n++] = (char *)task->output;
        for (int d = 0; d < task->dep_task_count && n + 1 < max_argv; ++d) {
            CobTask *dep = &f->tasks[task->dep_task_ids[d]];
            argv[n++] = (char *)dep->output;
        }
        argv[n] = NULL;
        return n;
    }

    argv[n++] = (char *)cob__default_cc(f);

    if (task->input) {
        argv[n++] = (char *)"-c";
        argv[n++] = (char *)"-o";
        argv[n++] = (char *)task->output;
        argv[n++] = (char *)task->input;
    } else {
        argv[n++] = (char *)"-o";
        argv[n++] = (char *)task->output;
        for (int d = 0; d < task->dep_task_count && n + 1 < max_argv; ++d) {
            CobTask *dep = &f->tasks[task->dep_task_ids[d]];
            argv[n++] = (char *)dep->output;
        }
    }

    CobFlags *fl = task->flags;
    if (fl) {
        for (size_t i = 0; i < fl->include_count && n + 1 < max_argv; ++i)
            argv[n++] = cob__temp_sprintf("-I%s", fl->includes[i]);
        for (size_t i = 0; i < fl->cflag_count && n + 1 < max_argv; ++i)
            argv[n++] = (char *)fl->cflags[i];
        for (size_t i = 0; i < fl->define_count && n + 1 < max_argv; ++i)
            argv[n++] = cob__temp_sprintf("-D%s", fl->defines[i]);
        if (!task->input) {
            for (size_t i = 0; i < fl->ldflag_count && n + 1 < max_argv; ++i)
                argv[n++] = (char *)fl->ldflags[i];
        }
    }

    argv[n] = NULL;
    return n;
}

static void cob__log_command(Cob *f, const char *cmd, int exit_code, const char *note)
{
    char path[COB_MAX_PATH];
    snprintf(path, sizeof(path), "%s/build.log", f->build_dir);
    FILE *fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "%s  %s  exit=%d\n", note, cmd, exit_code);
    fclose(fp);
}

static void cob__reset_build_log(Cob *f)
{
    char path[COB_MAX_PATH];
    snprintf(path, sizeof(path), "%s/build.log", f->build_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) return;
    fclose(fp);
}

static void cob__job_buf_append(Cob__RunningJob *job, const char *data, size_t n)
{
    if (job->len + n + 1 > job->cap) {
        job->cap = job->cap ? job->cap * 2 : 4096;
        job->buf = (char *)COB_REALLOC(job->buf, job->cap);
    }
    memcpy(job->buf + job->len, data, n);
    job->len += n;
    job->buf[job->len] = '\0';
}

static void cob__flush_job_output(Cob *f, CobTask *task, Cob__RunningJob *job)
{
    if (job->len > 0) {
        if (f->cli.verbose)
            printf("--- %s ---\n%s\n", task->output, job->buf);
        else
            fwrite(job->buf, 1, job->len, stdout);
    }
    COB_FREE(job->buf);
    job->buf = NULL;
    job->len = job->cap = 0;
}

static bool cob__task_deps_done(CobTask *task, const bool *done)
{
    for (int d = 0; d < task->dep_task_count; ++d) {
        int p = task->dep_task_ids[d];
        if (p >= 0 && !done[p]) return false;
    }
    return true;
}

static void cob__mark_blocked_by_failure(Cob *f, int failed_id, bool *blocked)
{
    for (size_t i = 0; i < f->task_count; ++i) {
        if (blocked[i]) continue;
        for (int d = 0; d < f->tasks[i].dep_task_count; ++d) {
            if (f->tasks[i].dep_task_ids[d] == failed_id) {
                blocked[i] = true;
                cob__mark_blocked_by_failure(f, (int)i, blocked);
                break;
            }
        }
    }
}

static int cob__spawn_task(Cob *f, int task_id, Cob__RunningJob *job)
{
    CobTask *task = &f->tasks[task_id];

    size_t tmark = cob__temp_save();
    char *outdir = cob__dir_of(f, task->output);
    cob_mkdir_p(outdir);
    cob__temp_rewind(tmark);

    int pfd[2];
    if (pipe(pfd) != 0) {
        cob_log(COB_LOG_ERROR, "pipe failed: %s", strerror(errno));
        return -1;
    }

    pid_t pid = -1;
    for (int attempt = 0; attempt < 3; ++attempt) {
        pid = fork();
        if (pid >= 0) break;
        if (errno == EAGAIN || errno == ENOMEM) {
            struct timespec ts = {0, 100000000L};
            nanosleep(&ts, NULL);
            continue;
        }
        break;
    }
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        cob_log(COB_LOG_ERROR, "fork failed: %s", strerror(errno));
        return -1;
    }

    if (pid == 0) {
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        dup2(pfd[1], STDERR_FILENO);
        close(pfd[1]);
        char *argv[COB_MAX_ARGV];
        cob__task_build_argv(f, task, argv, COB_MAX_ARGV);
        execvp(argv[0], argv);
        fprintf(stderr, "[ERROR] execvp %s: %s\n", argv[0], strerror(errno));
        _exit(127);
    }

    close(pfd[1]);
    if (cob__child_pids_count < COB_MAX_JOBS)
        cob__child_pids[cob__child_pids_count++] = pid;
    job->task_id = task_id;
    job->pid = pid;
    job->pipe_fd = pfd[0];
    job->buf = NULL;
    job->len = job->cap = 0;
    cob__log_command(f, task->command, -1, "START");
    return 0;
}

static int cob__execute_all(Cob *f)
{
    cob__interrupted = 0;
    cob__child_pids_count = 0;
    signal(SIGINT, cob__sigint_handler);

    int max_jobs = f->cli.jobs > 0 ? f->cli.jobs : cob__detect_jobs();
    if (max_jobs > COB_MAX_JOBS) max_jobs = COB_MAX_JOBS;
    if (max_jobs < 1) max_jobs = 1;

    bool done[COB_MAX_TASKS];
    bool blocked[COB_MAX_TASKS];
    bool queued[COB_MAX_TASKS];
    memset(done, 0, sizeof(done));
    memset(blocked, 0, sizeof(blocked));
    memset(queued, 0, sizeof(queued));

    for (size_t i = 0; i < f->task_count; ++i)
        if (!f->tasks[i].needs_rebuild)
            done[i] = true;

    Cob__RunningJob jobs[COB_MAX_JOBS];
    memset(jobs, 0, sizeof(jobs));
    int running = 0;
    bool build_failed = false;
    bool any_rebuilt = false;

    for (;;) {
        if (cob__interrupted) build_failed = true;
        if (!build_failed) {
            for (size_t ti = 0; ti < f->task_count && running < max_jobs; ++ti) {
                int best = -1;
                int best_topo = INT_MAX;
                for (size_t i = 0; i < f->task_count; ++i) {
                    if (done[i] || blocked[i] || queued[i] || !f->tasks[i].needs_rebuild) continue;
                    if (!cob__task_deps_done(&f->tasks[i], done)) continue;
                    if (f->tasks[i].topo_index < best_topo) {
                        best_topo = f->tasks[i].topo_index;
                        best = (int)i;
                    }
                }
                if (best < 0) break;

                int slot = -1;
                for (int j = 0; j < COB_MAX_JOBS; ++j) {
                    if (jobs[j].pid == 0) { slot = j; break; }
                }
                if (slot < 0) break;

                if (cob__spawn_task(f, best, &jobs[slot]) != 0) {
                    f->tasks[best].exit_code = 1;
                    f->tasks[best].completed = true;
                    blocked[best] = true;
                    build_failed = true;
                    f->error_count++;
                    cob__mark_blocked_by_failure(f, best, blocked);
                    done[best] = true;
                    continue;
                }
                queued[best] = true;
                running++;
            }
        }

        bool any_running = false;
        for (int j = 0; j < COB_MAX_JOBS; ++j) {
            if (jobs[j].pid == 0) continue;
            any_running = true;

            char chunk[4096];
            ssize_t nr = read(jobs[j].pipe_fd, chunk, sizeof(chunk));
            if (nr > 0)
                cob__job_buf_append(&jobs[j], chunk, (size_t)nr);
            else if (nr == 0)
                close(jobs[j].pipe_fd);

            int status = 0;
            pid_t w = waitpid(jobs[j].pid, &status, WNOHANG);
            if (w == 0) continue;

            running--;
            for (int c = 0; c < cob__child_pids_count; ++c)
                if (cob__child_pids[c] == jobs[j].pid)
                    cob__child_pids[c] = 0;
            jobs[j].pid = 0;
            CobTask *task = &f->tasks[jobs[j].task_id];
            queued[jobs[j].task_id] = false;
            task->completed = true;

            if (w < 0) {
                task->exit_code = 1;
                build_failed = true;
            } else if (WIFEXITED(status)) {
                task->exit_code = WEXITSTATUS(status);
            } else {
                task->exit_code = 1;
                cob_log(COB_LOG_ERROR, "%s: compiler terminated abnormally", task->output);
            }

            for (;;) {
                char chunk[4096];
                ssize_t nr = read(jobs[j].pipe_fd, chunk, sizeof(chunk));
                if (nr > 0)
                    cob__job_buf_append(&jobs[j], chunk, (size_t)nr);
                else
                    break;
            }

            cob__flush_job_output(f, task, &jobs[j]);
            if (jobs[j].pipe_fd >= 0)
                close(jobs[j].pipe_fd);
            jobs[j].pipe_fd = -1;

            cob__log_command(f, task->command, task->exit_code,
                               task->exit_code == 0 ? "DONE" : "FAIL");

            if (task->exit_code == 0) {
                if (!task->input)
                    cob__refresh_task_composite(f, task);
                else if (f->cli.llvm_ast) {
                    /* prime the token baseline only when the filter is on */
                    cob__llvm_semantic_hash(f, task->input, task->flags, task->ast_hash);
                } else {
                    /* no baseline: a stale one could produce a false AST hit later */
                    memset(task->ast_hash, 0, COB_HASH_BYTES);
                }
                cob__trace_update_task(f, task);
                any_rebuilt = true;
            } else {
                f->error_count++;
                build_failed = true;
                blocked[jobs[j].task_id] = true;
                cob__mark_blocked_by_failure(f, jobs[j].task_id, blocked);
            }
            done[jobs[j].task_id] = true;
        }

        size_t finished = 0;
        for (size_t i = 0; i < f->task_count; ++i)
            if (done[i]) finished++;

        if (finished >= f->task_count)
            break;

        if (!any_running && finished < f->task_count) {
            bool pending = false;
            for (size_t i = 0; i < f->task_count; ++i) {
                if (!done[i] && !blocked[i] && f->tasks[i].needs_rebuild) {
                    pending = true;
                    break;
                }
            }
            if (!pending) {
                for (size_t i = 0; i < f->task_count; ++i)
                    if (blocked[i] && !done[i])
                        done[i] = true;
                break;
            }
            if (!build_failed) {
                cob_log(COB_LOG_ERROR, "DAG scheduling deadlock");
                return -1;
            }
            for (size_t i = 0; i < f->task_count; ++i)
                if (blocked[i] && !done[i])
                    done[i] = true;
            break;
        }

        {
            struct timespec ts = {0, 1000000L};
            nanosleep(&ts, NULL);
        }
    }

    if (any_rebuilt)
        cob_trace_save(f);
    return (int)f->error_count;
}

/* Lifecycle */

COBDEF Cob *cob_new(int argc, char **argv)
{
    cob__temp_size = 0;
    Cob *f = (Cob *)calloc(1, sizeof(Cob));
    if (!f) return NULL;
    f->build_dir = ".cob";
    f->source_root = ".";
    f->task_cap = 64;
    f->tasks = (CobTask *)calloc(f->task_cap, sizeof(CobTask));
    f->trace_cap = COB_DA_INIT_CAP;
    f->traces = (CobTraceEntry *)calloc(f->trace_cap, sizeof(*f->traces));
    cob_cli_parse(f, argc, argv);
    cob__self_check_impl(f, argc, argv);
    return f;
}

COBDEF void cob_free(Cob *f)
{
    if (!f) return;
    for (size_t i = 0; i < f->task_count; ++i) {
        CobTask *t = &f->tasks[i];
        COB_FREE((void *)t->input);
        COB_FREE((void *)t->output);
    }
    COB_FREE(f->tasks);
    COB_FREE(f->traces);
    if (f->config) COB_FREE(f->config);
    COB_FREE(f);
}

COBDEF int cob_clean(Cob *f)
{
    char path[COB_MAX_PATH];
    for (size_t i = 0; i < f->task_count; ++i) {
        CobTask *task = &f->tasks[i];
        if (task->output && task->output[0])
            unlink(task->output);
    }
    snprintf(path, sizeof(path), "%s/traces", f->build_dir);
    unlink(path);
    snprintf(path, sizeof(path), "%s/build.log", f->build_dir);
    unlink(path);
    f->trace_count = 0;
    return 0;
}


COBDEF int cob_graph_export_dot(Cob *f, const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return COB_ERR_IO;

    fprintf(fp, "digraph CobDAG {\n");
    fprintf(fp, "    rankdir=LR;\n");
    fprintf(fp, "    bgcolor=\"#090d16\";\n");
    fprintf(fp, "    node [shape=box, style=\"filled,rounded\", fontname=\"Helvetica,Arial,sans-serif\", fontsize=10, penwidth=1.5];\n");
    fprintf(fp, "    edge [color=\"#475569\", arrowhead=vee, arrowsize=0.8, penwidth=1.2];\n\n");

    for (size_t i = 0; i < f->task_count; ++i) {
        CobTask *t = &f->tasks[i];
        const char *fill = "#1e293b";
        const char *color = "#3b82f6";
        const char *fontcolor = "#f8fafc";
        const char *status_str = t->needs_rebuild ? "REBUILD" : (t->is_llvm_hit ? "LLVM_HIT" : "CACHED");

        if (t->is_llvm_hit) {
            color = "#a855f7";
            fill = "#2e1065";
        } else if (t->needs_rebuild) {
            color = "#f59e0b";
            fill = "#451a03";
        } else {
            color = "#10b981";
            fill = "#064e3b";
        }

        fprintf(fp, "    \"task_%zu\" [label=\"%s\\n[%s]\", fillcolor=\"%s\", color=\"%s\", fontcolor=\"%s\"];\n",
                i, t->output, status_str, fill, color, fontcolor);

        if (t->input) {
            fprintf(fp, "    \"in_%zu\" [label=\"%s\", shape=ellipse, fillcolor=\"#0f172a\", color=\"#06b6d4\", fontcolor=\"#67e8f9\"];\n",
                    i, t->input);
            fprintf(fp, "    \"in_%zu\" -> \"task_%zu\" [color=\"#06b6d4\"];\n", i, i);
        }

        for (size_t d = 0; d < t->dep_count; ++d) {
            fprintf(fp, "    \"dep_%zu_%zu\" [label=\"%s\", shape=note, fillcolor=\"#1e1b4b\", color=\"#8b5cf6\", fontcolor=\"#c4b5fd\"];\n",
                    i, d, t->deps[d]);
            fprintf(fp, "    \"dep_%zu_%zu\" -> \"task_%zu\" [style=dashed, color=\"#8b5cf6\"];\n", i, d, i);
        }

        for (int p = 0; p < t->dep_task_count; ++p) {
            fprintf(fp, "    \"task_%d\" -> \"task_%zu\" [color=\"#38bdf8\", penwidth=1.8];\n",
                    t->dep_task_ids[p], i);
        }
    }

    fprintf(fp, "}\n");
    fclose(fp);
    return COB_ERR_OK;
}

COBDEF int cob_graph_export_html(Cob *f, const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return COB_ERR_IO;

    size_t fresh_count = 0, rebuilt_count = 0, llvm_hit_count = 0;
    for (size_t i = 0; i < f->task_count; ++i) {
        if (f->tasks[i].is_llvm_hit) llvm_hit_count++;
        else if (f->tasks[i].needs_rebuild) rebuilt_count++;
        else fresh_count++;
    }

    fprintf(fp, "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n");
    fprintf(fp, "<meta charset=\"UTF-8\">\n<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n");
    fprintf(fp, "<title>COB // E-Graph Build Explorer</title>\n<style>\n");
    fprintf(fp, ":root { --bg: #07090e; --panel: rgba(13, 17, 26, 0.90); --border: #1e2638; --text: #f1f5f9; --text-muted: #94a3b8; --accent: #38bdf8; --green: #10b981; --amber: #f59e0b; --purple: #a855f7; --cyan: #06b6d4; --pink: #ec4899; }\n");
    fprintf(fp, "* { box-sizing: border-box; margin: 0; padding: 0; }\n");
    fprintf(fp, "body { font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Inter', sans-serif; background: var(--bg); color: var(--text); overflow: hidden; height: 100vh; width: 100vw; display: flex; flex-direction: column; }\n");
    fprintf(fp, "header { height: 64px; background: var(--panel); backdrop-filter: blur(16px); border-bottom: 1px solid var(--border); display: flex; align-items: center; justify-content: space-between; padding: 0 24px; z-index: 20; box-shadow: 0 4px 20px rgba(0,0,0,0.4); }\n");
    fprintf(fp, ".brand { display: flex; align-items: center; gap: 12px; font-weight: 800; font-size: 1.1rem; letter-spacing: 0.5px; }\n");
    fprintf(fp, ".brand .logo { width: 32px; height: 32px; background: linear-gradient(135deg, #06b6d4, #8b5cf6); border-radius: 8px; display: flex; align-items: center; justify-content: center; color: #fff; font-size: 16px; font-weight: 900; box-shadow: 0 0 15px rgba(6, 182, 212, 0.5); }\n");
    fprintf(fp, ".stats { display: flex; gap: 12px; align-items: center; }\n");
    fprintf(fp, ".badge { font-size: 0.75rem; padding: 5px 12px; border-radius: 9999px; font-weight: 600; display: flex; align-items: center; gap: 6px; }\n");
    fprintf(fp, ".badge-total { background: #1e293b; color: #94a3b8; border: 1px solid #334155; }\n");
    fprintf(fp, ".badge-fresh { background: rgba(16, 185, 129, 0.15); color: #34d399; border: 1px solid rgba(16, 185, 129, 0.3); }\n");
    fprintf(fp, ".badge-rebuilt { background: rgba(245, 158, 11, 0.15); color: #fbbf24; border: 1px solid rgba(245, 158, 11, 0.3); }\n");
    fprintf(fp, ".badge-llvm { background: rgba(168, 85, 247, 0.15); color: #c084fc; border: 1px solid rgba(168, 85, 247, 0.4); box-shadow: 0 0 10px rgba(168, 85, 247, 0.2); }\n");
    fprintf(fp, ".controls { display: flex; gap: 10px; align-items: center; }\n");
    fprintf(fp, "input, select, button { background: #151d2f; border: 1px solid #27354f; color: var(--text); padding: 8px 14px; border-radius: 8px; font-size: 0.82rem; outline: none; transition: all 0.2s; }\n");
    fprintf(fp, "input:focus, select:focus { border-color: var(--accent); box-shadow: 0 0 10px rgba(56, 189, 248, 0.3); }\n");
    fprintf(fp, "button { cursor: pointer; font-weight: 600; }\n");
    fprintf(fp, "button:hover { background: #202c45; border-color: var(--accent); }\n");
    fprintf(fp, "button.active { background: var(--accent); color: #07090e; border-color: var(--accent); }\n");
    fprintf(fp, "#viewport-container { flex: 1; position: relative; overflow: hidden; }\n");
    fprintf(fp, "canvas#graphCanvas { width: 100%%; height: 100%%; display: block; cursor: grab; }\n");
    fprintf(fp, "canvas#graphCanvas:active { cursor: grabbing; }\n");
    fprintf(fp, ".hud-panel { position: absolute; top: 16px; left: 16px; background: var(--panel); backdrop-filter: blur(12px); border: 1px solid var(--border); border-radius: 10px; padding: 8px 14px; display: flex; gap: 8px; align-items: center; z-index: 10; box-shadow: 0 10px 30px rgba(0,0,0,0.5); }\n");
    fprintf(fp, ".hud-label { font-size: 0.72rem; text-transform: uppercase; color: var(--text-muted); letter-spacing: 0.5px; font-weight: 700; }\n");
    fprintf(fp, "#inspector { position: absolute; top: 16px; right: 16px; width: 400px; max-height: calc(100%% - 32px); background: rgba(13, 17, 26, 0.96); backdrop-filter: blur(20px); border: 1px solid var(--border); border-radius: 14px; padding: 24px; overflow-y: auto; box-shadow: 0 25px 50px rgba(0,0,0,0.7); transform: translateX(440px); transition: transform 0.3s cubic-bezier(0.16, 1, 0.3, 1); z-index: 30; }\n");
    fprintf(fp, "#inspector.open { transform: translateX(0); }\n");
    fprintf(fp, "#inspector .close-btn { position: absolute; top: 16px; right: 16px; background: none; border: none; color: var(--text-muted); cursor: pointer; font-size: 22px; }\n");
    fprintf(fp, "#inspector .close-btn:hover { color: #fff; }\n");
    fprintf(fp, "#insp-title { font-size: 1.1rem; word-break: break-all; margin-bottom: 4px; font-weight: 700; }\n");
    fprintf(fp, ".prop-group { margin-top: 14px; border-top: 1px solid #1e2638; padding-top: 10px; }\n");
    fprintf(fp, ".prop-label { font-size: 0.72rem; text-transform: uppercase; letter-spacing: 0.5px; color: var(--text-muted); margin-bottom: 4px; }\n");
    fprintf(fp, ".prop-val { font-size: 0.82rem; font-family: monospace; background: #080c14; padding: 8px 10px; border-radius: 6px; word-break: break-all; border: 1px solid #1a2233; }\n");
    fprintf(fp, "#legend { position: absolute; bottom: 16px; left: 16px; background: var(--panel); backdrop-filter: blur(12px); border: 1px solid var(--border); border-radius: 10px; padding: 12px 18px; font-size: 0.75rem; display: flex; flex-wrap: wrap; gap: 16px; z-index: 10; box-shadow: 0 10px 30px rgba(0,0,0,0.5); }\n");
    fprintf(fp, ".legend-item { display: flex; align-items: center; gap: 8px; }\n");
    fprintf(fp, ".dot { width: 12px; height: 12px; border-radius: 50%%; }\n");
    fprintf(fp, "#tooltip { position: absolute; pointer-events: none; background: rgba(15, 23, 42, 0.95); backdrop-filter: blur(8px); border: 1px solid var(--accent); padding: 8px 12px; border-radius: 6px; font-size: 0.75rem; color: #fff; display: none; z-index: 50; box-shadow: 0 8px 24px rgba(0,0,0,0.5); }\n");
    fprintf(fp, "</style>\n</head>\n<body>\n");

    fprintf(fp, "<header>\n");
    fprintf(fp, "  <div class=\"brand\"><div class=\"logo\">E</div><span>COB // EXPLORATIONAL E-GRAPH</span></div>\n");
    fprintf(fp, "  <div class=\"stats\">\n");
    fprintf(fp, "    <span class=\"badge badge-total\">Total Tasks: %zu</span>\n", f->task_count);
    fprintf(fp, "    <span class=\"badge badge-fresh\">Up-to-date: %zu</span>\n", fresh_count);
    fprintf(fp, "    <span class=\"badge badge-rebuilt\">Rebuilt: %zu</span>\n", rebuilt_count);
    fprintf(fp, "    <span class=\"badge badge-llvm\">LLVM Hits: %zu</span>\n", llvm_hit_count);
    fprintf(fp, "  </div>\n");
    fprintf(fp, "  <div class=\"controls\">\n");
    fprintf(fp, "    <input type=\"text\" id=\"searchBox\" placeholder=\"Search node / module...\" oninput=\"onSearch()\">\n");
    fprintf(fp, "    <select id=\"statusFilter\" onchange=\"onFilterChange()\">\n");
    fprintf(fp, "      <option value=\"all\">All States</option>\n");
    fprintf(fp, "      <option value=\"fresh\">Up-to-date</option>\n");
    fprintf(fp, "      <option value=\"rebuilt\">Rebuilt</option>\n");
    fprintf(fp, "      <option value=\"llvm\">LLVM Hits</option>\n");
    fprintf(fp, "    </select>\n");
    fprintf(fp, "    <div style=\"display:flex;align-items:center;background:#151d2f;border:1px solid #27354f;border-radius:8px;padding:2px 6px;gap:6px;\">\n");
    fprintf(fp, "      <span style=\"font-size:0.75rem;color:var(--text-muted);font-weight:700;\">SPACING:</span>\n");
    fprintf(fp, "      <button onclick=\"adjustSpacing(-0.2)\" style=\"padding:4px 8px;font-weight:900;\">&minus;</button>\n");
    fprintf(fp, "      <span id=\"spacingBadge\" style=\"font-size:0.8rem;font-weight:800;color:var(--accent);min-width:32px;text-align:center;\">1.2x</span>\n");
    fprintf(fp, "      <button onclick=\"adjustSpacing(0.2)\" style=\"padding:4px 8px;font-weight:900;\">+</button>\n");
    fprintf(fp, "    </div>\n");
    fprintf(fp, "    <button onclick=\"fitGraph()\">Fit Graph</button>\n");
    fprintf(fp, "    <button id=\"physicsBtn\" class=\"active\" onclick=\"togglePhysics()\">Physics: ON</button>\n");
    fprintf(fp, "  </div>\n");
    fprintf(fp, "</header>\n");

    fprintf(fp, "<div id=\"viewport-container\">\n");
    fprintf(fp, "  <div class=\"hud-panel\">\n");
    fprintf(fp, "    <span class=\"hud-label\">Layout:</span>\n");
    fprintf(fp, "    <button id=\"btn-pipeline\" class=\"active\" onclick=\"setLayout('pipeline')\">Pipeline DAG</button>\n");
    fprintf(fp, "    <button id=\"btn-clusters\" onclick=\"setLayout('clusters')\">Subsystems</button>\n");
    fprintf(fp, "    <button id=\"btn-egraph\" onclick=\"setLayout('egraph')\">E-Graph (Organic)</button>\n");
    fprintf(fp, "  </div>\n");
    fprintf(fp, "  <canvas id=\"graphCanvas\"></canvas>\n");
    fprintf(fp, "  <div id=\"tooltip\"></div>\n");
    fprintf(fp, "  <div id=\"inspector\">\n");
    fprintf(fp, "    <button class=\"close-btn\" onclick=\"closeInspector()\">&times;</button>\n");
    fprintf(fp, "    <div id=\"insp-title\">Node Inspector</div>\n");
    fprintf(fp, "    <div id=\"insp-module\" style=\"color:var(--accent);font-size:0.85rem;margin-bottom:8px;\">module</div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">Execution Status</div><div id=\"insp-status\"></div></div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">Composite Hash (SHA-256)</div><div class=\"prop-val\" id=\"insp-comp-hash\">-</div></div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">LLVM AST Token Hash</div><div class=\"prop-val\" id=\"insp-ast-hash\">-</div></div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">Input Source Hash</div><div class=\"prop-val\" id=\"insp-input-hash\">-</div></div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">Exact Shell Command</div><div class=\"prop-val\" id=\"insp-cmd\">-</div></div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">Prerequisite Tasks (Inputs)</div><div class=\"prop-val\" id=\"insp-deps\">-</div></div>\n");
    fprintf(fp, "    <div class=\"prop-group\"><div class=\"prop-label\">Downstream Targets (Dependents)</div><div class=\"prop-val\" id=\"insp-dependents\">-</div></div>\n");
    fprintf(fp, "  </div>\n");

    fprintf(fp, "  <div id=\"legend\">\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#06b6d4;\"></span> Core Engine</div>\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#10b981;\"></span> Data Structures</div>\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#f59e0b;\"></span> Cryptography</div>\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#a855f7;\"></span> Compiler / AST</div>\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#ec4899;\"></span> Virtual Machine</div>\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#3b82f6;\"></span> Binary Targets</div>\n");
    fprintf(fp, "    <div class=\"legend-item\"><span class=\"dot\" style=\"background:#c084fc;\"></span> LLVM AST Hit</div>\n");
    fprintf(fp, "  </div>\n");
    fprintf(fp, "</div>\n");

    /* JSON Data generation */
    fprintf(fp, "<script>\n");
    fprintf(fp, "const buildGraphData = {\n  tasks: [\n");
    for (size_t i = 0; i < f->task_count; ++i) {
        CobTask *t = &f->tasks[i];
        char comp_hex[COB_HASH_HEX_CHARS + 1];
        char in_hex[COB_HASH_HEX_CHARS + 1];
        char ast_hex[COB_HASH_HEX_CHARS + 1];
        cob_hash_hex(t->composite_hash, comp_hex);
        cob_hash_hex(t->input_hash, in_hex);
        cob_hash_hex(t->ast_hash, ast_hex);

        fprintf(fp, "    {\n");
        fprintf(fp, "      id: %zu,\n", i);
        fprintf(fp, "      output: \"%s\",\n", t->output ? t->output : "");
        fprintf(fp, "      input: \"%s\",\n", t->input ? t->input : "");
        fprintf(fp, "      command: \"%s\",\n", t->command ? cob_shell_quote(f, t->command) : "");
        fprintf(fp, "      needsRebuild: %s,\n", t->needs_rebuild ? "true" : "false");
        fprintf(fp, "      isLlvmHit: %s,\n", t->is_llvm_hit ? "true" : "false");
        fprintf(fp, "      staleReason: \"%s\",\n", t->stale_reason ? t->stale_reason : "Up-to-date");
        fprintf(fp, "      compHash: \"%s\",\n", comp_hex);
        fprintf(fp, "      inputHash: \"%s\",\n", in_hex);
        fprintf(fp, "      astHash: \"%s\",\n", ast_hex);
        fprintf(fp, "      depTasks: [");
        for (int p = 0; p < t->dep_task_count; ++p)
            fprintf(fp, "%d%s", t->dep_task_ids[p], p + 1 < t->dep_task_count ? "," : "");
        fprintf(fp, "],\n");
        fprintf(fp, "      deps: [");
        for (size_t d = 0; d < t->dep_count; ++d)
            fprintf(fp, "\"%s\"%s", t->deps[d], d + 1 < t->dep_count ? "," : "");
        fprintf(fp, "]\n");
        fprintf(fp, "    }%s\n", i + 1 < f->task_count ? "," : "");
    }
    fprintf(fp, "  ]\n};\n");

    /* Card-Based Rectangle JS Engine */
    fputs("function getModuleCategory(path) {\n"
"  if (!path) return 'other';\n"
"  const p = path.toLowerCase();\n"
"  if (p.includes('core')) return 'core';\n"
"  if (p.includes('ds') || p.includes('vector') || p.includes('hashmap') || p.includes('bitset')) return 'ds';\n"
"  if (p.includes('crypto') || p.includes('sha') || p.includes('blake') || p.includes('crc')) return 'crypto';\n"
"  if (p.includes('compiler') || p.includes('lexer') || p.includes('parser') || p.includes('ast') || p.includes('ir')) return 'compiler';\n"
"  if (p.includes('vm') || p.includes('bytecode') || p.includes('stack') || p.includes('interpreter')) return 'vm';\n"
"  if (p.includes('app') || p.includes('cli') || p.includes('bench') || p.includes('test')) return 'apps';\n"
"  return 'core';\n"
"}\n"
"const ModuleColors = {\n"
"  'core': '#06b6d4', 'ds': '#10b981', 'crypto': '#f59e0b',\n"
"  'compiler': '#a855f7', 'vm': '#ec4899', 'apps': '#3b82f6', 'other': '#64748b'\n"
"};\n"
"const CARD_W = 160; const CARD_H = 50; const CARD_R = 10;\n"
"const nodes = []; const nodeMap = new Map(); const edges = [];\n"
"function getPipelineStage(t) {\n"
"  const isTarget = !t.input || t.output.startsWith('build/');\n"
"  if (isTarget) return 4;\n"
"  const p = (t.input || t.output).toLowerCase();\n"
"  if (p.includes('main') || p.includes('test_suite.c') || p.includes('benchmark_main')) return 3;\n"
"  if (p.includes('vm') || p.includes('typecheck') || p.includes('bytecode') || p.includes('interpreter') || p.includes('gc') || p.includes('opt_pass') || p.includes('ir_gen')) return 2;\n"
"  if (p.includes('ds') || p.includes('ast') || p.includes('lexer') || p.includes('parser') || p.includes('blake3') || p.includes('crypto')) return 1;\n"
"  return 0;\n"
"}\n"
"buildGraphData.tasks.forEach((t, i) => {\n"
"  const mod = getModuleCategory(t.input || t.output);\n"
"  const isTarget = !t.input || t.output.startsWith('build/');\n"
"  const stage = getPipelineStage(t);\n"
"  const n = {\n"
"    id: t.id, task: t, label: t.output.split('/').pop(), fullPath: t.output, inputPath: t.input,\n"
"    module: mod, color: ModuleColors[mod] || '#38bdf8', isTarget: isTarget,\n"
"    isLlvmHit: t.isLlvmHit, needsRebuild: t.needsRebuild, stage: stage,\n"
"    x: 0, y: 0, vx: 0, vy: 0, targetX: 0, targetY: 0, fx: null, fy: null,\n"
"    dependents: [], inDegree: 0, outDegree: 0\n"
"  };\n"
"  nodes.push(n); nodeMap.set(t.id, n);\n"
"});\n"
"buildGraphData.tasks.forEach(t => {\n", fp);
    fputs("  const targetNode = nodeMap.get(t.id);\n"
"  t.depTasks.forEach(pid => {\n"
"    const sourceNode = nodeMap.get(pid);\n"
"    if (sourceNode && targetNode) {\n"
"      edges.push({ source: sourceNode, target: targetNode, isLlvm: targetNode.isLlvmHit });\n"
"      sourceNode.dependents.push(targetNode);\n"
"      sourceNode.outDegree++; targetNode.inDegree++;\n"
"    }\n"
"  });\n"
"});\n"
"const canvas = document.getElementById('graphCanvas');\n"
"const ctx = canvas.getContext('2d');\n"
"const tooltip = document.getElementById('tooltip');\n"
"let width, height; let zoom = 1, panX = 0, panY = 0;\n"
"let isDragging = false, dragNode = null; let lastMouseX = 0, lastMouseY = 0;\n"
"let hoveredNode = null, selectedNode = null; let physicsActive = true;\n"
"let currentLayout = 'pipeline'; let searchQuery = '', statusFilterVal = 'all';\n"
"let nodeSpacingMultiplier = 1.2;\n"
"const particles = [];\n"
"for (let i = 0; i < 40; ++i) {\n"
"  particles.push({\n"
"    edgeIdx: Math.floor(Math.random() * (edges.length || 1)),\n"
"    t: Math.random(), speed: 0.003 + Math.random() * 0.005\n"
"  });\n"
"}\n"
"function resize() {\n"
"  width = canvas.parentElement.clientWidth; height = canvas.parentElement.clientHeight;\n"
"  const dpr = window.devicePixelRatio || 1;\n"
"  canvas.width = width * dpr; canvas.height = height * dpr;\n"
"  ctx.scale(dpr, dpr);\n"
"}\n"
"window.addEventListener('resize', resize);\n"
"resize();\n"
"function calculateLayoutTargets() {\n"
"  const sp = nodeSpacingMultiplier;\n"
"  if (currentLayout === 'pipeline') {\n"
"    const stageGroups = [[], [], [], [], []];\n"
"    nodes.forEach(n => stageGroups[n.stage].push(n));\n"
"    stageGroups.forEach(grp => {\n"
"      grp.sort((a, b) => a.module.localeCompare(b.module) || a.label.localeCompare(b.label));\n", fp);
    fputs("      const colX = (grp[0] ? grp[0].stage - 2 : 0) * (CARD_W + 140) * sp;\n"
"      const count = grp.length; const rowGap = (CARD_H + 34) * sp;\n"
"      grp.forEach((n, idx) => {\n"
"        n.targetX = colX; n.targetY = (idx - (count - 1) / 2) * rowGap;\n"
"      });\n"
"    });\n"
"  } else if (currentLayout === 'clusters') {\n"
"    const clusterCenters = {\n"
"      'core':     { x: -550 * sp, y: -260 * sp },\n"
"      'ds':       { x: -550 * sp, y: 260 * sp },\n"
"      'crypto':   { x: 0,         y: -380 * sp },\n"
"      'compiler': { x: 100 * sp,  y: -120 * sp },\n"
"      'vm':       { x: 100 * sp,  y: 320 * sp },\n"
"      'apps':     { x: 700 * sp,  y: 0 }\n"
"    };\n"
"    const modGroups = {};\n"
"    nodes.forEach(n => {\n"
"      if (!modGroups[n.module]) modGroups[n.module] = [];\n"
"      modGroups[n.module].push(n);\n"
"    });\n"
"    Object.keys(modGroups).forEach(mod => {\n"
"      const grp = modGroups[mod]; const center = clusterCenters[mod] || { x: 0, y: 0 };\n"
"      const count = grp.length;\n"
"      if (count === 1) {\n"
"        grp[0].targetX = center.x; grp[0].targetY = center.y;\n"
"      } else {\n"
"        const radius = Math.max(120, count * 28) * sp;\n"
"        grp.forEach((n, idx) => {\n"
"          const angle = (idx / count) * Math.PI * 2;\n"
"          n.targetX = center.x + Math.cos(angle) * radius;\n"
"          n.targetY = center.y + Math.sin(angle) * radius;\n"
"        });\n"
"      }\n"
"    });\n"
"  } else {\n"
"    const stageR = [260 * sp, 420 * sp, 580 * sp, 740 * sp, 900 * sp];\n"
"    const stageGroups = [[], [], [], [], []];\n"
"    nodes.forEach(n => stageGroups[n.stage].push(n));\n"
"    stageGroups.forEach((grp, sIdx) => {\n"
"      const count = grp.length; const r = stageR[sIdx];\n", fp);
    fputs("      grp.forEach((n, idx) => {\n"
"        const angle = (idx / count) * Math.PI * 2 - Math.PI / 2;\n"
"        n.targetX = Math.cos(angle) * r; n.targetY = Math.sin(angle) * r;\n"
"      });\n"
"    });\n"
"  }\n"
"}\n"
"calculateLayoutTargets();\n"
"nodes.forEach(n => { n.x = n.targetX; n.y = n.targetY; n.vx = 0; n.vy = 0; });\n"
"const SIM = { repulsion: 45000, springLength: 260, springK: 0.008, damping: 0.82 };\n"
"function updatePhysics() {\n"
"  if (!physicsActive) return;\n"
"  const sp = nodeSpacingMultiplier;\n"
"  if (currentLayout === 'pipeline') {\n"
"    nodes.forEach(n => {\n"
"      if (!n.fx) { n.vx += (n.targetX - n.x) * 0.12; n.vy += (n.targetY - n.y) * 0.12; }\n"
"    });\n"
"  } else if (currentLayout === 'clusters') {\n"
"    nodes.forEach(n => {\n"
"      if (!n.fx) { n.vx += (n.targetX - n.x) * 0.08; n.vy += (n.targetY - n.y) * 0.08; }\n"
"    });\n"
"  } else {\n"
"    const rep = SIM.repulsion * sp;\n"
"    for (let i = 0; i < nodes.length; ++i) {\n"
"      const n1 = nodes[i];\n"
"      for (let j = i + 1; j < nodes.length; ++j) {\n"
"        const n2 = nodes[j]; const dx = n2.x - n1.x; const dy = n2.y - n1.y;\n"
"        const distSq = dx * dx + dy * dy || 1; const dist = Math.sqrt(distSq);\n"
"        if (dist < 1200 * sp) {\n"
"          const force = Math.min(18, rep / (distSq + 3600));\n"
"          const fx = (dx / dist) * force; const fy = (dy / dist) * force;\n"
"          if (!n1.fx) { n1.vx -= fx; n1.vy -= fy; }\n"
"          if (!n2.fx) { n2.vx += fx; n2.vy += fy; }\n"
"        }\n"
"      }\n"
"    }\n"
"    edges.forEach(e => {\n"
"      const dx = e.target.x - e.source.x; const dy = e.target.y - e.source.y;\n"
"      const dist = Math.sqrt(dx * dx + dy * dy) || 1;\n"
"      const targetLen = SIM.springLength * sp;\n", fp);
    fputs("      const deg = Math.max(1, Math.min(e.source.outDegree, e.target.inDegree));\n"
"      const effK = SIM.springK / Math.sqrt(deg);\n"
"      const force = Math.max(-10, Math.min(10, (dist - targetLen) * effK));\n"
"      const fx = (dx / dist) * force; const fy = (dy / dist) * force;\n"
"      if (!e.source.fx) { e.source.vx += fx; e.source.vy += fy; }\n"
"      if (!e.target.fx) { e.target.vx -= fx; e.target.vy -= fy; }\n"
"    });\n"
"    nodes.forEach(n => {\n"
"      if (!n.fx) { n.vx += (n.targetX - n.x) * 0.015; n.vy += (n.targetY - n.y) * 0.015; }\n"
"    });\n"
"  }\n"
"  nodes.forEach(n => {\n"
"    if (n.fx !== null) { n.x = n.fx; n.y = n.fy; n.vx = 0; n.vy = 0; }\n"
"    else { n.vx *= SIM.damping; n.vy *= SIM.damping; n.x += n.vx; n.y += n.vy; }\n"
"  });\n"
"  /* HARD NON-OVERLAP & MINIMUM SPACING SOLVER PASS */\n"
"  const minDX = (CARD_W + 28) * sp;\n"
"  const minDY = (CARD_H + 20) * sp;\n"
"  for (let iter = 0; iter < 6; ++iter) {\n"
"    for (let i = 0; i < nodes.length; ++i) {\n"
"      const n1 = nodes[i];\n"
"      for (let j = i + 1; j < nodes.length; ++j) {\n"
"        const n2 = nodes[j]; const dx = n2.x - n1.x; const dy = n2.y - n1.y;\n"
"        const absX = Math.abs(dx); const absY = Math.abs(dy);\n"
"        if (absX < minDX && absY < minDY) {\n"
"          const overlapX = minDX - absX; const overlapY = minDY - absY;\n"
"          const signX = dx >= 0 ? 1 : -1; const signY = dy >= 0 ? 1 : -1;\n"
"          let pushX = 0, pushY = 0;\n"
"          if (overlapX / minDX < overlapY / minDY) {\n"
"            pushX = signX * overlapX * 0.52;\n"
"          } else {\n"
"            pushY = signY * overlapY * 0.52;\n"
"          }\n"
"          if (!n1.fx && !n2.fx) {\n"
"            n1.x -= pushX; n1.y -= pushY; n2.x += pushX; n2.y += pushY;\n"
"          } else if (!n1.fx) {\n"
"            n1.x -= pushX * 2; n1.y -= pushY * 2;\n"
"          } else if (!n2.fx) {\n"
"            n2.x += pushX * 2; n2.y += pushY * 2;\n"
"          }\n", fp);
    fputs("          const relVx = (n2.vx - n1.vx) * signX; const relVy = (n2.vy - n1.vy) * signY;\n"
"          if (pushX !== 0 && relVx < 0) { n1.vx *= 0.4; n2.vx *= 0.4; }\n"
"          if (pushY !== 0 && relVy < 0) { n1.vy *= 0.4; n2.vy *= 0.4; }\n"
"        }\n"
"      }\n"
"    }\n"
"  }\n"
"}\n"
"function adjustSpacing(delta) {\n"
"  nodeSpacingMultiplier = Math.max(0.7, Math.min(3.0, Math.round((nodeSpacingMultiplier + delta) * 10) / 10));\n"
"  const badge = document.getElementById('spacingBadge');\n"
"  if (badge) badge.innerText = nodeSpacingMultiplier.toFixed(1) + 'x';\n"
"  calculateLayoutTargets();\n"
"  nodes.forEach(n => { n.vx += (Math.random() - 0.5) * 4; n.vy += (Math.random() - 0.5) * 4; });\n"
"  physicsActive = true;\n"
"  document.getElementById('physicsBtn').innerText = 'Physics: ON';\n"
"  document.getElementById('physicsBtn').classList.add('active');\n"
"  setTimeout(fitGraph, 300);\n"
"}\n"
"function drawRoundRect(c, x, y, w, h, r) {\n"
"  c.beginPath();\n"
"  c.moveTo(x + r, y);\n"
"  c.lineTo(x + w - r, y);\n"
"  c.quadraticCurveTo(x + w, y, x + w, y + r);\n"
"  c.lineTo(x + w, y + h - r);\n"
"  c.quadraticCurveTo(x + w, y + h, x + w - r, y + h);\n"
"  c.lineTo(x + r, y + h);\n"
"  c.quadraticCurveTo(x, y + h, x, y + h - r);\n"
"  c.lineTo(x, y + r);\n"
"  c.quadraticCurveTo(x, y, x + r, y);\n"
"  c.closePath();\n"
"}\n"
"function render() {\n"
"  updatePhysics();\n"
"  ctx.clearRect(0, 0, width, height);\n"
"  ctx.save();\n"
"  ctx.translate(width / 2 + panX, height / 2 + panY);\n"
"  ctx.scale(zoom, zoom);\n"
"  drawBackgroundGrid();\n"
"  const activeNode = selectedNode || hoveredNode;\n", fp);
    fputs("  edges.forEach((e) => {\n"
"    const isConn = activeNode && (e.source === activeNode || e.target === activeNode);\n"
"    const dimmed = activeNode && !isConn;\n"
"    const sx = e.source.x + (e.source.x < e.target.x ? CARD_W / 2 : (e.source.x > e.target.x ? -CARD_W / 2 : 0));\n"
"    const sy = e.source.y;\n"
"    const tx = e.target.x + (e.source.x < e.target.x ? -CARD_W / 2 : (e.source.x > e.target.x ? CARD_W / 2 : 0));\n"
"    const ty = e.target.y;\n"
"    ctx.beginPath();\n"
"    ctx.moveTo(sx, sy);\n"
"    const midX = (sx + tx) / 2; const midY = (sy + ty) / 2;\n"
"    ctx.quadraticCurveTo(midX, midY, tx, ty);\n"
"    if (isConn) {\n"
"      ctx.strokeStyle = '#38bdf8'; ctx.lineWidth = 2.8; ctx.shadowBlur = 10; ctx.shadowColor = '#38bdf8';\n"
"    } else if (e.isLlvm) {\n"
"      ctx.strokeStyle = dimmed ? 'rgba(168, 85, 247, 0.15)' : 'rgba(168, 85, 247, 0.65)';\n"
"      ctx.lineWidth = 2; ctx.setLineDash([5, 4]);\n"
"    } else {\n"
"      ctx.strokeStyle = dimmed ? 'rgba(30, 41, 59, 0.35)' : 'rgba(71, 85, 105, 0.45)';\n"
"      ctx.lineWidth = 1.5; ctx.setLineDash([]);\n"
"    }\n"
"    ctx.stroke(); ctx.setLineDash([]); ctx.shadowBlur = 0;\n"
"  });\n"
"  particles.forEach(p => {\n"
"    if (!edges.length) return;\n"
"    const e = edges[p.edgeIdx % edges.length];\n"
"    p.t = (p.t + p.speed) % 1;\n"
"    const sx = e.source.x + (e.source.x < e.target.x ? CARD_W / 2 : -CARD_W / 2);\n"
"    const tx = e.target.x + (e.source.x < e.target.x ? -CARD_W / 2 : CARD_W / 2);\n"
"    const px = sx + (tx - sx) * p.t; const py = e.source.y + (e.target.y - e.source.y) * p.t;\n"
"    ctx.beginPath(); ctx.arc(px, py, 2.2, 0, Math.PI * 2);\n"
"    ctx.fillStyle = e.isLlvm ? '#c084fc' : '#38bdf8'; ctx.shadowBlur = 6; ctx.shadowColor = ctx.fillStyle;\n"
"    ctx.fill(); ctx.shadowBlur = 0;\n"
"  });\n"
"  nodes.forEach(n => {\n"
"    const isHovered = n === hoveredNode; const isSelected = n === selectedNode;\n"
"    const isNeighbor = activeNode && (activeNode.dependents.includes(n) || edges.some(e => e.target === activeNode && e.source === n));\n"
"    const isMatch = matchesFilter(n);\n"
"    const dimmed = (activeNode && n !== activeNode && !isNeighbor) || !isMatch;\n"
"    ctx.save(); ctx.translate(n.x, n.y); ctx.globalAlpha = dimmed ? 0.22 : 1.0;\n"
"    const x = -CARD_W / 2; const y = -CARD_H / 2; const w = CARD_W; const h = CARD_H;\n", fp);
    fputs("    if (isSelected || isHovered) {\n"
"      ctx.shadowBlur = 18; ctx.shadowColor = isSelected ? '#38bdf8' : n.color;\n"
"    } else if (n.isLlvmHit) {\n"
"      ctx.shadowBlur = 12; ctx.shadowColor = 'rgba(168, 85, 247, 0.4)';\n"
"    }\n"
"    drawRoundRect(ctx, x, y, w, h, CARD_R);\n"
"    ctx.fillStyle = n.isTarget ? '#0a101d' : '#0d1527'; ctx.fill();\n"
"    ctx.lineWidth = (isSelected || isHovered) ? 2.5 : (n.isTarget ? 2 : 1.2);\n"
"    if (isSelected) ctx.strokeStyle = '#38bdf8';\n"
"    else if (isHovered) ctx.strokeStyle = n.color;\n"
"    else if (n.isLlvmHit) ctx.strokeStyle = '#a855f7';\n"
"    else ctx.strokeStyle = n.isTarget ? n.color : '#25334d';\n"
"    ctx.stroke(); ctx.shadowBlur = 0;\n"
"    let statusColor = '#10b981';\n"
"    if (n.isLlvmHit) statusColor = '#c084fc';\n"
"    else if (n.needsRebuild) statusColor = '#f59e0b';\n"
"    ctx.beginPath(); ctx.arc(x + 16, y + h / 2, 5.5, 0, Math.PI * 2);\n"
"    ctx.fillStyle = statusColor; ctx.shadowBlur = 8; ctx.shadowColor = statusColor; ctx.fill(); ctx.shadowBlur = 0;\n"
"    ctx.fillStyle = '#f8fafc'; ctx.font = 'bold 12px -apple-system, BlinkMacSystemFont, \"Segoe UI\", Roboto, sans-serif';\n"
"    ctx.textAlign = 'left'; ctx.textBaseline = 'middle';\n"
"    let displayLabel = n.label;\n"
"    if (displayLabel.length > 15) displayLabel = displayLabel.slice(0, 14) + '…';\n"
"    ctx.fillText(displayLabel, x + 28, y + 17);\n"
"    ctx.fillStyle = n.color; ctx.font = '700 9px monospace';\n"
"    const tagText = `${n.module.toUpperCase()} • ${n.isTarget ? 'BIN' : (n.isLlvmHit ? 'LLVM' : 'OBJ')}`;\n"
"    ctx.fillText(tagText, x + 28, y + 34);\n"
"    ctx.restore();\n"
"  });\n"
"  ctx.restore();\n"
"  requestAnimationFrame(render);\n"
"}\n"
"function drawBackgroundGrid() {\n"
"  const gridSize = 80; const extent = 2800;\n"
"  ctx.strokeStyle = 'rgba(30, 41, 59, 0.22)'; ctx.lineWidth = 1; ctx.beginPath();\n"
"  for (let x = -extent; x <= extent; x += gridSize) { ctx.moveTo(x, -extent); ctx.lineTo(x, extent); }\n"
"  for (let y = -extent; y <= extent; y += gridSize) { ctx.moveTo(-extent, y); ctx.lineTo(extent, y); }\n"
"  ctx.stroke();\n"
"}\n"
"function matchesFilter(n) {\n"
"  if (searchQuery) {\n", fp);
    fputs("    const q = searchQuery.toLowerCase();\n"
"    const match = n.label.toLowerCase().includes(q) || n.module.toLowerCase().includes(q) || (n.fullPath && n.fullPath.toLowerCase().includes(q));\n"
"    if (!match) return false;\n"
"  }\n"
"  if (statusFilterVal === 'fresh') return !n.needsRebuild && !n.isLlvmHit;\n"
"  if (statusFilterVal === 'rebuilt') return n.needsRebuild;\n"
"  if (statusFilterVal === 'llvm') return n.isLlvmHit;\n"
"  return true;\n"
"}\n"
"function getCanvasCoords(e) {\n"
"  const rect = canvas.getBoundingClientRect();\n"
"  const mouseX = e.clientX - rect.left; const mouseY = e.clientY - rect.top;\n"
"  const x = (mouseX - width / 2 - panX) / zoom; const y = (mouseY - height / 2 - panY) / zoom;\n"
"  return { x, y, mouseX, mouseY };\n"
"}\n"
"function findNodeAt(x, y) {\n"
"  const hw = CARD_W / 2 + 4; const hh = CARD_H / 2 + 4;\n"
"  for (let i = nodes.length - 1; i >= 0; --i) {\n"
"    const n = nodes[i];\n"
"    if (x >= n.x - hw && x <= n.x + hw && y >= n.y - hh && y <= n.y + hh) return n;\n"
"  }\n"
"  return null;\n"
"}\n"
"canvas.addEventListener('mousedown', (e) => {\n"
"  const { x, y, mouseX, mouseY } = getCanvasCoords(e);\n"
"  const n = findNodeAt(x, y);\n"
"  if (n) {\n"
"    dragNode = n; n.fx = n.x; n.fy = n.y; selectedNode = n; openInspector(n);\n"
"  } else {\n"
"    isDragging = true; lastMouseX = mouseX; lastMouseY = mouseY;\n"
"  }\n"
"});\n"
"window.addEventListener('mousemove', (e) => {\n"
"  const { x, y, mouseX, mouseY } = getCanvasCoords(e);\n"
"  if (dragNode) { dragNode.fx = x; dragNode.fy = y; }\n"
"  else if (isDragging) { panX += mouseX - lastMouseX; panY += mouseY - lastMouseY; lastMouseX = mouseX; lastMouseY = mouseY; }\n"
"  else {\n"
"    hoveredNode = findNodeAt(x, y);\n"
"    if (hoveredNode) {\n"
"      tooltip.style.display = 'block'; tooltip.style.left = (e.clientX + 14) + 'px'; tooltip.style.top = (e.clientY + 14) + 'px';\n", fp);
    fputs("      tooltip.innerHTML = `<strong>${hoveredNode.label}</strong><br><span style=\"color:${hoveredNode.color}\">${hoveredNode.module.toUpperCase()}</span> | ${hoveredNode.isLlvmHit ? 'LLVM AST HIT' : (hoveredNode.needsRebuild ? 'REBUILT' : 'FRESH CACHED')}`;\n"
"    } else { tooltip.style.display = 'none'; }\n"
"  }\n"
"});\n"
"window.addEventListener('mouseup', () => {\n"
"  if (dragNode) {\n"
"    const released = dragNode;\n"
"    setTimeout(() => { if (released.fx === released.x) { released.fx = null; released.fy = null; } }, 500);\n"
"    dragNode = null;\n"
"  }\n"
"  isDragging = false;\n"
"});\n"
"canvas.addEventListener('wheel', (e) => {\n"
"  e.preventDefault();\n"
"  const factor = e.deltaY > 0 ? 0.9 : 1.1;\n"
"  zoom = Math.min(Math.max(0.12, zoom * factor), 4.0);\n"
"});\n"
"function openInspector(n) {\n"
"  const t = n.task;\n"
"  document.getElementById('insp-title').innerText = n.label;\n"
"  document.getElementById('insp-module').innerHTML = `<span style=\"color:${n.color};font-weight:700;\">${n.module.toUpperCase()}</span> (${n.fullPath})`;\n"
"  let statusBadge = '<span style=\"color:#10b981;font-weight:700;\">UP-TO-DATE (CACHED)</span>';\n"
"  if (n.isLlvmHit) statusBadge = '<span style=\"color:#c084fc;font-weight:700;\">LLVM AST HIT (cHash filter)</span>';\n"
"  else if (n.needsRebuild) statusBadge = '<span style=\"color:#fbbf24;font-weight:700;\">REBUILT</span>';\n"
"  document.getElementById('insp-status').innerHTML = statusBadge + `<div style=\"font-size:0.75rem;margin-top:4px;color:#94a3b8;\">${t.staleReason || 'Content Hash Matched Trace'}</div>`;\n"
"  document.getElementById('insp-comp-hash').innerText = t.compHash || '-';\n"
"  document.getElementById('insp-ast-hash').innerText = t.astHash && !t.astHash.startsWith('0000000000') ? t.astHash : 'N/A';\n"
"  document.getElementById('insp-input-hash').innerText = t.inputHash || '-';\n"
"  document.getElementById('insp-cmd').innerText = t.command || 'Direct Link / System Task';\n"
"  const depList = t.depTasks.map(pid => {\n"
"    const pn = nodeMap.get(pid);\n"
"    return pn ? `<div>&bull; <a href=\"#\" onclick=\"selectById(${pid});return false;\" style=\"color:#38bdf8;text-decoration:none;\">${pn.label}</a></div>` : '';\n"
"  }).join('');\n"
"  document.getElementById('insp-deps').innerHTML = depList || 'None (Initial Source Task)';\n"
"  const depntList = n.dependents.map(dn => `<div>&bull; <a href=\"#\" onclick=\"selectById(${dn.id});return false;\" style=\"color:#38bdf8;text-decoration:none;\">${dn.label}</a></div>`).join('');\n"
"  document.getElementById('insp-dependents').innerHTML = depntList || 'None (Top-Level Binary Target)';\n"
"  document.getElementById('inspector').classList.add('open');\n"
"}\n"
"function selectById(id) {\n"
"  const n = nodeMap.get(id);\n", fp);
    fputs("  if (n) { selectedNode = n; openInspector(n); panX = -n.x * zoom; panY = -n.y * zoom; }\n"
"}\n"
"function closeInspector() {\n"
"  document.getElementById('inspector').classList.remove('open'); selectedNode = null;\n"
"}\n"
"function fitGraph() {\n"
"  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;\n"
"  nodes.forEach(n => {\n"
"    minX = Math.min(minX, n.x - CARD_W / 2); minY = Math.min(minY, n.y - CARD_H / 2);\n"
"    maxX = Math.max(maxX, n.x + CARD_W / 2); maxY = Math.max(maxY, n.y + CARD_H / 2);\n"
"  });\n"
"  if (minX === Infinity) return;\n"
"  const pad = 90; const w = (maxX - minX) + pad * 2; const h = (maxY - minY) + pad * 2;\n"
"  zoom = Math.max(0.18, Math.min(Math.min(width / w, height / h), 1.25));\n"
"  panX = -((minX + maxX) / 2) * zoom; panY = -((minY + maxY) / 2) * zoom;\n"
"}\n"
"function setLayout(mode) {\n"
"  currentLayout = mode;\n"
"  document.querySelectorAll('.hud-panel button').forEach(b => b.classList.remove('active'));\n"
"  const btn = document.getElementById('btn-' + mode); if (btn) btn.classList.add('active');\n"
"  calculateLayoutTargets();\n"
"  nodes.forEach(n => {\n"
"    n.fx = null; n.fy = null; n.vx += (n.targetX - n.x) * 0.1; n.vy += (n.targetY - n.y) * 0.1;\n"
"  });\n"
"  physicsActive = true; document.getElementById('physicsBtn').innerText = 'Physics: ON'; document.getElementById('physicsBtn').classList.add('active');\n"
"  setTimeout(fitGraph, 350);\n"
"}\n"
"function togglePhysics() {\n"
"  physicsActive = !physicsActive;\n"
"  const btn = document.getElementById('physicsBtn');\n"
"  btn.innerText = physicsActive ? 'Physics: ON' : 'Physics: OFF';\n"
"  btn.classList.toggle('active', physicsActive);\n"
"}\n"
"function onSearch() {\n"
"  searchQuery = document.getElementById('searchBox').value.trim();\n"
"  if (searchQuery) {\n"
"    const match = nodes.find(n => matchesFilter(n));\n"
"    if (match) { panX = -match.x * zoom; panY = -match.y * zoom; selectedNode = match; openInspector(match); }\n"
"  }\n"
"}\n", fp);
    fputs("function onFilterChange() {\n"
"  statusFilterVal = document.getElementById('statusFilter').value;\n"
"}\n"
"setTimeout(fitGraph, 120);\n"
"render();\n", fp);

    fprintf(fp, "</script>\n</body>\n</html>\n");
    fclose(fp);
    return COB_ERR_OK;
}

COBDEF int cob_build(Cob *f)
{
    if (f->cli.what_affects) {
        cob_what_affects(f, f->cli.what_affects);
        return 0;
    }
    if (f->cli.clean)
        return cob_clean(f);

    cob_mkdir_p(f->build_dir);
    cob_trace_load(f);

    if (f->task_count == 0) {
        cob_log(COB_LOG_INFO, "no tasks registered");
        return 0;
    }

    cob_mark_stale(f);
    if (cob_dag_sort(f) != 0)
        return 1;

    size_t stale_count = 0;
    for (size_t i = 0; i < f->task_count; ++i) {
        CobTask *task = &f->tasks[i];
        if (!task->needs_rebuild) continue;
        stale_count++;
        if (f->cli.explain) {
            if (!f->cli.explain_file || !task->input ||
                strcmp(task->input, f->cli.explain_file) == 0 ||
                strcmp(task->output, f->cli.explain_file) == 0)
                cob__explain_task_hashes(f, task);
        }
        if (f->cli.dry_run)
            printf("DRY-RUN: %s\n", task->command);
    }

    cob__reset_build_log(f);

    char dot_path[COB_MAX_PATH];
    char html_path[COB_MAX_PATH];
    char pub_html[COB_MAX_PATH];
    char pub_dot[COB_MAX_PATH];
    snprintf(dot_path, sizeof(dot_path), "%s/graph.dot", f->build_dir);
    snprintf(html_path, sizeof(html_path), "%s/graph.html", f->build_dir);
    snprintf(pub_dot, sizeof(pub_dot), "build/graph.dot");
    snprintf(pub_html, sizeof(pub_html), "build/graph.html");

    if (stale_count == 0) {
        cob_log(COB_LOG_INFO, "nothing to do (%zu tasks up to date)", f->task_count);
        cob_graph_export_dot(f, dot_path);
        cob_graph_export_html(f, html_path);
        cob_graph_export_dot(f, pub_dot);
        cob_graph_export_html(f, pub_html);
        if (f->cli.visualize)
            cob_log(COB_LOG_INFO, "build graph visualizer generated: %s", pub_html);
        return 0;
    }

    if (f->cli.dry_run)
        return 0;

    int rc = cob__execute_all(f);
    if (rc == 0 && stale_count > 0)
        cob_log(COB_LOG_INFO, "build complete (%zu tasks rebuilt)", stale_count);
    else if (rc > 0)
        cob_log(COB_LOG_ERROR, "build failed (%d errors)", rc);

    cob_graph_export_dot(f, dot_path);
    cob_graph_export_html(f, html_path);
    cob_graph_export_dot(f, pub_dot);
    cob_graph_export_html(f, pub_html);
    if (f->cli.visualize)
        cob_log(COB_LOG_INFO, "build graph visualizer generated: %s", pub_html);

    return rc;
}

static const char *cob__config_sanitize_value(const char *value)
{
    char *clean = cob__temp_strdup(value ? value : "");
    clean[strcspn(clean, "\r\n")] = '\0';
    return clean;
}

static void cob__config_set(CobConfig *cfg, const char *key, const char *value)
{
    const char *clean = cob__config_sanitize_value(value);
    for (size_t i = 0; i < cfg->probe_count; ++i) {
        if (strcmp(cfg->probes[i].key, key) == 0) {
            cfg->probes[i].value = clean;
            return;
        }
    }
    if (cfg->probe_count < COB_ARRAY_LEN(cfg->probes)) {
        cfg->probes[cfg->probe_count].key = cob__temp_strdup(key);
        cfg->probes[cfg->probe_count].value = clean;
        cfg->probe_count++;
    }
}

COBDEF const char *cob_config_get(CobConfig *cfg, const char *key)
{
    if (!cfg) return NULL;
    for (size_t i = 0; i < cfg->probe_count; ++i)
        if (strcmp(cfg->probes[i].key, key) == 0)
            return cfg->probes[i].value;
    return NULL;
}

COBDEF int cob_config_has(CobConfig *cfg, const char *key)
{
    const char *v = cob_config_get(cfg, key);
    return v && strcmp(v, "1") == 0;
}

COBDEF void cob_probe_add(CobConfig *cfg, const char *name, cob_probe_fn fn, int flags)
{
    if (!cfg || cfg->probe_reg_count >= COB_ARRAY_LEN(cfg->probe_reg)) return;
    cfg->probe_reg[cfg->probe_reg_count].name = name;
    cfg->probe_reg[cfg->probe_reg_count].fn = fn;
    cfg->probe_reg[cfg->probe_reg_count].flags = flags;
    cfg->probe_reg_count++;
}

static char *cob__which(const char *prog)
{
    const char *path = getenv("PATH");
    if (!path || prog[0] == '/') {
        if (cob_file_exists(prog)) return cob__temp_strdup(prog);
        return NULL;
    }
    char *pathcopy = cob__temp_strdup(path);
    for (char *tok = strtok(pathcopy, ":"); tok; tok = strtok(NULL, ":")) {
        char cand[COB_MAX_PATH];
        snprintf(cand, sizeof(cand), "%s/%s", tok, prog);
        if (cob_file_exists(cand)) return cob__temp_strdup(cand);
    }
    return NULL;
}

static int cob__run_capture(const char *const argv[], char *out, size_t cap)
{
    int pfd[2];
    if (pipe(pfd) != 0) return -1;
    pid_t pid = fork();
    if (pid < 0) { close(pfd[0]); close(pfd[1]); return -1; }
    if (pid == 0) {
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        dup2(pfd[1], STDERR_FILENO);
        close(pfd[1]);
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    close(pfd[1]);
    out[0] = '\0';
    size_t total = 0;
    for (;;) {
        char buf[512];
        ssize_t n = read(pfd[0], buf, sizeof(buf) - 1);
        if (n <= 0) break;
        buf[n] = '\0';
        if (total + (size_t)n + 1 < cap) {
            strcat(out, buf);
            total += (size_t)n;
        }
    }
    close(pfd[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static bool cob__config_load_cache(Cob *f, CobConfig *cfg)
{
    char path[COB_MAX_PATH];
    snprintf(path, sizeof(path), "%s/config.cache", f->build_dir);
    cfg->cache_path = cob__strdup_path(path);
    FILE *fp = fopen(path, "r");
    if (!fp) return false;

    char line[COB_MAX_PATH + 256];
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        cob__config_set(cfg, line, eq + 1);
    }
    fclose(fp);

    const char *cached_cc = cob_config_get(cfg, "cc");
    const char *cached_hash = cob_config_get(cfg, "cc_hash");
    if (!cached_cc || !cached_hash) return false;

    uint8_t live[COB_HASH_BYTES];
    if (cob_hash_file(cached_cc, live) != COB_ERR_OK) return false;
    char hex[COB_HASH_HEX_CHARS + 1];
    cob_hash_hex(live, hex);
    if (strcmp(hex, cached_hash) != 0) return false;

    cfg->cc = strdup(cached_cc);  /* heap: survives temp arena rewinds */
    const char *cached_ar = cob_config_get(cfg, "ar");
    cfg->ar = cached_ar ? strdup(cached_ar) : strdup("ar");  /* heap */
    const char *cached_host = cob_config_get(cfg, "host");
    const char *cached_target = cob_config_get(cfg, "target");
    cfg->host = cached_host ? cob__strdup_path(cached_host) : cob__strdup_path("unknown");
    cfg->target = cached_target ? cob__strdup_path(cached_target) : cob__strdup_path("unknown");
    const char *xc = cob_config_get(cfg, "cross_compiling");
    cfg->cross_compiling = xc && strcmp(xc, "1") == 0;
    memcpy(cfg->cc_hash, live, COB_HASH_BYTES);
    cfg->cache_valid = true;
    return true;
}

static int cob__config_save_cache(Cob *f, CobConfig *cfg)
{
    char tmp[COB_MAX_PATH];
    snprintf(tmp, sizeof(tmp), "%s/config.cache.tmp", f->build_dir);
    FILE *fp = fopen(tmp, "w");
    if (!fp) return COB_ERR_IO;

    fprintf(fp, "# .cob/config.cache — generated by cob_configure()\n");
    for (size_t i = 0; i < cfg->probe_count; ++i)
        fprintf(fp, "%s=%s\n", cfg->probes[i].key, cfg->probes[i].value);

    fclose(fp);
    char final[COB_MAX_PATH];
    snprintf(final, sizeof(final), "%s/config.cache", f->build_dir);
    if (rename(tmp, final) != 0) return COB_ERR_IO;
    return COB_ERR_OK;
}

COBDEF int cob_probe_compile(CobConfig *cfg, const char *tmpdir,
                                const char *name, const char *source,
                                const char *extra_flags)
{
    char srcpath[COB_MAX_PATH];
    char objpath[COB_MAX_PATH];
    snprintf(srcpath, sizeof(srcpath), "%s/probe_%s.c", tmpdir, name);
    snprintf(objpath, sizeof(objpath), "%s/probe_%s.o", tmpdir, name);

    FILE *fp = fopen(srcpath, "w");
    if (!fp) return 0;
    fputs(source, fp);
    fclose(fp);

    char *argv[64];
    int n = 0;
    argv[n++] = (char *)cfg->cc;
    argv[n++] = (char *)"-c";
    argv[n++] = (char *)"-o";
    argv[n++] = objpath;
    argv[n++] = srcpath;
    if (extra_flags && extra_flags[0]) {
        char *fl = cob__temp_strdup(extra_flags);
        for (char *tok = strtok(fl, " "); tok; tok = strtok(NULL, " "))
            if (n + 1 < 64) argv[n++] = tok;
    }
    argv[n] = NULL;

    char out[4096] = {0};
    (void)objpath;
    return cob__run_capture((const char *const *)argv, out, sizeof(out)) == 0;
}

static void cob__configure_run_probes(Cob *f, CobConfig *cfg)
{
    char tmpdir[COB_MAX_PATH];
    snprintf(tmpdir, sizeof(tmpdir), "%s/tmp/%d", f->build_dir, (int)getpid());
    cob_mkdir_p(tmpdir);

    for (size_t i = 0; i < cfg->probe_reg_count; ++i) {
        if (cfg->cross_compiling && (cfg->probe_reg[i].flags & COB_PROBE_COMPILE_AND_RUN) &&
            !(cfg->probe_reg[i].flags & COB_PROBE_FORCE_RUN))
        {
            cob_log(COB_LOG_INFO, "Checking for %s ... no (cross-compiling)", cfg->probe_reg[i].name);
            cob__config_set(cfg, cfg->probe_reg[i].name, "0");
            continue;
        }
        int ok = cfg->probe_reg[i].fn(cfg, tmpdir);
        cob__config_set(cfg, cfg->probe_reg[i].name, ok ? "1" : "0");
        cob_log(COB_LOG_INFO, "Checking for %s ... %s", cfg->probe_reg[i].name, ok ? "yes" : "no");
    }
}

COBDEF CobConfig *cob_configure(Cob *f, const char *cc, const char *target)
{
    if (f->config && f->config->cache_valid && !f->cli.reconfigure) {
        if (!cc && !target) return f->config;
    }

    cob_mkdir_p(f->build_dir);

    if (!f->config)
        f->config = (CobConfig *)calloc(1, sizeof(CobConfig));

    CobConfig *cfg = f->config;
    cfg->probe_count = 0;
    cfg->cache_valid = false;

    if (!f->cli.reconfigure && cob__config_load_cache(f, cfg) && !cc && !target) {
        return cfg;
    }

    const char *cc_in = cc ? cc : getenv("CC");
    if (!cc_in || !cc_in[0]) cc_in = "cc";
    char *cc_path = strchr(cc_in, '/') ? cob__temp_strdup(cc_in) : cob__which(cc_in);
    if (!cc_path) {
        cob_log(COB_LOG_ERROR, "compiler not found: %s (set $CC or pass absolute path)", cc_in);
        return NULL;
    }
    cfg->cc = strdup(cc_path);  /* heap: survives temp arena rewinds */

    const char *ar_in = getenv("AR");
    if (!ar_in || !ar_in[0]) ar_in = "ar";
    char *ar_path = strchr(ar_in, '/') ? cob__temp_strdup(ar_in) : cob__which(ar_in);
    cfg->ar = ar_path ? strdup(ar_path) : strdup("ar");  /* heap: survives temp arena rewinds */

    cob_hash_file(cfg->cc, cfg->cc_hash);
    char cc_hex[COB_HASH_HEX_CHARS + 1];
    cob_hash_hex(cfg->cc_hash, cc_hex);
    cob__config_set(cfg, "cc", cfg->cc);
    cob__config_set(cfg, "cc_hash", cc_hex);
    cob__config_set(cfg, "ar", cfg->ar);

    char verbuf[512] = {0};
    const char *vargv[] = { cfg->cc, "--version", NULL };
    if (cob__run_capture(vargv, verbuf, sizeof(verbuf)) == 0 && verbuf[0]) {
        /* Keep only the first line — cc --version is multiline; the cache
         * format is key=value with one entry per line, so a newline in the
         * value would corrupt every subsequent cache entry on reload. */
        char *nl = strchr(verbuf, '\n');
        if (nl) *nl = '\0';
        cob__config_set(cfg, "cc_version", verbuf);
    }

    char machbuf[256] = {0};
    const char *margv[] = { cfg->cc, "-dumpmachine", NULL };
    if (cob__run_capture(margv, machbuf, sizeof(machbuf)) == 0 && machbuf[0]) {
        char *nl = strchr(machbuf, '\n');
        if (nl) *nl = '\0';
        cfg->target = cob__strdup_path(target ? target : machbuf);
        cob__config_set(cfg, "cc_target", cfg->target);
    } else {
        cfg->target = cob__strdup_path(target ? target : "unknown");
    }

    cfg->host = cob__strdup_path(machbuf[0] ? machbuf : "unknown");
    cob__config_set(cfg, "host", cfg->host);
    cob__config_set(cfg, "target", cfg->target);
    cfg->cross_compiling = (target && strcmp(cfg->host, cfg->target) != 0);
    cob__config_set(cfg, "cross_compiling", cfg->cross_compiling ? "1" : "0");

    cob_log(COB_LOG_INFO, "Checking for compiler version ... %s", cob_config_get(cfg, "cc_version") ? "ok" : cfg->cc);

    cob__configure_run_probes(f, cfg);
    cob__config_save_cache(f, cfg);
    cfg->cache_valid = true;
    f->cli.reconfigure = false;
    return cfg;
}

COBDEF void cob_reconfigure(Cob *f)
{
    f->cli.reconfigure = true;
    if (f->config) f->config->cache_valid = false;
}

COBDEF CobFlags *cob_flags_new(Cob *f)
{
    COB_UNUSED(f);
    return (CobFlags *)calloc(1, sizeof(CobFlags));
}

COBDEF void cob_flags_add_cflag(CobFlags *fl, const char *flag)
{
    if (fl->cflag_count < COB_MAX_FLAGS) fl->cflags[fl->cflag_count++] = flag;
}

COBDEF void cob_flags_add_include(CobFlags *fl, const char *path)
{
    if (fl->include_count < COB_MAX_FLAGS) fl->includes[fl->include_count++] = path;
}

COBDEF void cob_flags_add_define(CobFlags *fl, const char *name, const char *value)
{
    if (!fl || fl->define_count >= COB_MAX_FLAGS) return;
    if (value && value[0]) {
        size_t mark = cob__temp_save();
        const char *tmp = cob__temp_sprintf("%s=%s", name, value);
        fl->defines[fl->define_count] = cob__strdup_path(tmp);
        cob__temp_rewind(mark);
    } else {
        fl->defines[fl->define_count] = cob__strdup_path(name);
    }
    fl->define_count++;
}

COBDEF void cob_flags_add_ldflag(CobFlags *fl, const char *flag)
{
    if (fl->ldflag_count < COB_MAX_FLAGS) fl->ldflags[fl->ldflag_count++] = flag;
}

static bool cob__flags_has(const char *const *items, size_t count, const char *s)
{
    for (size_t i = 0; i < count; ++i)
        if (strcmp(items[i], s) == 0) return true;
    return false;
}

COBDEF CobFlags *cob_flags_merge(CobFlags *base, CobFlags *overlay)
{
    CobFlags *out = (CobFlags *)calloc(1, sizeof(CobFlags));
    if (!out) return NULL;
    if (base) {
        for (size_t i = 0; i < base->cflag_count; ++i)
            cob_flags_add_cflag(out, base->cflags[i]);
        for (size_t i = 0; i < base->include_count; ++i)
            cob_flags_add_include(out, base->includes[i]);
        for (size_t i = 0; i < base->define_count; ++i)
            out->defines[out->define_count++] = base->defines[i];
        for (size_t i = 0; i < base->ldflag_count; ++i)
            cob_flags_add_ldflag(out, base->ldflags[i]);
    }
    if (overlay) {
        for (size_t i = 0; i < overlay->cflag_count; ++i)
            if (!cob__flags_has(out->cflags, out->cflag_count, overlay->cflags[i]))
                cob_flags_add_cflag(out, overlay->cflags[i]);
        for (size_t i = 0; i < overlay->include_count; ++i)
            if (!cob__flags_has(out->includes, out->include_count, overlay->includes[i]))
                cob_flags_add_include(out, overlay->includes[i]);
        for (size_t i = 0; i < overlay->define_count; ++i)
            if (!cob__flags_has(out->defines, out->define_count, overlay->defines[i]))
                out->defines[out->define_count++] = overlay->defines[i];
        for (size_t i = 0; i < overlay->ldflag_count; ++i)
            if (!cob__flags_has(out->ldflags, out->ldflag_count, overlay->ldflags[i]))
                cob_flags_add_ldflag(out, overlay->ldflags[i]);
    }
    return out;
}

static char *cob__strdup_path(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = (char *)COB_REALLOC(NULL, n);
    if (d) memcpy(d, s, n);
    return d;
}

COBDEF int cob_compile(Cob *f, const char *input, const char *output, CobFlags *flags)
{
    cob__task_ensure_cap(f);
    CobTask *t = &f->tasks[f->task_count++];
    memset(t, 0, sizeof(*t));
    t->input = cob__strdup_path(input);
    t->flags = flags;
    if (output)
        t->output = cob__strdup_path(output);
    else {
        size_t m = cob__temp_save();
        t->output = cob__strdup_path(cob__default_output_path(f, input));
        cob__temp_rewind(m);
    }
    t->needs_rebuild = true;
    return (int)(f->task_count - 1);
}

COBDEF int cob_compile_glob(Cob *f, const char *pattern, CobFlags *flags, CobObjs *outputs)
{
    glob_t g;
    memset(&g, 0, sizeof(g));
    int gr = glob(pattern, 0, NULL, &g);
    if (gr == GLOB_NOMATCH) {
        cob_log(COB_LOG_WARNING, "glob `%s` matched no files", pattern);
        globfree(&g);
        return 0;
    }
    if (gr != 0) {
        cob_log(COB_LOG_ERROR, "glob `%s` failed: %s", pattern, strerror(errno));
        globfree(&g);
        return -1;
    }
    if (g.gl_pathc > 500)
        cob_log(COB_LOG_WARNING, "glob matched %zu files; COB targets small/medium projects", g.gl_pathc);

    const char *out_paths[COB_MAX_TASKS];
    size_t out_count = 0;
    int created = 0;

    for (size_t i = 0; i < g.gl_pathc; ++i) {
        const char *path = g.gl_pathv[i];
        size_t len = strlen(path);
        if (len < 3 || !(path[len - 2] == '.' && path[len - 1] == 'c')) continue;
        /* skip the build driver itself */
        const char *base = strrchr(path, '/');
        base = base ? base + 1 : path;
        if (strcmp(base, "build.c") == 0) continue;

        int idx = cob_compile(f, path, NULL, flags);
        if (idx < 0) continue;
        created++;
        if (outputs && out_count < COB_MAX_TASKS)
            out_paths[out_count++] = f->tasks[idx].output;
    }
    globfree(&g);

    if (outputs) {
        outputs->paths = out_count > 0
                       ? (const char **)COB_REALLOC(NULL, out_count * sizeof(char *))
                       : NULL;
        if (out_count > 0 && !outputs->paths) {
            cob_log(COB_LOG_ERROR, "out of memory in cob_compile_glob outputs");
            return -1;
        }
        outputs->count = out_count;
        for (size_t i = 0; i < out_count; ++i)
            ((const char **)outputs->paths)[i] = out_paths[i];
    }
    return created;
}

COBDEF int cob_link(Cob *f, const char *output, CobObjs inputs, CobFlags *flags)
{
    cob__task_ensure_cap(f);
    CobTask *t = &f->tasks[f->task_count++];
    memset(t, 0, sizeof(*t));
    t->input = NULL;
    t->output = cob__strdup_path(output);
    t->flags = flags;
    for (size_t i = 0; i < inputs.count && t->dep_task_count < COB_MAX_DEP_TASKS; ++i) {
        int idx = cob__task_index_by_output(f, inputs.paths[i]);
        if (idx >= 0)
            t->dep_task_ids[t->dep_task_count++] = idx;
    }
    t->needs_rebuild = true;
    return (int)(f->task_count - 1);
}

COBDEF int cob_archive(Cob *f, const char *output, CobObjs inputs)
{
    cob__task_ensure_cap(f);
    CobTask *t = &f->tasks[f->task_count++];
    memset(t, 0, sizeof(*t));
    t->input = NULL;
    t->output = cob__strdup_path(output);
    for (size_t i = 0; i < inputs.count && t->dep_task_count < COB_MAX_DEP_TASKS; ++i) {
        int idx = cob__task_index_by_output(f, inputs.paths[i]);
        if (idx >= 0)
            t->dep_task_ids[t->dep_task_count++] = idx;
    }
    t->needs_rebuild = true;
    return (int)(f->task_count - 1);
}

COBDEF int cob_custom_task(Cob *f, const char *command, const char *output,
                                const char **depends_on, size_t dep_count)
{
    cob__task_ensure_cap(f);
    CobTask *t = &f->tasks[f->task_count++];
    memset(t, 0, sizeof(*t));
    t->input = NULL;
    t->output = cob__strdup_path(output);
    t->command = command;
    t->is_custom = true;
    for (size_t i = 0; i < dep_count && t->dep_task_count < COB_MAX_DEP_TASKS; ++i) {
        int idx = cob__task_index_by_output(f, depends_on[i]);
        if (idx >= 0)
            t->dep_task_ids[t->dep_task_count++] = idx;
    }
    t->needs_rebuild = true;
    return (int)(f->task_count - 1);
}

static bool cob__path_same(const char *a, const char *b)
{
    if (strcmp(a, b) == 0) return true;
    char ra[COB_MAX_PATH], rb[COB_MAX_PATH];
    if (realpath(a, ra) && realpath(b, rb))
        return strcmp(ra, rb) == 0;
    return false;
}

static bool cob__task_uses_file(CobTask *t, const char *file)
{
    if (t->input && cob__path_same(t->input, file)) return true;
    for (size_t d = 0; d < t->dep_count; ++d)
        if (cob__path_same(t->deps[d], file)) return true;
    return false;
}

COBDEF void cob_what_affects(Cob *f, const char *file)
{
    if (f->task_count > 0) {
        cob_scan_all_deps(f, NULL);
        cob_dag_sort(f);
    }

    bool affected[COB_MAX_TASKS];
    memset(affected, 0, sizeof(affected));

    bool changed = true;
    while (changed) {
        changed = false;
        for (size_t i = 0; i < f->task_count; ++i) {
            if (affected[i]) continue;
            if (cob__task_uses_file(&f->tasks[i], file)) {
                affected[i] = true;
                changed = true;
                continue;
            }
            for (int d = 0; d < f->tasks[i].dep_task_count; ++d) {
                int p = f->tasks[i].dep_task_ids[d];
                if (p >= 0 && affected[p]) {
                    affected[i] = true;
                    changed = true;
                    break;
                }
            }
        }
    }

    bool any = false;
    for (size_t i = 0; i < f->task_count; ++i) {
        if (!affected[i]) continue;
        CobTask *t = &f->tasks[i];
        size_t olen = strlen(t->output);
        bool is_obj = olen > 2 && t->output[olen - 2] == '.' && t->output[olen - 1] == 'o';
        if (!f->cli.verbose && is_obj) continue;
        printf("%s\n", t->output);
        any = true;
    }

    if (!any)
        printf("no tasks depend on %s\n", file);
}

COBDEF void cob_explain_task(Cob *f, CobTask *task)
{
    cob__explain_task_hashes(f, task);
}

/* Rebuild */

static void cob__self_check_impl(Cob *f, int argc, char **argv)
{
    if (getenv("COB_NO_REBUILD")) return;

    const char *src = getenv("COB_BUILD_SOURCE");
    if (!src || !src[0]) src = "build.c";
    if (!cob_file_exists(src)) return;

    const char *build_dir = f ? f->build_dir : ".cob";
    char hashpath[COB_MAX_PATH];
    snprintf(hashpath, sizeof(hashpath), "%s/build_driver.hash", build_dir);

    uint8_t cur[COB_HASH_BYTES];
    if (cob__hash_build_driver(src, cur) != COB_ERR_OK) return;

    uint8_t stored[COB_HASH_BYTES];
    bool have_stored = false;
    FILE *fp = fopen(hashpath, "r");
    if (fp) {
        char hex[COB_HASH_HEX_CHARS + 1];
        if (fgets(hex, sizeof(hex), fp)) {
            char *nl = strchr(hex, '\n');
            if (nl) *nl = '\0';
            have_stored = cob__trace_parse_hex(hex, stored);
        }
        fclose(fp);
    }

    if (have_stored && memcmp(cur, stored, COB_HASH_BYTES) == 0)
        return;

    const char *binary = (argc > 0 && argv[0]) ? argv[0] : "./build";
    const char *cc = cob__default_cc(f);
    char *reargv[64];
    int n = 0;
    reargv[n++] = (char *)cc;
    reargv[n++] = (char *)"-std=gnu11";
    reargv[n++] = (char *)"-o";
    reargv[n++] = (char *)binary;
    reargv[n++] = (char *)src;
    reargv[n] = NULL;

    cob_log(COB_LOG_INFO, "rebuilding %s", binary);
    char build_out[4096] = {0};
    if (cob__run_capture((const char *const *)reargv, build_out, sizeof(build_out)) != 0) {
        cob_log(COB_LOG_ERROR, "failed to recompile %s", src);
        exit(1);
    }

    cob_mkdir_p(build_dir);
    fp = fopen(hashpath, "w");
    if (fp) {
        char hex[COB_HASH_HEX_CHARS + 1];
        cob_hash_hex(cur, hex);
        fprintf(fp, "%s\n", hex);
        fclose(fp);
    }

    char **exec_argv = (char **)COB_REALLOC(NULL, (size_t)(argc + 1) * sizeof(char *));
    for (int i = 0; i < argc; ++i)
        exec_argv[i] = argv[i];
    exec_argv[argc] = NULL;
    execv(binary, exec_argv);
    cob_log(COB_LOG_ERROR, "execv %s failed: %s", binary, strerror(errno));
    exit(1);
}

COBDEF void cob_self_check(int argc, char **argv)
{
    cob__self_check_impl(NULL, argc, argv);
}

#endif /* COB_IMPLEMENTATION */
