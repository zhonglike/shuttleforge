#!/usr/bin/env python3
"""M8 OCEAN+ATMOSPHERE isolated prototype — NOT mainline.

Extends tools/m8_sky_prototype (solar position + Rayleigh/Mie)
with CPU reference math intended to become shader contracts:
Gerstner wave sum (displacement+analytic normal), Schlick
Fresnel for water (IOR 1.333), Beer-Lambert atmosphere
transmittance, and a sun-glitter lobe approximation.
Pure stdlib, deterministic, no GPU. Status: IMPLEMENTED
(prototype) / NOT VERIFIED against measured ocean radiance,
FFT spectrum reference, or real hardware. Do not cite as
M8 delivery; mainline admission requires GPT adjudication.
"""
import math

WATER_IOR = 1.333
F0_WATER = ((1.0 - WATER_IOR) / (1.0 + WATER_IOR)) ** 2  # ~0.0204


def gerstner_waves(x, z, t, waves):
    """Sum of Gerstner waves.

    waves: iterable of (dir_x, dir_z, wavelength_m, amplitude_m,
    steepness 0..1, speed_m_s). Returns (dx, dy, dz, nx, ny, nz):
    displaced offset from (x, 0, z) and unit surface normal.
    Steepness is clamped so sum(steepness) <= 1 per wave count
    convention (Q = steepness / (k*A*N)) to avoid loop-over.
    """
    waves = list(waves)
    if not waves:
        return (0.0, 0.0, 0.0, 0.0, 1.0, 0.0)
    dx = dy = dz = 0.0
    # Tangent accumulators for analytic normal.
    tx_x = tx_y = tx_z = 0.0
    tz_x = tz_y = tz_z = 0.0
    n = len(waves)
    for dir_x, dir_z, wavelength, amp, steep, speed in waves:
        if wavelength <= 0 or amp < 0:
            raise ValueError("wavelength>0 and amplitude>=0 required")
        norm = math.hypot(dir_x, dir_z)
        if norm == 0:
            raise ValueError("wave direction must be non-zero")
        dir_x, dir_z = dir_x / norm, dir_z / norm
        k = 2.0 * math.pi / wavelength
        omega = speed * k
        phase = k * (dir_x * x + dir_z * z) - omega * t
        s, c = math.sin(phase), math.cos(phase)
        q = min(max(steep, 0.0), 1.0) / (k * amp * n) if amp > 0 else 0.0
        dx += q * amp * dir_x * c
        dz += q * amp * dir_z * c
        dy += amp * s
        wa = k * amp
        tx_x += -q * dir_x * dir_x * wa * s
        tx_z += -q * dir_x * dir_z * wa * s
        tx_y += dir_x * wa * c
        tz_x += -q * dir_x * dir_z * wa * s
        tz_z += -q * dir_z * dir_z * wa * s
        tz_y += dir_z * wa * c
    # Tangents of displaced surface w.r.t. x and z.
    tan_x = (1.0 + tx_x, tx_y, tx_z)
    tan_z = (tz_x, tz_y, 1.0 + tz_z)
    # normal = tan_z x tan_x (upward for flat surface)
    nx = tan_z[1] * tan_x[2] - tan_z[2] * tan_x[1]
    ny = tan_z[2] * tan_x[0] - tan_z[0] * tan_x[2]
    nz = tan_z[0] * tan_x[1] - tan_z[1] * tan_x[0]
    ln = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
    return (dx, dy, dz, nx / ln, ny / ln, nz / ln)


def fresnel_schlick(cos_theta, f0=F0_WATER):
    """Schlick Fresnel reflectance; cos_theta clamped to [0,1]."""
    c = min(max(cos_theta, 0.0), 1.0)
    return f0 + (1.0 - f0) * (1.0 - c) ** 5


def atmosphere_transmittance(distance_m, beta=(5.8e-6, 13.5e-6, 33.1e-6),
                             mie_beta=21e-6, mie_g=0.76):
    """Beer-Lambert per-channel transmittance over a path.

    beta: Rayleigh coefficients (1/m) RGB, matching
    m8_sky_prototype. Mie added wavelength-independent.
    mie_g kept for phase-function contract parity (unused in
    extinction). Returns (r, g, b) each in (0, 1].
    """
    if distance_m < 0:
        raise ValueError("distance must be >= 0")
    return tuple(math.exp(-(b + mie_beta) * distance_m) for b in beta)


def mie_phase(cos_theta, g=0.76):
    """Henyey-Greenstein phase function (normalized-ish lobe)."""
    g2 = g * g
    denom = (1.0 + g2 - 2.0 * g * cos_theta) ** 1.5
    return (1.0 - g2) / (4.0 * math.pi * denom)


def sun_glitter(normal, view_dir, sun_dir, roughness=0.08):
    """Blinn-Phong style glitter lobe (CPU reference only).

    All dirs unit, pointing away from surface (view/sun).
    Returns non-negative scalar; roughness in (0, 1].
    """
    if not (0.0 < roughness <= 1.0):
        raise ValueError("roughness in (0,1]")
    hx = view_dir[0] + sun_dir[0]
    hy = view_dir[1] + sun_dir[1]
    hz = view_dir[2] + sun_dir[2]
    ln = math.sqrt(hx * hx + hy * hy + hz * hz)
    if ln == 0:
        return 0.0
    ndh = max(0.0, (normal[0] * hx + normal[1] * hy + normal[2] * hz) / ln)
    exponent = 2.0 / (roughness * roughness) - 2.0
    return ndh ** max(exponent, 1.0)


def ocean_shade_reference(x, z, t, waves, view_dir, sun_dir,
                          deep_color=(0.01, 0.05, 0.09),
                          sky_color=(0.35, 0.55, 0.85)):
    """Compose displacement + Fresnel sky reflection + glitter.

    Returns dict with offset, normal, fresnel, color (linear,
    unclamped). CPU reference for future shader parity tests;
    not a renderer.
    """
    dx, dy, dz, nx, ny, nz = gerstner_waves(x, z, t, waves)
    cos_theta = max(0.0, nx * view_dir[0] + ny * view_dir[1] + nz * view_dir[2])
    f = fresnel_schlick(cos_theta)
    g = sun_glitter((nx, ny, nz), view_dir, sun_dir)
    color = tuple(deep_color[i] * (1.0 - f) + sky_color[i] * f + g
                  for i in range(3))
    return {"offset": (dx, dy, dz), "normal": (nx, ny, nz),
            "fresnel": f, "glitter": g, "color": color}
