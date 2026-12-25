#!/usr/bin/env python3
"""C6 real-embed entry module (BACKEND-09,
WF-C6-REAL-EMBED-RUNTIME-001).

GPT 2026-12-16 05:59: C6 software verification PASS,
overall VERIFIED deferred; P0 is a REAL embed runtime
closed loop. This module is the Python side of that loop:
a native C host (c6_embed_host.c) embeds CPython via
libpython, imports this module by name, and calls
handle(request_json: str) -> str with JSON strings. It is
never imported by a plain Python test to claim embed
coverage -- c6_real_embed_test.py drives it only through
the compiled host.

Contract of handle():
- Normal path NEVER raises. Every outcome is a JSON
  string: {"ok": true, "op": ..., "result": {...}} or
  {"ok": false, "op": ..., "error": {"code", "type",
  "message"}}. M8AdapterError codes are preserved verbatim
  (LIFECYCLE / FLAG_DISABLED / DEVICE_LOST / ...).
- raise_named / raise_unexpected deliberately raise
  (M8AdapterError EMBED_RAISED_NAMED / RuntimeError) so
  the host's exception capture is exercised for real.
- JSON: stdlib json preferred. In an embed subset without
  json, parsing falls to the bundled strict mini parser
  below and serialization to mini_json -- both named in
  every response envelope (parser / serializer /
  json_module_available), never disguised as stdlib.
  (mini_json itself stays serializer-only per BACKEND-07;
  the parser here is entry-local and declared.)
- One M8Adapter instance is held per interpreter; a fresh
  Py_Initialize cycle re-imports this module and must see
  fresh state (generation 0, device_lost_count 0).
- BACKEND-10 lifecycle contract (GPT 2026-12-16 06:06,
  WF-C6-CPYTHON-LIFECYCLE-001): the interpreter is a
  PROCESS-level runtime, initialized once by the host and
  finalized once at process exit; Py_FinalizeEx is never
  an Adapter-instance release operation (finalize/re-init
  multi-cycle crashes CPython 3.12.3, recorded BACKEND-09).
  Adapter instances are independent: instance_new creates
  a fresh M8Adapter (releasing any held one first),
  instance_release drops the held instance (later adapter
  ops reject named EMBED_NO_INSTANCE until instance_new),
  instance_info reports seq/created/released counters.
  A failed instance must not pollute the next one.
- Scope honesty: this covers the local CPython embed.
  Windows real embed and real GPU remain NOT COVERED.
- Closure contract (GPT 2026-12-16 06:10,
  WF-C6-LINUX-LIFECYCLE-CLOSURE-001): process-level
  close path is explicit -- host initializes once,
  Adapter instances (single held + named pool) are
  created/released independently and never finalize
  the interpreter, host finalizes once at exit.
  finalize/re-init multi-cycle is
  UNSUPPORTED -- HISTORICAL FAILURE RETAINED (not
  fixed, not promised). pool_*/resource_info/
  spawn_thread/register_atexit_raise exist so the
  close path (multi-instance release order, thread/
  fd residue, atexit failure behaviour) is exercised
  through the real host, not asserted.
"""
import math
import os
import sys
import time
try:
    import atexit
except Exception:                        # embed subset
    atexit = None
try:
    import threading
    threading.Thread  # embed stub may lack it
except Exception:                        # embed subset
    threading = None
from datetime import datetime, timezone

try:
    import json
    json.dumps({"probe": 1})  # embed stub may raise
    json.loads('{"probe": 1}')
except Exception:                        # embed subset
    json = None

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)
import mini_json  # noqa: E402
import adapter as ad  # noqa: E402
import c6_platform_probe as probe  # noqa: E402

PARSER_NAME = "stdlib_json" if json is not None \
    else "bundled_mini_parser (json module absent in embed)"
SERIALIZER_NAME = "stdlib_json" if json is not None \
    else "mini_json (json module absent in embed)"

_adapter = ad.M8Adapter()
_instance_seq = 0        # seq of held instance (0 = import-time)
_instances_created = 1
_instances_released = 0
_pool = {}               # name -> M8Adapter (coexisting)
_pool_release_order = []
_spawned = {}            # name -> threading.Thread

OPS = ("discovery", "describe", "init", "update", "render",
       "schedule", "device_lost", "recover", "shutdown",
       "probe", "instance_new", "instance_release",
       "instance_info", "pool_create", "pool_release",
       "pool_info", "resource_info", "spawn_thread",
       "register_atexit_raise", "raise_named",
       "raise_unexpected")


class _EntryError(Exception):
    """Named embed-boundary rejection (bad request shape)."""
    def __init__(self, code, message):
        super().__init__(message)
        self.code = code


# --- bundled strict JSON parser (json-absent embed only) ---
class _MiniParseError(ValueError):
    pass


def _mini_parse(text):
    """Strict JSON parse: objects/arrays/strings/numbers/
    true/false/null, depth-capped, trailing garbage and
    non-finite literals (NaN/Infinity) rejected named.
    Raises _MiniParseError with position; never fabricates
    a partial object."""
    n = len(text)
    pos = [0]

    def fail(msg):
        raise _MiniParseError("%s at char %d" % (msg, pos[0]))

    def ws():
        while pos[0] < n and text[pos[0]] in " \t\n\r":
            pos[0] += 1

    def parse_string():
        pos[0] += 1  # opening quote
        out = []
        while True:
            if pos[0] >= n:
                fail("unterminated string")
            ch = text[pos[0]]
            if ch == '"':
                pos[0] += 1
                return "".join(out)
            if ch == "\\":
                pos[0] += 1
                if pos[0] >= n:
                    fail("unterminated escape")
                esc = text[pos[0]]
                pos[0] += 1
                simple = {'"': '"', "\\": "\\", "/": "/",
                          "b": "\b", "f": "\f", "n": "\n",
                          "r": "\r", "t": "\t"}
                if esc in simple:
                    out.append(simple[esc])
                elif esc == "u":
                    hex4 = text[pos[0]:pos[0] + 4]
                    if len(hex4) != 4 or any(
                            c not in "0123456789abcdefABCDEF"
                            for c in hex4):
                        fail("bad \\u escape")
                    pos[0] += 4
                    code = int(hex4, 16)
                    # combine a surrogate pair when present
                    if 0xD800 <= code <= 0xDBFF and \
                            text[pos[0]:pos[0] + 2] == "\\u":
                        hex4b = text[pos[0] + 2:pos[0] + 6]
                        if len(hex4b) == 4 and all(
                                c in "0123456789abcdefABCDEF"
                                for c in hex4b):
                            lo = int(hex4b, 16)
                            if 0xDC00 <= lo <= 0xDFFF:
                                pos[0] += 6
                                code = 0x10000 + \
                                    ((code - 0xD800) << 10) + \
                                    (lo - 0xDC00)
                    out.append(chr(code))
                else:
                    fail("bad escape \\%s" % esc)
            elif ord(ch) < 0x20:
                fail("unescaped control char in string")
            else:
                out.append(ch)
                pos[0] += 1

    def parse_number():
        start = pos[0]
        if pos[0] < n and text[pos[0]] == "-":
            pos[0] += 1
        if pos[0] >= n or not text[pos[0]].isdigit():
            fail("bad number")
        if text[pos[0]] == "0":
            pos[0] += 1
        else:
            while pos[0] < n and text[pos[0]].isdigit():
                pos[0] += 1
        is_float = False
        if pos[0] < n and text[pos[0]] == ".":
            is_float = True
            pos[0] += 1
            if pos[0] >= n or not text[pos[0]].isdigit():
                fail("bad fraction")
            while pos[0] < n and text[pos[0]].isdigit():
                pos[0] += 1
        if pos[0] < n and text[pos[0]] in "eE":
            is_float = True
            pos[0] += 1
            if pos[0] < n and text[pos[0]] in "+-":
                pos[0] += 1
            if pos[0] >= n or not text[pos[0]].isdigit():
                fail("bad exponent")
            while pos[0] < n and text[pos[0]].isdigit():
                pos[0] += 1
        raw = text[start:pos[0]]
        return float(raw) if is_float else int(raw)

    def parse_value(depth):
        if depth > 100:
            fail("nesting deeper than 100")
        ws()
        if pos[0] >= n:
            fail("unexpected end of input")
        ch = text[pos[0]]
        if ch == "{":
            pos[0] += 1
            obj = {}
            ws()
            if pos[0] < n and text[pos[0]] == "}":
                pos[0] += 1
                return obj
            while True:
                ws()
                if pos[0] >= n or text[pos[0]] != '"':
                    fail("object key must be string")
                key = parse_string()
                ws()
                if pos[0] >= n or text[pos[0]] != ":":
                    fail("expected ':' in object")
                pos[0] += 1
                obj[key] = parse_value(depth + 1)
                ws()
                if pos[0] < n and text[pos[0]] == ",":
                    pos[0] += 1
                    continue
                if pos[0] < n and text[pos[0]] == "}":
                    pos[0] += 1
                    return obj
                fail("expected ',' or '}' in object")
        if ch == "[":
            pos[0] += 1
            arr = []
            ws()
            if pos[0] < n and text[pos[0]] == "]":
                pos[0] += 1
                return arr
            while True:
                arr.append(parse_value(depth + 1))
                ws()
                if pos[0] < n and text[pos[0]] == ",":
                    pos[0] += 1
                    continue
                if pos[0] < n and text[pos[0]] == "]":
                    pos[0] += 1
                    return arr
                fail("expected ',' or ']' in array")
        if ch == '"':
            return parse_string()
        if ch == "-" or ch.isdigit():
            return parse_number()
        for literal, value in (("true", True),
                               ("false", False),
                               ("null", None)):
            if text.startswith(literal, pos[0]):
                pos[0] += len(literal)
                return value
        fail("unexpected character %r" % ch)

    value = parse_value(0)
    ws()
    if pos[0] != n:
        fail("trailing garbage after value")
    return value


def _parse(text):
    if json is not None:
        return json.loads(text)
    return _mini_parse(text)


def _jsonable(obj, depth=0):
    """Tuples -> lists; non-finite floats and unsupported
    types rejected named (never emit NaN/Infinity, never
    silently stringify)."""
    if depth > 100:
        raise _EntryError("EMBED_SERIALIZE_ERROR",
                          "result nesting too deep")
    if obj is None or isinstance(obj, (bool, str, int)):
        return obj
    if isinstance(obj, float):
        if not math.isfinite(obj):
            raise _EntryError(
                "EMBED_SERIALIZE_ERROR",
                "non-finite float %r in result" % obj)
        return obj
    if isinstance(obj, (list, tuple)):
        return [_jsonable(v, depth + 1) for v in obj]
    if isinstance(obj, dict):
        out = {}
        for k, v in obj.items():
            if not isinstance(k, str):
                raise _EntryError(
                    "EMBED_SERIALIZE_ERROR",
                    "non-string result key %r" % (k,))
            out[k] = _jsonable(v, depth + 1)
        return out
    raise _EntryError("EMBED_SERIALIZE_ERROR",
                      "unsupported result type %s"
                      % type(obj).__name__)


def _envelope(op, ok, payload_key, payload):
    env = {"ok": ok, "op": op,
           "json_module_available": json is not None,
           "parser": PARSER_NAME,
           "serializer": SERIALIZER_NAME,
           payload_key: payload}
    try:
        env = _jsonable(env)
        if json is not None:
            return json.dumps(env, allow_nan=False)
        return mini_json.dumps(env)
    except Exception as exc:  # last-resort named envelope
        fallback = {
            "ok": False, "op": op,
            "json_module_available": json is not None,
            "parser": PARSER_NAME,
            "serializer": "mini_json (fallback envelope)",
            "error": {"code": "EMBED_SERIALIZE_ERROR",
                      "type": type(exc).__name__,
                      "message": str(exc)[:300]}}
        return mini_json.dumps(fallback)


def _ok(op, result):
    return _envelope(op, True, "result", result)


def _err(op, code, exc_type, message):
    return _envelope(op, False, "error",
                     {"code": code, "type": exc_type,
                      "message": str(message)[:500]})


def _is_num(v):
    return isinstance(v, (int, float)) \
        and not isinstance(v, bool) and math.isfinite(v)


def _require_adapter():
    if _adapter is None:
        raise _EntryError(
            "EMBED_NO_INSTANCE",
            "no Adapter instance held; call instance_new "
            "first (process-level interpreter stays alive)")
    return _adapter


def _describe_lite():
    d = _require_adapter().describe()
    return {"state": d["state"], "enabled": d["enabled"],
            "generation": d["generation"],
            "live_resources": d["live_resources"],
            "use_lut": d["use_lut"],
            "lut_identity": d["lut_identity"],
            "threading_available":
                d["threading_available"],
            "device_lost_count": d["device_lost_count"],
            "failure_code": d["failure_code"],
            "contract": d["contract"]}


def _op_discovery(req):
    d = _require_adapter().describe()
    return {
        "entry_module": __name__,
        "ops": list(OPS),
        "python_version": sys.version.split()[0],
        "sys_path": list(sys.path),
        "json_module_available": json is not None,
        "parser": PARSER_NAME,
        "serializer": SERIALIZER_NAME,
        "threading_available": ad.THREADING_AVAILABLE,
        "hashlib_available": ad.hashlib is not None,
        "probe_modules": {
            "json": probe.json is not None,
            "platform": probe.platform is not None,
            "subprocess": probe.subprocess is not None,
            "shutil": probe.shutil is not None,
            "hashlib": probe.hashlib is not None},
        "c5_race_semantics": (
            "COVERED_SOFTWARE" if ad.THREADING_AVAILABLE
            else "NOT_COVERED (threading absent in embed "
                 "subset, single-thread dummy locks)"),
        "adapter_state": d["state"],
        "generation": d["generation"],
        "device_lost_count": d["device_lost_count"],
        "lut_id": ad.LUT_ID,
        "contract": ad.CONTRACT_STATUS,
        "embed_scope": "real CPython embed via native C "
                       "host on this machine; Windows "
                       "real embed NOT COVERED; real GPU "
                       "NOT COVERED",
    }


def _op_init(req):
    cfg = req.get("config")
    if not isinstance(cfg, dict):
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "init requires config object, got %s"
            % type(cfg).__name__)
    _require_adapter().init(cfg)
    return _describe_lite()


def _op_update(req):
    utc = req.get("utc")
    sim = req.get("sim_time_s", 0.0)
    if not isinstance(utc, str):
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "update requires utc ISO string, got %s"
            % type(utc).__name__)
    if not _is_num(sim):
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "sim_time_s must be finite number, got %r"
            % (sim,))
    try:
        dt = datetime.fromisoformat(
            utc.replace("Z", "+00:00")
            if utc.endswith("Z") else utc)
    except ValueError as exc:
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "utc not ISO-8601: %s" % exc)
    if dt.tzinfo is None:
        dt = dt.replace(tzinfo=timezone.utc)
    return _require_adapter().update(dt, float(sim))


def _vec3(req, key, default):
    v = req.get(key, default)
    if not isinstance(v, list) or len(v) != 3 \
            or not all(_is_num(x) for x in v):
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "%s must be [x, y, z] finite numbers, got %r"
            % (key, v))
    return [float(x) for x in v]


def _op_render(req):
    cam = _vec3(req, "camera_pos", [0.0, 10.0, 0.0])
    view = _vec3(req, "view_dir", [0.0, 0.5, 1.0])
    return _require_adapter().render_pass_draft(cam, view)


def _op_schedule(req):
    name = req.get("name", "embed_job")
    action = req.get("action", "complete")
    if not isinstance(name, str) or not name:
        raise _EntryError("EMBED_REQUEST_INVALID",
                          "schedule name must be string")
    if action not in ("complete", "cancel", "leave"):
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "schedule action must be complete/cancel/"
            "leave, got %r" % (action,))
    job = _require_adapter().schedule_async(name)
    if action == "complete":
        job.begin()
        job.complete({"ok": True, "via": "embed_schedule"})
    elif action == "cancel":
        job.begin()
        job.cancel()
    result, result_error = None, None
    if action != "leave":
        try:
            result = job.result()
        except ad.M8AdapterError as exc:
            result_error = exc.code
    return {"job_name": job.name, "job_state": job.state,
            "job_generation": job.generation,
            "job_result": result,
            "job_result_error": result_error,
            "job_failure_code": job.failure_code}


def _op_probe(req):
    vk = probe.vulkan_devices()
    return {"vulkan": vk,
            "decision": probe.decide(vk),
            "float_digest_sha256": probe.float_digest(),
            "probe_modules": {
                "json": probe.json is not None,
                "platform": probe.platform is not None,
                "subprocess": probe.subprocess is not None,
                "shutil": probe.shutil is not None,
                "hashlib": probe.hashlib is not None}}


def _instance_info():
    info = {"instance_seq": _instance_seq if _adapter is not None
            else None,
            "instances_created": _instances_created,
            "instances_released": _instances_released,
            "instance_held": _adapter is not None,
            "interpreter_lifecycle": "process-level: host "
            "initializes once, finalizes once at exit; "
            "instance release never finalizes interpreter"}
    if _adapter is not None:
        info.update(_describe_lite())
    return info


def _op_instance_new(req):
    global _adapter, _instance_seq, _instances_created
    global _instances_released
    released_previous = False
    if _adapter is not None:
        _release_held()
        released_previous = True
    _adapter = ad.M8Adapter()
    _instance_seq += 1
    _instances_created += 1
    info = _instance_info()
    info["released_previous"] = released_previous
    return info


def _release_held():
    """Shutdown best-effort (named LIFECYCLE tolerated:
    never-initialized / already-shutdown instances are a
    clean release), then drop the reference. Interpreter
    is NOT finalized -- process-level contract."""
    global _adapter, _instances_released
    if _adapter is None:
        return {"released": False, "reason": "no_instance"}
    state_before = _adapter.describe()["state"]
    shutdown_code = None
    try:
        _adapter.shutdown()
    except ad.M8AdapterError as exc:
        shutdown_code = exc.code
    _adapter = None
    _instances_released += 1
    return {"released": True, "state_before": state_before,
            "shutdown_error_code": shutdown_code,
            "instances_released": _instances_released}


def _op_instance_release(req):
    result = _release_held()
    result.update(_instance_info())
    return result


def _pool_describe(name):
    d = _pool[name].describe()
    return {"name": name, "state": d["state"],
            "generation": d["generation"],
            "live_resources": d["live_resources"],
            "device_lost_count": d["device_lost_count"]}


def _op_pool_create(req):
    name = req.get("name")
    if not isinstance(name, str) or not name:
        raise _EntryError("EMBED_REQUEST_INVALID",
                          "pool_create requires name")
    if name in _pool:
        raise _EntryError("EMBED_POOL_DUPLICATE",
                          "pool instance %r already held"
                          % name)
    cfg = req.get("config")
    inst = ad.M8Adapter()
    if cfg is not None:
        if not isinstance(cfg, dict):
            raise _EntryError(
                "EMBED_REQUEST_INVALID",
                "pool_create config must be object")
        inst.init(cfg)
    _pool[name] = inst
    return {"created": _pool_describe(name),
            "pool_size": len(_pool),
            "pool_names": sorted(_pool)}


def _op_pool_release(req):
    name = req.get("name")
    if name not in _pool:
        raise _EntryError("EMBED_POOL_NO_INSTANCE",
                          "no pool instance %r" % (name,))
    inst = _pool.pop(name)
    state_before = inst.describe()["state"]
    shutdown_code = None
    try:
        inst.shutdown()
    except ad.M8AdapterError as exc:
        shutdown_code = exc.code
    _pool_release_order.append(name)
    return {"released": name,
            "state_before": state_before,
            "shutdown_error_code": shutdown_code,
            "pool_size": len(_pool),
            "pool_names": sorted(_pool),
            "release_order": list(_pool_release_order)}


def _op_pool_info(req):
    return {"pool_size": len(_pool),
            "pool": [_pool_describe(n)
                     for n in sorted(_pool)],
            "release_order": list(_pool_release_order)}


def _op_resource_info(req):
    try:
        fd_count = len(os.listdir("/proc/self/fd"))
    except OSError:
        fd_count = None
    if threading is None:
        threads, active = [], None
    else:
        threads = [{"name": t.name, "daemon": t.daemon,
                    "alive": t.is_alive()}
                   for t in threading.enumerate()]
        active = threading.active_count()
    return {
        "threads": threads,
        "threading_available": threading is not None,
        "active_thread_count": active,
        "fd_count": fd_count,
        "instance_held": _adapter is not None,
        "pool_names": sorted(_pool),
        "spawned": {n: t.is_alive()
                    for n, t in _spawned.items()},
        "interpreter_lifecycle": "process-level; "
        "finalize/re-init UNSUPPORTED -- HISTORICAL "
        "FAILURE RETAINED"}


def _op_spawn_thread(req):
    if threading is None:
        raise _EntryError(
            "EMBED_THREADING_UNAVAILABLE",
            "threading absent in embed subset; "
            "spawn_thread named-degraded, not faked")
    name = req.get("name", "closure_thread")
    seconds = req.get("seconds", 1.0)
    daemon = req.get("daemon", True)
    if not isinstance(name, str) or not name:
        raise _EntryError("EMBED_REQUEST_INVALID",
                          "spawn_thread requires name")
    if not _is_num(seconds) or not (0 <= seconds <= 60):
        raise _EntryError(
            "EMBED_REQUEST_INVALID",
            "seconds must be finite in [0,60]")
    if not isinstance(daemon, bool):
        raise _EntryError("EMBED_REQUEST_INVALID",
                          "daemon must be bool")
    t = threading.Thread(target=time.sleep,
                         args=(float(seconds),),
                         name=name, daemon=daemon)
    t.start()
    _spawned[name] = t
    return {"spawned": name, "seconds": float(seconds),
            "daemon": daemon, "alive": t.is_alive()}


def _op_register_atexit_raise(req):
    if atexit is None:
        raise _EntryError(
            "EMBED_ATEXIT_UNAVAILABLE",
            "atexit absent in embed subset; "
            "named-degraded, not faked")
    message = req.get(
        "message", "deliberate atexit failure (closure)")
    if not isinstance(message, str):
        raise _EntryError("EMBED_REQUEST_INVALID",
                          "message must be string")
    def _boom():
        raise RuntimeError(message)
    atexit.register(_boom)
    return {"registered": True,
            "note": "atexit failure behaviour at "
                    "process close is under test; "
                    "CPython may not propagate it to "
                    "Py_FinalizeEx status"}



_DISPATCH = {
    "discovery": _op_discovery,
    "describe": lambda req: _require_adapter().describe(),
    "init": _op_init,
    "update": _op_update,
    "render": _op_render,
    "schedule": _op_schedule,
    "device_lost": lambda req: _require_adapter(
        ).inject_device_lost(
        req.get("reason", "embed_host_injected")
        if isinstance(req.get("reason", "embed_host_injected"),
                      str) else "embed_host_injected"),
    "recover": lambda req: _require_adapter().recover_device(),
    "shutdown": lambda req: _require_adapter().shutdown(),
    "probe": _op_probe,
    "instance_new": _op_instance_new,
    "instance_release": _op_instance_release,
    "instance_info": lambda req: _instance_info(),
    "pool_create": _op_pool_create,
    "pool_release": _op_pool_release,
    "pool_info": _op_pool_info,
    "resource_info": _op_resource_info,
    "spawn_thread": _op_spawn_thread,
    "register_atexit_raise": _op_register_atexit_raise,
}


def handle(request_json):
    """JSON string in, JSON string out. Normal path never
    raises; raise_named / raise_unexpected raise on
    purpose for host exception-propagation evidence."""
    if not isinstance(request_json, str):
        return _err(None, "EMBED_REQUEST_INVALID",
                    "TypeError",
                    "request must be str, got %s"
                    % type(request_json).__name__)
    try:
        req = _parse(request_json)
    except Exception as exc:  # noqa: BLE001 - named reject
        return _err(None, "EMBED_JSON_PARSE_ERROR",
                    type(exc).__name__,
                    "%s: %s" % (PARSER_NAME, exc))
    if not isinstance(req, dict):
        return _err(None, "EMBED_REQUEST_INVALID",
                    "TypeError",
                    "request must be a JSON object, got %s"
                    % type(req).__name__)
    op = req.get("op")
    if not isinstance(op, str):
        return _err(None, "EMBED_REQUEST_INVALID",
                    "TypeError",
                    "op must be string, got %r" % (op,))
    if op == "raise_named":
        raise ad.M8AdapterError(
            "EMBED_RAISED_NAMED",
            "deliberate named raise for host exception-"
            "propagation test")
    if op == "raise_unexpected":
        raise RuntimeError(
            "deliberate unexpected raise for host "
            "exception-propagation test")
    fn = _DISPATCH.get(op)
    if fn is None:
        return _err(op, "EMBED_UNKNOWN_OP", "KeyError",
                    "unknown op %r; known ops: %s"
                    % (op, ",".join(OPS)))
    try:
        return _ok(op, fn(req))
    except ad.M8AdapterError as exc:
        return _err(op, exc.code, "M8AdapterError", exc)
    except _EntryError as exc:
        return _err(op, exc.code, "_EntryError", exc)
    except Exception as exc:  # noqa: BLE001 - never raise
        return _err(op, "EMBED_UNEXPECTED",
                    type(exc).__name__, exc)
