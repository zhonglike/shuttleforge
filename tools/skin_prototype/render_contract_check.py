#!/usr/bin/env python3
"""Skin render contract consistency check (B12-04).

Isolated prototype-side evidence for
docs/design/M7_SKIN_RENDER_CONTRACT.md: the token ->
render-object mapping covers every REQUIRED_TOKEN with
no unmapped extras, default-skin colors parse, and
text/background contrast meets the WCAG AA floor the
contract freezes. NOT engine rendering evidence.
"""
import sys

from skin_prototype import REQUIRED_TOKENS, default_skin

# Mirror of the contract mapping table (section 1).
TOKEN_RENDER_MAP = {
    "palette.background": "UiColor canvas background (linear)",
    "palette.surface": "UiMaterial.tint",
    "palette.text": "text foreground UiColor",
    "palette.accent": "UiMaterial.border_color / focus ring",
    "font.family": "text_layout font family",
    "font.size_body": "body font size px @scale1",
    "layout.corner_radius": "UiMaterial.corner_radius_px",
    "layout.spacing": "anchor layout spacing px @scale1",
}


def parse_hex(color):
    assert isinstance(color, str) and len(color) == 7 \
        and color[0] == "#", f"bad color {color!r}"
    return tuple(int(color[i:i + 2], 16) / 255.0
                 for i in (1, 3, 5))


def luminance(rgb):
    def lin(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = (lin(c) for c in rgb)
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(fg, bg):
    l1, l2 = luminance(fg), luminance(bg)
    hi, lo = max(l1, l2), min(l1, l2)
    return (hi + 0.05) / (lo + 0.05)


def main():
    missing = [t for t in REQUIRED_TOKENS
               if t not in TOKEN_RENDER_MAP]
    extra = [t for t in TOKEN_RENDER_MAP
             if t not in REQUIRED_TOKENS]
    assert not missing, f"unmapped required tokens: {missing}"
    assert not extra, f"mapping has non-contract tokens: {extra}"
    tokens = default_skin()["tokens"]
    colors = {k: parse_hex(tokens[k]) for k in TOKEN_RENDER_MAP
              if k.startswith("palette.")}
    ratio = contrast(colors["palette.text"],
                     colors["palette.background"])
    assert ratio >= 4.5, f"text/background contrast {ratio:.2f} < 4.5"
    print(f"skin render contract check PASS: "
          f"{len(TOKEN_RENDER_MAP)}/{len(REQUIRED_TOKENS)} tokens "
          f"mapped, default text/background contrast "
          f"{ratio:.2f} >= 4.5 (isolated, NOT VERIFIED engine)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
