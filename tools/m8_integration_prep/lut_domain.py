#!/usr/bin/env python3
"""LUT declared-domain enforcement (GPT 2026-12-16 03:09
PASS WITH CONDITIONS: LUT production freeze deferred;
out-of-domain behaviour must be rejection, not silent
clamp extrapolation).

Declared domain: sun [-2,60], view [0,90], az [0,180]
(degrees, bounds inclusive).

New semantics live in Lut3DDomainChecked ONLY. The legacy
Lut3DZenith / Lut3D classes keep their old behaviour
(view>=90 canonical, view<0 and az clamped, sun/view
bracket-clamped) so prior evidence stays reproducible;
nothing here modifies them.

Lut3DDomainChecked.sample(sun, view, az):
- in-domain: identical value to Lut3DZenith (view=90 is
  in-domain and returns the canonical az-independent row).
- out-of-domain on ANY axis (sun/view/az), including
  view>90: raises LutDomainError, code
  LUT_INPUT_OUT_OF_DOMAIN. No silent clamping.
- NaN/Inf on any axis: same named error (non-finite input
  is never clampable).
Explicit opt-in clamping:
- sample(sun, view, az, clamp=True) -> (value, clamped,
  clamped_axes): clamps finite out-of-domain inputs to the
  domain edge and reports observably that it did so.
  NaN/Inf still raise.
- sample_clamped(...) is the same explicit path.
Clamped results must never be counted in in-domain
accuracy statistics (see test_lut_domain.py demo).
CPU reference, NOT FROZEN, NOT VERIFIED."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_zenith import Lut3DZenith  # noqa

DOMAIN = {"sun": (-2.0, 60.0), "view": (0.0, 90.0),
          "az": (0.0, 180.0)}
ERROR_CODE = "LUT_INPUT_OUT_OF_DOMAIN"


class LutDomainError(ValueError):
    """Named error for LUT input outside the declared domain
    (including NaN/Inf). Carries machine-readable code and
    the offending axes; never a silent clamp."""

    code = ERROR_CODE

    def __init__(self, sun, view, az, violations):
        self.inputs = {"sun": sun, "view": view, "az": az}
        self.violations = tuple(violations)
        super().__init__(
            "%s: sun=%r view=%r az=%r violations=%s "
            "declared domain sun[-2,60] view[0,90] az[0,180]"
            % (ERROR_CODE, sun, view, az,
               ",".join(self.violations)))


def domain_violations(sun, view, az):
    """Return tuple of violation tags, empty iff in-domain.
    Non-finite values are tagged '<axis>_non_finite'."""
    out = []
    for name, x in (("sun", sun), ("view", view), ("az", az)):
        if not isinstance(x, (int, float)) or not math.isfinite(x):
            out.append(name + "_non_finite")
            continue
        lo, hi = DOMAIN[name]
        if x < lo:
            out.append(name + "_below_domain")
        elif x > hi:
            out.append(name + "_above_domain")
    return tuple(out)


class Lut3DDomainChecked(Lut3DZenith):
    """Lut3DZenith sampling with declared-domain rejection.
    Build with ZENITH_VIEWS and the chosen azimuth planes
    (e.g. scheme B, or B+18.75/26.25 repair candidate)."""

    def sample(self, sun, view, az, clamp=False):
        """Strict by default: out-of-domain raises
        LutDomainError (LUT_INPUT_OUT_OF_DOMAIN).
        clamp=True is the explicit opt-in: returns
        (value, clamped_flag, clamped_axes) instead of the
        bare value, so clamping is always observable.
        NaN/Inf raise under both modes."""
        if clamp:
            return self.sample_clamped(sun, view, az)
        violations = domain_violations(sun, view, az)
        if violations:
            raise LutDomainError(sun, view, az, violations)
        return super().sample(sun, view, az)

    def sample_clamped(self, sun, view, az):
        """Explicit clamping path. Returns (value, clamped,
        clamped_axes). Finite out-of-domain inputs are
        clamped to the nearest domain edge (view>90 clamps
        to the canonical zenith row); in-domain inputs
        return clamped=False. NaN/Inf raise LutDomainError:
        non-finite input has no meaningful clamp."""
        violations = domain_violations(sun, view, az)
        if any(v.endswith("_non_finite") for v in violations):
            raise LutDomainError(sun, view, az, violations)
        clamped_axes = tuple(sorted(
            {v.split("_")[0] for v in violations}))
        cs = min(max(sun, DOMAIN["sun"][0]), DOMAIN["sun"][1])
        cv = min(max(view, DOMAIN["view"][0]), DOMAIN["view"][1])
        ca = min(max(az, DOMAIN["az"][0]), DOMAIN["az"][1])
        value = super().sample(cs, cv, ca)
        return value, bool(clamped_axes), clamped_axes
