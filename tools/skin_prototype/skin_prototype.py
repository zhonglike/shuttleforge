#!/usr/bin/env python3
"""Skin runtime carrier isolated prototype (B11-04).

NOT mainline. Models the carrier contract from
docs/design/M7_SKIN_CARRIER_DESIGN.md: load a design
template skin manifest (palette/font/layout tokens),
switch atomically, named rejection on invalid skin
with the current skin retained, fallback to the
built-in default skin on explicit request or when the
active skin file disappears. No rendering: token
resolution only. Status IMPLEMENTED (prototype) /
NOT VERIFIED as engine runtime delivery.
"""
import json

DESIGN_TEMPLATES = ("anime", "modern", "sci_fi", "military",
                    "horror", "retro_pixel", "cinematic_minimal")
REQUIRED_TOKENS = ("palette.background", "palette.surface",
                   "palette.text", "palette.accent",
                   "font.family", "font.size_body",
                   "layout.corner_radius", "layout.spacing")


class SkinError(Exception):
    """Named rejection; message carries the reason."""


def validate_manifest(manifest):
    if not isinstance(manifest, dict):
        raise SkinError("skin manifest not an object")
    if manifest.get("schema") != "wf-skin v1":
        raise SkinError("skin schema/version mismatch")
    design = manifest.get("design_template")
    if design not in DESIGN_TEMPLATES:
        raise SkinError(f"skin design_template unknown: {design}")
    tokens = manifest.get("tokens")
    if not isinstance(tokens, dict):
        raise SkinError("skin tokens missing")
    for key in REQUIRED_TOKENS:
        if key not in tokens:
            raise SkinError(f"skin token missing: {key}")
        value = tokens[key]
        if isinstance(value, (int, float)):
            if value <= 0:
                raise SkinError(f"skin token invalid: {key}")
        elif not isinstance(value, str) or not value:
            raise SkinError(f"skin token invalid: {key}")
    return manifest


def default_skin():
    return validate_manifest({
        "schema": "wf-skin v1",
        "design_template": "modern",
        "tokens": {
            "palette.background": "#101418",
            "palette.surface": "#1a2027",
            "palette.text": "#e8edf2",
            "palette.accent": "#4da3ff",
            "font.family": "MiSans",
            "font.size_body": 14,
            "layout.corner_radius": 8,
            "layout.spacing": 8,
        },
    })


class SkinCarrier:
    """Atomic switch + fallback; invalid load retains
    the active skin (no half-commit)."""

    def __init__(self):
        self._active = default_skin()
        self._source = "<builtin-default>"
        self.fallback_count = 0

    @property
    def design_template(self):
        return self._active["design_template"]

    @property
    def source(self):
        return self._source

    def token(self, key):
        if key not in self._active["tokens"]:
            raise SkinError(f"skin token unknown: {key}")
        return self._active["tokens"][key]

    def load_text(self, text, source="<memory>"):
        try:
            manifest = json.loads(text)
        except (ValueError, TypeError) as exc:
            raise SkinError(f"skin manifest parse error: {exc}")
        validate_manifest(manifest)  # raises before commit
        self._active = manifest
        self._source = source
        return self.design_template

    def load_file(self, path):
        try:
            with open(path, encoding="utf-8") as fh:
                text = fh.read()
        except OSError as exc:
            raise SkinError(f"skin file unreadable: {path}: {exc}")
        return self.load_text(text, source=path)

    def fallback_to_default(self, reason):
        self._active = default_skin()
        self._source = "<builtin-default>"
        self.fallback_count += 1
        return f"fallback to default skin: {reason}"
