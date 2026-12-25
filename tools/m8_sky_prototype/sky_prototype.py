#!/usr/bin/env python3
"""M8 SKY isolated prototype (B9-08) — NOT mainline.

Scope: solar position (NOAA low-precision algorithm,
~0.01 deg class) + single-scattering Rayleigh/Mie
approximation for sky color at a view direction.
Isolated under tools/; no engine headers, no default
path, no GPU. Status: IMPLEMENTED (prototype) /
NOT VERIFIED against reference ephemeris or measured
sky radiance. Do not cite as M8 delivery.
"""
import math
from datetime import datetime, timezone

# Rayleigh scattering coefficients at sea level (1/m),
# standard values for 680/550/440 nm.
BETA_R = (5.8e-6, 13.5e-6, 33.1e-6)
BETA_M = 21e-6  # Mie, wavelength-independent approx
RAYLEIGH_SCALE_H = 8000.0
MIE_SCALE_H = 1200.0


def solar_position(dt_utc, lat_deg, lon_deg):
    """Return (elevation_deg, azimuth_deg from north)."""
    if dt_utc.tzinfo is None:
        dt_utc = dt_utc.replace(tzinfo=timezone.utc)
    # Julian day / century (NOAA worksheet formulation).
    jd = dt_utc.timestamp() / 86400.0 + 2440587.5
    t = (jd - 2451545.0) / 36525.0
    geom_long = (280.46646 + t * (36000.76983 + 0.0003032 * t)) % 360.0
    geom_anom = 357.52911 + t * (35999.05029 - 0.0001537 * t)
    ecc = 0.016708634 - t * (0.000042037 + 0.0000001267 * t)
    anom_r = math.radians(geom_anom)
    eq_ctr = (math.sin(anom_r) * (1.914602 - t * (0.004817 + 0.000014 * t))
              + math.sin(2 * anom_r) * (0.019993 - 0.000101 * t)
              + math.sin(3 * anom_r) * 0.000289)
    true_long = geom_long + eq_ctr
    omega = 125.04 - 1934.136 * t
    app_long = true_long - 0.00569 - 0.00478 * math.sin(math.radians(omega))
    mean_obliq = 23 + (26 + (21.448 - t * (46.815 + t * (0.00059 - t * 0.001813))) / 60) / 60
    obliq = mean_obliq + 0.00256 * math.cos(math.radians(omega))
    decl = math.degrees(math.asin(
        math.sin(math.radians(obliq)) * math.sin(math.radians(app_long))))
    var_y = math.tan(math.radians(obliq / 2)) ** 2
    eq_time = 4 * math.degrees(
        var_y * math.sin(2 * math.radians(geom_long))
        - 2 * ecc * math.sin(anom_r)
        + 4 * ecc * var_y * math.sin(anom_r) * math.cos(2 * math.radians(geom_long))
        - 0.5 * var_y ** 2 * math.sin(4 * math.radians(geom_long))
        - 1.25 * ecc ** 2 * math.sin(2 * anom_r))  # minutes
    minutes = dt_utc.hour * 60 + dt_utc.minute + dt_utc.second / 60.0
    true_solar_min = (minutes + eq_time + 4 * lon_deg) % 1440.0
    hour_angle = true_solar_min / 4.0 - 180.0
    if hour_angle < -180.0:
        hour_angle += 360.0
    lat_r, decl_r, ha_r = map(math.radians, (lat_deg, decl, hour_angle))
    cos_zen = (math.sin(lat_r) * math.sin(decl_r)
               + math.cos(lat_r) * math.cos(decl_r) * math.cos(ha_r))
    zenith = math.degrees(math.acos(max(-1.0, min(1.0, cos_zen))))
    elevation = 90.0 - zenith
    # Azimuth (clockwise from north), NOAA formulation.
    denom = math.cos(lat_r) * math.sin(math.radians(zenith))
    if abs(denom) < 1e-9:
        azimuth = 180.0
    else:
        cos_az = ((math.sin(lat_r) * math.cos(math.radians(zenith))
                   - math.sin(decl_r)) / denom)
        az = math.degrees(math.acos(max(-1.0, min(1.0, cos_az))))
        azimuth = (az + 180.0) % 360.0 if hour_angle > 0 else (540.0 - az) % 360.0
    return elevation, azimuth


def _optical_depth(cos_zenith, scale_h):
    # Chapman-like approximation; clamp near horizon.
    mu = max(cos_zenith, 0.01)
    return scale_h / mu


def sky_radiance_approx(sun_elev_deg, view_elev_deg, azimuth_diff_deg,
                        altitude_m=0.0, turbidity=1.0):
    """Relative RGB radiance (arbitrary units, sun=~1).

    Single scattering only; no multiple scattering, no
    ground albedo, no ozone. Prototype-grade.
    """
    sun_mu = math.sin(math.radians(sun_elev_deg))
    view_mu = math.sin(math.radians(view_elev_deg))
    if sun_mu <= -0.02:
        return (0.0, 0.0, 0.0)  # night (twilight not modeled)
    cos_theta = (sun_mu * view_mu + math.cos(math.radians(sun_elev_deg))
                 * math.cos(math.radians(view_elev_deg))
                 * math.cos(math.radians(azimuth_diff_deg)))
    phase_r = 3.0 / (16.0 * math.pi) * (1.0 + cos_theta ** 2)
    g = 0.76
    phase_m = (1 - g * g) / (4 * math.pi * (1 + g * g - 2 * g * cos_theta) ** 1.5)
    out = []
    for beta_r in BETA_R:
        tau_sun = (beta_r * _optical_depth(sun_mu, RAYLEIGH_SCALE_H)
                   + BETA_M * turbidity * _optical_depth(sun_mu, MIE_SCALE_H))
        tau_view = (beta_r * _optical_depth(view_mu, RAYLEIGH_SCALE_H)
                    + BETA_M * turbidity * _optical_depth(view_mu, MIE_SCALE_H))
        att = math.exp(-min(tau_sun + tau_view, 60.0))
        scatter = (beta_r * phase_r * RAYLEIGH_SCALE_H
                   + BETA_M * turbidity * phase_m * MIE_SCALE_H)
        out.append(scatter * att * max(sun_mu, 0.0) * 40.0)
    return tuple(out)


if __name__ == "__main__":
    # Dalian (owner region) sample, labeled prototype output.
    for hour in (0, 4, 8, 12):
        dt = datetime(2026, 12, 12, hour, 0, tzinfo=timezone.utc)
        elev, az = solar_position(dt, 38.9, 121.6)
        rgb = sky_radiance_approx(elev, 30.0, 90.0)
        print(f"utc={hour:02d}:00 sun_elev={elev:.2f} az={az:.2f} "
              f"sky_rgb=({rgb[0]:.4f},{rgb[1]:.4f},{rgb[2]:.4f}) "
              f"[prototype, NOT VERIFIED]")
