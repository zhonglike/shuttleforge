#!/usr/bin/env python3
"""Minimal JSON serializer for embed runtimes without `json`.

BACKEND-07 P1 (GPT 2026-12-16 05:06 PASS WITH CONDITIONS:
C6 local fix accepted, overall CANDIDATE, complete embed
rerun required incl. the c6_embed_sim JSON dependency).
The portable embed subset may lack the stdlib `json`
module. Evidence output must still be real, parseable JSON
-- or a named degradation -- never a fabricated value and
never an import-time crash. This module is a serializer
only (no parser): dict/list/tuple/str/int/float/bool/None.
Non-finite floats and unsupported types raise MiniJsonError
(named) instead of emitting invalid JSON (NaN/Infinity) or
silently stringifying. Output is validated by parsing it
back with the real stdlib json in the full-runtime parent
(c6_embed_sim_test.py). Pure stdlib-free: imports nothing.
"""


class MiniJsonError(ValueError):
    """Named serialization failure; callers degrade named."""


_ESCAPES = {
    '"': '\\"', "\\": "\\\\", "\n": "\\n", "\r": "\\r",
    "\t": "\\t", "\b": "\\b", "\f": "\\f",
}


def _quote(s):
    out = ['"']
    for ch in s:
        esc = _ESCAPES.get(ch)
        if esc is not None:
            out.append(esc)
        elif ord(ch) < 0x20 or 0xD800 <= ord(ch) <= 0xDFFF:
            # control chars and lone surrogates (the latter
            # would fail UTF-8 file write unnamed)
            out.append("\\u%04x" % ord(ch))
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


MAX_DEPTH = 200  # evidence nesting is shallow; deeper input
# is rejected named instead of recursing into RecursionError


def dumps(obj, indent=None, sort_keys=False):
    """Serialize like json.dumps for the supported subset.

    indent=None -> compact; indent=int -> pretty with that
    many spaces (matches json.dumps layout closely enough
    for evidence files; exact byte equality with stdlib is
    NOT claimed). Raises MiniJsonError (named) on unsupported
    types, non-finite floats, non-string keys, circular
    references, or nesting beyond MAX_DEPTH -- never a bare
    RecursionError/TypeError and never a fabricated value.
    BACKEND-08: cycle/depth guards added (GPT 2026-12-16
    05:31 PASS WITH CONDITIONS, C6 CANDIDATE).
    """
    if indent is not None and (not isinstance(indent, int)
                               or isinstance(indent, bool)
                               or indent < 0):
        raise MiniJsonError(
            "indent must be a non-negative int or None, "
            "got %r" % (indent,))
    return _dump(obj, indent, sort_keys, 0, set())


def _dump(obj, indent, sort_keys, level, seen):
    if level > MAX_DEPTH:
        raise MiniJsonError(
            "nesting deeper than MAX_DEPTH=%d; refusing to "
            "recurse unbounded" % MAX_DEPTH)
    if obj is None:
        return "null"
    if obj is True:
        return "true"
    if obj is False:
        return "false"
    if isinstance(obj, str):
        return _quote(obj)
    if isinstance(obj, int):  # bool handled above
        return str(obj)
    if isinstance(obj, float):
        if obj != obj or obj in (float("inf"), float("-inf")):
            raise MiniJsonError(
                "non-finite float %r is not valid JSON; "
                "refusing to fabricate" % (obj,))
        return repr(obj)
    if isinstance(obj, (list, tuple)):
        if id(obj) in seen:
            raise MiniJsonError(
                "circular reference in list/tuple; not "
                "representable in JSON, refusing to recurse")
        seen.add(id(obj))
        try:
            items = [_dump(v, indent, sort_keys, level + 1,
                           seen) for v in obj]
        finally:
            seen.discard(id(obj))
        if not items:
            return "[]"
        if indent is None:
            return "[" + ",".join(items) + "]"
        pad = " " * (indent * (level + 1))
        close_pad = " " * (indent * level)
        return ("[\n" + ",\n".join(pad + i for i in items)
                + "\n" + close_pad + "]")
    if isinstance(obj, dict):
        keys = list(obj.keys())
        for k in keys:
            if not isinstance(k, str):
                raise MiniJsonError(
                    "non-string dict key %r unsupported; "
                    "refusing to stringify silently" % (k,))
        if sort_keys:
            keys.sort()
        if id(obj) in seen:
            raise MiniJsonError(
                "circular reference in dict; not "
                "representable in JSON, refusing to recurse")
        seen.add(id(obj))
        try:
            pairs = [(k, _dump(obj[k], indent, sort_keys,
                               level + 1, seen))
                     for k in keys]
        finally:
            seen.discard(id(obj))
        if not pairs:
            return "{}"
        if indent is None:
            return "{" + ",".join(
                _quote(k) + ":" + v for k, v in pairs) + "}"
        pad = " " * (indent * (level + 1))
        close_pad = " " * (indent * level)
        return ("{\n" + ",\n".join(
            pad + _quote(k) + ": " + v for k, v in pairs)
            + "\n" + close_pad + "}")
    raise MiniJsonError(
        "unsupported type %s; refusing to fabricate a JSON "
        "value" % type(obj).__name__)
