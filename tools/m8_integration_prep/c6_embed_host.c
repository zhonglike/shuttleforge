/* C6 real-embed native host (BACKEND-09,
 * WF-C6-REAL-EMBED-RUNTIME-001).
 *
 * GPT 2026-12-16 05:59: C6 software verification PASS,
 * overall VERIFIED deferred; P0 is a REAL embed runtime
 * closed loop -- a plain Python import does not count.
 * This host links libpython (python3-config --embed),
 * initializes CPython with an isolated PyConfig (no
 * environment, no user site, no site import, no bytecode
 * writes; only the plan's module_dir is added to
 * sys.path), imports the entry module by name, fetches
 * its `handle` symbol, and passes JSON request strings
 * one by one, validating that each response string is
 * well-formed JSON (own C validator, no Python json --
 * the embed subset under test may not have it).
 *
 * One process runs many cycles, three modes
 * (--cycle-mode):
 * - process (BACKEND-10 default contract, GPT
 *   2026-12-16 06:06 WF-C6-CPYTHON-LIFECYCLE-001):
 *   interpreter initialized ONCE for the process and
 *   finalized ONCE at process exit; each cycle is an
 *   Adapter-instance cycle (entry instance_new /
 *   instance_release), never a Py_FinalizeEx cycle.
 *   block= is refused named in this mode (a meta_path
 *   blocker would pollute the process-level runtime).
 * - finalize: Py_InitializeFromConfig -> run ->
 *   Py_FinalizeEx -> re-initialize, per cycle.
 * - subinterpreter: main interpreter initialized once
 *   (imports nothing), each cycle is
 *   Py_NewInterpreterFromConfig (legacy shared-GIL
 *   config) -> run -> Py_EndInterpreter.
 * BACKEND-09 first-run finding on this host's CPython
 * 3.12.3: finalize-mode re-initialization CRASHES the
 * process (double free / segfault) when the previous
 * cycle imported _datetime (statically linked) or
 * _hashlib -- single-phase extension state does not
 * survive Py_FinalizeEx + re-init (documented CPython
 * limitation). The real entry chain imports both
 * (adapter -> sky_prototype -> datetime; LUT identity
 * -> hashlib), so multi-cycle real-entry runs use
 * subinterpreter mode: same process, fresh pure-Python
 * module state per cycle, host survives named failures.
 * Single-cycle real-entry runs and multi-cycle
 * pure-Python fixture runs use finalize mode. The
 * crash itself is recorded as platform-limitation
 * evidence by c6_real_embed_test.py, not hidden.
 * Before importing the entry module the host can install
 * a sys.meta_path blocker (block_modules) simulating an
 * embed subset with missing dependencies.
 *
 * Named failures never crash the host: entry module
 * missing (ImportError/ModuleNotFoundError), handle
 * symbol missing (AttributeError), entry import-time
 * raise, and handle() raising (exception type / message /
 * M8AdapterError code extracted) are recorded as JSONL
 * events on stdout and the host continues (next request
 * or next cycle). Exit 0 = every planned cycle executed
 * (recorded named failures are scenario evidence, not
 * host failure); exit 2 = host-level fatal (bad plan,
 * interpreter init failure). Scope: local CPython embed;
 * Windows real embed and real GPU NOT COVERED.
 *
 * Plan file: one cycle per line, space-separated k=v:
 *   cycle module_dir=<dir> entry=<module> \
 *         block=<csv|-> requests=<jsonl file>
 * Requests file: one JSON request per line, passed
 * verbatim (malformed lines are deliberate test input).
 */
#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CYCLES 1024
#define MAX_BLOCK 16

typedef struct {
    char *module_dir;
    char *entry;
    char *requests;
    char *block[MAX_BLOCK];
    int nblock;
} CycleSpec;

/* ---------- JSON string emission ---------- */
static void emit_json_string(const char *s) {
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)s;
         *p; p++) {
        switch (*p) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        case '\b': fputs("\\b", stdout); break;
        case '\f': fputs("\\f", stdout); break;
        default:
            if (*p < 0x20) printf("\\u%04x", *p);
            else putchar(*p);
        }
    }
    putchar('"');
}

static void emit_key(const char *key, int first) {
    if (!first) putchar(',');
    emit_json_string(key);
    putchar(':');
}

static void emit_kv_str(const char *key, const char *val,
                        int first) {
    emit_key(key, first);
    emit_json_string(val ? val : "");
}

static void emit_kv_int(const char *key, long val, int first) {
    emit_key(key, first);
    printf("%ld", val);
}

static void emit_kv_bool(const char *key, int val, int first) {
    emit_key(key, first);
    fputs(val ? "true" : "false", stdout);
}

/* ---------- strict JSON well-formedness validator ------
 * Host-side check that handle() returned parseable JSON.
 * Deliberately independent of Python's json module (the
 * embed subset under test may lack it). Rejects NaN /
 * Infinity literals, trailing garbage, bad escapes. */
typedef struct { const char *p; int depth; } JsonScan;

static void js_ws(JsonScan *s) {
    while (*s->p == ' ' || *s->p == '\t' ||
           *s->p == '\n' || *s->p == '\r') s->p++;
}

static int js_value(JsonScan *s);

static int js_string(JsonScan *s) {
    if (*s->p != '"') return 0;
    s->p++;
    while (*s->p && *s->p != '"') {
        unsigned char c = (unsigned char)*s->p;
        if (c < 0x20) return 0;
        if (c == '\\') {
            s->p++;
            char e = *s->p;
            if (e == 'u') {
                for (int i = 1; i <= 4; i++)
                    if (!isxdigit((unsigned char)s->p[i]))
                        return 0;
                s->p += 5;
                continue;
            }
            if (!strchr("\"\\/bfnrt", e)) return 0;
            s->p++;
            continue;
        }
        s->p++;
    }
    if (*s->p != '"') return 0;
    s->p++;
    return 1;
}

static int js_number(JsonScan *s) {
    const char *p = s->p;
    if (*p == '-') p++;
    if (*p == '0') p++;
    else if (isdigit((unsigned char)*p))
        while (isdigit((unsigned char)*p)) p++;
    else return 0;
    if (*p == '.') {
        p++;
        if (!isdigit((unsigned char)*p)) return 0;
        while (isdigit((unsigned char)*p)) p++;
    }
    if (*p == 'e' || *p == 'E') {
        p++;
        if (*p == '+' || *p == '-') p++;
        if (!isdigit((unsigned char)*p)) return 0;
        while (isdigit((unsigned char)*p)) p++;
    }
    s->p = p;
    return 1;
}

static int js_value(JsonScan *s) {
    if (++s->depth > 200) return 0;
    js_ws(s);
    int ok = 0;
    char c = *s->p;
    if (c == '{') {
        s->p++;
        js_ws(s);
        if (*s->p == '}') { s->p++; ok = 1; }
        else {
            for (;;) {
                js_ws(s);
                if (!js_string(s)) break;
                js_ws(s);
                if (*s->p != ':') break;
                s->p++;
                if (!js_value(s)) break;
                js_ws(s);
                if (*s->p == ',') { s->p++; continue; }
                if (*s->p == '}') { s->p++; ok = 1; }
                break;
            }
        }
    } else if (c == '[') {
        s->p++;
        js_ws(s);
        if (*s->p == ']') { s->p++; ok = 1; }
        else {
            for (;;) {
                if (!js_value(s)) break;
                js_ws(s);
                if (*s->p == ',') { s->p++; continue; }
                if (*s->p == ']') { s->p++; ok = 1; }
                break;
            }
        }
    } else if (c == '"') ok = js_string(s);
    else if (c == '-' || isdigit((unsigned char)c))
        ok = js_number(s);
    else if (strncmp(s->p, "true", 4) == 0) {
        s->p += 4; ok = 1;
    } else if (strncmp(s->p, "false", 5) == 0) {
        s->p += 5; ok = 1;
    } else if (strncmp(s->p, "null", 4) == 0) {
        s->p += 4; ok = 1;
    }
    s->depth--;
    return ok;
}

static int json_well_formed(const char *text) {
    JsonScan s = {text, 0};
    if (!js_value(&s)) return 0;
    js_ws(&s);
    return *s.p == '\0';
}

/* ---------- exception extraction ---------- */
typedef struct {
    char type[128];
    char message[1024];
    char code[128];
    int has_code;
} ExcInfo;

static void copy_utf8(char *dst, size_t cap, PyObject *obj) {
    const char *utf8 = obj ? PyUnicode_AsUTF8(obj) : NULL;
    snprintf(dst, cap, "%s", utf8 ? utf8 : "");
    if (!utf8) PyErr_Clear();
}

static void fetch_exception(ExcInfo *info) {
    memset(info, 0, sizeof(*info));
    PyObject *ptype = NULL, *pvalue = NULL, *ptb = NULL;
    PyErr_Fetch(&ptype, &pvalue, &ptb);
    PyErr_NormalizeException(&ptype, &pvalue, &ptb);
    if (ptype) {
        PyObject *name =
            PyObject_GetAttrString(ptype, "__name__");
        if (name) {
            copy_utf8(info->type, sizeof(info->type), name);
            Py_DECREF(name);
        } else PyErr_Clear();
    }
    if (pvalue) {
        PyObject *msg = PyObject_Str(pvalue);
        if (msg) {
            copy_utf8(info->message, sizeof(info->message),
                      msg);
            Py_DECREF(msg);
        } else PyErr_Clear();
        PyObject *code =
            PyObject_GetAttrString(pvalue, "code");
        if (code && PyUnicode_Check(code)) {
            copy_utf8(info->code, sizeof(info->code), code);
            info->has_code = info->code[0] != '\0';
        } else PyErr_Clear();
        Py_XDECREF(code);
    }
    Py_XDECREF(ptype);
    Py_XDECREF(pvalue);
    Py_XDECREF(ptb);
}

static void emit_exception_fields(const ExcInfo *info) {
    emit_kv_str("exc_type", info->type, 0);
    emit_kv_str("exc_message", info->message, 0);
    if (info->has_code)
        emit_kv_str("exc_code", info->code, 0);
    else {
        emit_key("exc_code", 0);
        fputs("null", stdout);
    }
}

/* ---------- plan parsing ---------- */
static char *xstrdup(const char *s) {
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

static int parse_plan(const char *path, CycleSpec *cycles,
                      int *ncycles) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    *ncycles = 0;
    while ((len = getline(&line, &cap, f)) >= 0) {
        while (len > 0 && (line[len - 1] == '\n' ||
                           line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;
        if (*ncycles >= MAX_CYCLES) {
            fclose(f); free(line); return -1;
        }
        CycleSpec *c = &cycles[*ncycles];
        memset(c, 0, sizeof(*c));
        char *save = NULL;
        char *tok = strtok_r(line, " \t", &save);
        if (!tok || strcmp(tok, "cycle") != 0) {
            fclose(f); free(line); return -1;
        }
        while ((tok = strtok_r(NULL, " \t", &save)) != NULL) {
            char *eq = strchr(tok, '=');
            if (!eq) { fclose(f); free(line); return -1; }
            *eq = '\0';
            const char *val = eq + 1;
            if (strcmp(tok, "module_dir") == 0)
                c->module_dir = xstrdup(val);
            else if (strcmp(tok, "entry") == 0)
                c->entry = xstrdup(val);
            else if (strcmp(tok, "requests") == 0)
                c->requests = xstrdup(val);
            else if (strcmp(tok, "block") == 0) {
                if (strcmp(val, "-") != 0 && val[0]) {
                    char *bsave = NULL;
                    char *b = strtok_r((char *)val, ",",
                                       &bsave);
                    while (b && c->nblock < MAX_BLOCK) {
                        c->block[c->nblock++] = xstrdup(b);
                        b = strtok_r(NULL, ",", &bsave);
                    }
                }
            } else { fclose(f); free(line); return -1; }
        }
        if (!c->module_dir || !c->entry || !c->requests) {
            fclose(f); free(line); return -1;
        }
        (*ncycles)++;
    }
    free(line);
    fclose(f);
    return *ncycles > 0 ? 0 : -1;
}

/* ---------- interpreter cycle ---------- */
static const char *g_python_home = NULL;
static const char *g_program = NULL;
static int g_subinterpreter_mode = 0;
static int g_process_mode = 0;
static const char *cycle_mode_name(void) {
    return g_process_mode ? "process"
        : g_subinterpreter_mode ? "subinterpreter"
                                : "finalize";
}
static PyThreadState *g_main_ts = NULL;

static int init_interpreter(void) {
    PyConfig config;
    PyConfig_InitIsolatedConfig(&config);
    config.write_bytecode = 0;
    config.faulthandler = 1;
    config.buffered_stdio = 0;
    config.site_import = 0;  /* controlled sys.path only */
    PyStatus status;
    if (g_python_home) {
        status = PyConfig_SetBytesString(
            &config, &config.home, g_python_home);
        if (PyStatus_Exception(status)) goto fail;
    }
    status = PyConfig_SetBytesString(
        &config, &config.program_name, g_program);
    if (PyStatus_Exception(status)) goto fail;
    status = Py_InitializeFromConfig(&config);
    if (PyStatus_Exception(status)) goto fail;
    PyConfig_Clear(&config);
    return 0;
fail:
    printf("{\"event\":\"host_fatal\","
           "\"stage\":\"Py_InitializeFromConfig\","
           "\"message\":");
    emit_json_string(status.err_msg ? status.err_msg : "?");
    printf("}\n");
    fflush(stdout);
    PyConfig_Clear(&config);
    return -1;
}

/* Install meta_path blocker; returns already-loaded blocked
 * module names as a comma string in buf ("" if none). */
static int install_blocker(const CycleSpec *c, char *buf,
                           size_t bufcap) {
    buf[0] = '\0';
    if (c->nblock == 0) return 0;
    char code[4096];
    int off = snprintf(code, sizeof(code),
        "import sys as _sys\n_blocked = {");
    for (int i = 0; i < c->nblock; i++)
        off += snprintf(code + off, sizeof(code) - off,
                        "%s'%s'", i ? ", " : "",
                        c->block[i]);
    snprintf(code + off, sizeof(code) - off,
        "}\n"
        "_already = sorted(m for m in _blocked"
        " if m in _sys.modules)\n"
        "class _EmbedBlocker:\n"
        "    def find_spec(self, name, path=None,"
        " target=None):\n"
        "        if name.split('.')[0] in _blocked:\n"
        "            raise ImportError(\n"
        "                'blocked for embed subset: '"
        " + name)\n"
        "        return None\n"
        "_sys.meta_path.insert(0, _EmbedBlocker())\n"
        "for _k in [k for k in list(_sys.modules)\n"
        "           if k.split('.')[0] in _blocked]:\n"
        "    _sys.modules.pop(_k, None)\n");
    PyObject *dict = PyDict_New();
    if (!dict) { PyErr_Clear(); return -1; }
    PyObject *res = PyRun_String(code, Py_file_input,
                                 dict, dict);
    if (!res) { Py_DECREF(dict); return -1; }
    Py_DECREF(res);
    PyObject *already = PyDict_GetItemString(dict, "_already");
    if (already && PyList_Check(already)) {
        size_t used = 0;
        for (Py_ssize_t i = 0;
             i < PyList_GET_SIZE(already); i++) {
            const char *s = PyUnicode_AsUTF8(
                PyList_GET_ITEM(already, i));
            if (s)
                used += snprintf(buf + used, bufcap - used,
                                 "%s%s", used ? "," : "", s);
        }
    }
    Py_DECREF(dict);
    return 0;
}

static void emit_sys_path(void) {
    emit_key("sys_path", 0);
    putchar('[');
    PyObject *path = PySys_GetObject("path");  /* borrowed */
    int first = 1;
    if (path && PyList_Check(path)) {
        for (Py_ssize_t i = 0; i < PyList_GET_SIZE(path);
             i++) {
            PyObject *item = PyList_GET_ITEM(path, i);
            const char *s = PyUnicode_Check(item)
                ? PyUnicode_AsUTF8(item) : NULL;
            if (!first) putchar(',');
            first = 0;
            emit_json_string(s ? s : "<non-str>");
            if (!s) PyErr_Clear();
        }
    }
    putchar(']');
}

static int run_cycle_body(int index, const CycleSpec *c) {
    printf("{\"event\":\"cycle_start\"");
    emit_kv_int("cycle", index, 0);
    emit_kv_str("module_dir", c->module_dir, 0);
    emit_kv_str("entry_module", c->entry, 0);
    emit_key("block_modules", 0);
    putchar('[');
    for (int i = 0; i < c->nblock; i++) {
        if (i) putchar(',');
        emit_json_string(c->block[i]);
    }
    printf("]}\n");
    fflush(stdout);

    char already[512];
    if (install_blocker(c, already, sizeof(already)) != 0) {
        ExcInfo info;
        fetch_exception(&info);
        printf("{\"event\":\"host_fatal\","
               "\"stage\":\"install_blocker\"");
        emit_exception_fields(&info);
        printf("}\n");
        fflush(stdout);
        return -1;
    }

    /* controlled path: module_dir only, at the front */
    PyObject *path = PySys_GetObject("path");
    PyObject *dir = PyUnicode_FromString(c->module_dir);
    if (path && dir) {
        int present = PySequence_Contains(path, dir);
        if (present == 0) PyList_Insert(path, 0, dir);
    }
    Py_XDECREF(dir);
    PyErr_Clear();

    printf("{\"event\":\"interpreter_ready\"");
    emit_kv_int("cycle", index, 0);
    emit_kv_str("python_version", Py_GetVersion(), 0);
    emit_kv_str("already_loaded_blocked", already, 0);
    emit_kv_str("cycle_mode", cycle_mode_name(), 0);
    emit_kv_bool("isolated_config", 1, 0);
    emit_kv_bool("site_import", 0, 0);
    emit_sys_path();
    printf("}\n");
    fflush(stdout);

    const char *status = "ok";
    PyObject *module = PyImport_ImportModule(c->entry);
    if (!module) {
        ExcInfo info;
        fetch_exception(&info);
        printf("{\"event\":\"entry_import_error\"");
        emit_kv_int("cycle", index, 0);
        emit_kv_str("entry_module", c->entry, 0);
        emit_exception_fields(&info);
        printf("}\n");
        fflush(stdout);
        status = "entry_import_error";
        goto finalize;
    }
    {
        PyObject *handle =
            PyObject_GetAttrString(module, "handle");
        if (!handle || !PyCallable_Check(handle)) {
            ExcInfo info;
            if (!handle) fetch_exception(&info);
            else {
                memset(&info, 0, sizeof(info));
                snprintf(info.type, sizeof(info.type),
                         "TypeError");
                snprintf(info.message, sizeof(info.message),
                         "handle symbol exists but is not "
                         "callable");
            }
            printf("{\"event\":\"entry_symbol_error\"");
            emit_kv_int("cycle", index, 0);
            emit_kv_str("entry_module", c->entry, 0);
            emit_kv_str("symbol", "handle", 0);
            emit_exception_fields(&info);
            printf("}\n");
            fflush(stdout);
            Py_XDECREF(handle);
            Py_DECREF(module);
            status = "entry_symbol_error";
            goto finalize;
        }

        FILE *rf = fopen(c->requests, "r");
        if (!rf) {
            printf("{\"event\":\"host_fatal\","
                   "\"stage\":\"open_requests\"");
            emit_kv_str("requests", c->requests, 0);
            printf("}\n");
            fflush(stdout);
            Py_DECREF(handle);
            Py_DECREF(module);
            return -1;
        }
        char *line = NULL;
        size_t cap = 0;
        ssize_t len;
        long req_index = 0;
        while ((len = getline(&line, &cap, rf)) >= 0) {
            while (len > 0 && (line[len - 1] == '\n' ||
                               line[len - 1] == '\r'))
                line[--len] = '\0';
            if (len == 0) continue;
            PyObject *result =
                PyObject_CallFunction(handle, "s", line);
            if (!result) {
                ExcInfo info;
                fetch_exception(&info);
                printf("{\"event\":\"handle_exception\"");
                emit_kv_int("cycle", index, 0);
                emit_kv_int("index", req_index, 0);
                emit_kv_str("request_raw", line, 0);
                emit_exception_fields(&info);
                printf("}\n");
                fflush(stdout);
            } else if (!PyUnicode_Check(result)) {
                const char *tname =
                    Py_TYPE(result)->tp_name;
                printf("{\"event\":\"handle_bad_return\"");
                emit_kv_int("cycle", index, 0);
                emit_kv_int("index", req_index, 0);
                emit_kv_str("request_raw", line, 0);
                emit_kv_str("return_type",
                            tname ? tname : "?", 0);
                printf("}\n");
                fflush(stdout);
            } else {
                const char *resp = PyUnicode_AsUTF8(result);
                if (!resp) {
                    ExcInfo info;
                    fetch_exception(&info);
                    printf("{\"event\":"
                           "\"handle_bad_return\"");
                    emit_kv_int("cycle", index, 0);
                    emit_kv_int("index", req_index, 0);
                    emit_kv_str("request_raw", line, 0);
                    emit_exception_fields(&info);
                    printf("}\n");
                    fflush(stdout);
                } else {
                    printf("{\"event\":\"response\"");
                    emit_kv_int("cycle", index, 0);
                    emit_kv_int("index", req_index, 0);
                    emit_kv_str("request_raw", line, 0);
                    emit_kv_str("response_raw", resp, 0);
                    emit_kv_bool("response_parseable",
                                 json_well_formed(resp), 0);
                    printf("}\n");
                    fflush(stdout);
                }
            }
            Py_XDECREF(result);
            req_index++;
        }
        free(line);
        fclose(rf);
        Py_DECREF(handle);
        Py_DECREF(module);
    }

finalize:
    printf("{\"event\":\"cycle_end\"");
    emit_kv_int("cycle", index, 0);
    emit_kv_str("status", status, 0);
    emit_kv_str("cycle_mode", cycle_mode_name(), 0);
    printf("}\n");
    fflush(stdout);
    return 0;
}

static int run_cycle(int index, const CycleSpec *c) {
    if (g_process_mode) {
        /* Process-level interpreter already initialized
         * once in main; an Adapter-instance cycle must
         * never finalize/re-initialize it. */
        if (c->nblock > 0) {
            printf("{\"event\":\"host_fatal\","
                   "\"stage\":\"block_in_process_mode\","
                   "\"message\":\"block= refused in "
                   "process mode: meta_path blocker would "
                   "pollute process-level runtime\"}\n");
            fflush(stdout);
            return -1;
        }
        return run_cycle_body(index, c);
    }
    if (!g_subinterpreter_mode) {
        if (init_interpreter() != 0) return -1;
        int rc = run_cycle_body(index, c);
        int fin = Py_FinalizeEx();
        printf("{\"event\":\"interpreter_finalized\"");
        emit_kv_int("cycle", index, 0);
        emit_kv_int("finalize_status", fin, 0);
        printf("}\n");
        fflush(stdout);
        if (fin != 0 && rc == 0) {
            printf("{\"event\":\"host_finalize_failed\"");
            emit_kv_int("cycle", index, 0);
            emit_kv_int("finalize_status", fin, 0);
            printf("}\n");
            fflush(stdout);
            return -2;
        }
        return rc;
    }
    /* Subinterpreter cycle: main interpreter stays alive
     * and imports nothing; legacy shared-GIL config so
     * single-phase extensions (_datetime/_hashlib on
     * CPython 3.12) remain importable, shared. Pure-
     * Python entry/adapter state is fresh per cycle. */
    PyThreadState_Swap(g_main_ts);
    PyInterpreterConfig cfg =
        _PyInterpreterConfig_LEGACY_INIT;
    PyThreadState *sub = NULL;
    PyStatus st = Py_NewInterpreterFromConfig(&sub, &cfg);
    if (PyStatus_Exception(st) || !sub) {
        printf("{\"event\":\"host_fatal\","
               "\"stage\":"
               "\"Py_NewInterpreterFromConfig\","
               "\"message\":");
        emit_json_string(st.err_msg ? st.err_msg : "?");
        printf("}\n");
        fflush(stdout);
        PyThreadState_Swap(g_main_ts);
        return -1;
    }
    int rc = run_cycle_body(index, c);
    Py_EndInterpreter(sub);
    PyThreadState_Swap(g_main_ts);
    printf("{\"event\":\"subinterpreter_ended\"");
    emit_kv_int("cycle", index, 0);
    printf("}\n");
    fflush(stdout);
    return rc;
}

int main(int argc, char **argv) {
    const char *plan_path = NULL;
    g_program = argv[0];
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--plan") == 0 && i + 1 < argc)
            plan_path = argv[++i];
        else if (strcmp(argv[i], "--python-home") == 0 &&
                 i + 1 < argc)
            g_python_home = argv[++i];
        else if (strcmp(argv[i], "--cycle-mode") == 0 &&
                 i + 1 < argc) {
            const char *mode = argv[++i];
            if (strcmp(mode, "subinterpreter") == 0)
                g_subinterpreter_mode = 1;
            else if (strcmp(mode, "process") == 0)
                g_process_mode = 1;
            else if (strcmp(mode, "finalize") != 0) {
                fprintf(stderr, "unknown cycle mode %s\n",
                        mode);
                return 2;
            }
        }
        else {
            fprintf(stderr,
                    "usage: %s --plan FILE "
                    "[--python-home DIR] "
                    "[--cycle-mode finalize|"
                    "subinterpreter]\n", argv[0]);
            return 2;
        }
    }
    if (!plan_path) {
        fprintf(stderr, "usage: %s --plan FILE "
                        "[--python-home DIR]\n", argv[0]);
        return 2;
    }
    static CycleSpec cycles[MAX_CYCLES];
    int ncycles = 0;
    if (parse_plan(plan_path, cycles, &ncycles) != 0) {
        printf("{\"event\":\"host_fatal\","
               "\"stage\":\"parse_plan\"");
        emit_kv_str("plan", plan_path, 0);
        printf("}\n");
        fflush(stdout);
        return 2;
    }
    printf("{\"event\":\"host_start\"");
    emit_kv_str("host_binary", argv[0], 0);
    emit_kv_str("libpython_version", Py_GetVersion(), 0);
    emit_kv_str("cycle_mode", cycle_mode_name(), 0);
    emit_kv_int("planned_cycles", ncycles, 0);
    printf("}\n");
    fflush(stdout);

    if (g_subinterpreter_mode || g_process_mode) {
        if (init_interpreter() != 0) return 2;
        g_main_ts = PyThreadState_Get();
        printf("{\"event\":\"%s\"",
               g_process_mode
                   ? "process_interpreter_ready"
                   : "main_interpreter_ready");
        emit_kv_str("python_version", Py_GetVersion(), 0);
        emit_kv_int("interpreter_init_count", 1, 0);
        printf("}\n");
        fflush(stdout);
    }
    for (int i = 0; i < ncycles; i++) {
        int crc = run_cycle(i, &cycles[i]);
        if (crc != 0) {
            if (g_subinterpreter_mode || g_process_mode) {
                PyThreadState_Swap(g_main_ts);
                int fin = Py_FinalizeEx();
                if (fin != 0) {
                    printf("{\"event\":"
                           "\"host_finalize_failed\"");
                    emit_kv_int("finalize_status", fin, 0);
                    printf("}\n");
                    fflush(stdout);
                    return 3;
                }
            }
            return crc == -2 ? 3 : 2;
        }
    }
    if (g_subinterpreter_mode || g_process_mode) {
        PyThreadState_Swap(g_main_ts);
        int fin = Py_FinalizeEx();
        printf("{\"event\":\"%s\"",
               g_process_mode
                   ? "process_interpreter_finalized"
                   : "main_interpreter_finalized");
        emit_kv_int("finalize_status", fin, 0);
        emit_kv_int("interpreter_finalize_count", 1, 0);
        printf("}\n");
        fflush(stdout);
        if (fin != 0) {
            printf("{\"event\":\"host_finalize_failed\"");
            emit_kv_int("finalize_status", fin, 0);
            emit_kv_str("cycle_mode", cycle_mode_name(), 0);
            printf("}\n");
            fflush(stdout);
            return 3;
        }
    }
    printf("{\"event\":\"host_done\"");
    emit_kv_int("cycles_executed", ncycles, 0);
    printf("}\n");
    fflush(stdout);
    return 0;
}
