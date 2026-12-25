// WEFTFORGE physics: narrowphase & contact generation
// (WF-M5-004). Geometry algorithms are implemented from primary
// references (Ericson, Real-Time Collision Detection; Catto,
// Box2D/GDC contact generation; Gilbert-Johnson-Keerthi 1988;
// van den Bergen, Collision Detection in Interactive 3D
// Environments) — no third-party source. This file holds the
// Phase A core pairs, manifold post-processing, the step engine,
// and query dispatch; Phase B convex/mesh/compound machinery
// lives in narrowphase_convex.cpp behind narrowphase_internal.h.

#include "weftforge/physics/narrowphase.h"

#include "narrowphase_internal.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <new>
#include <unordered_map>
#include <utility>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/physics_region.h"

namespace wf::physics {

namespace detail_np {

bool finite_vec(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bool finite_quat(const Quat& q) {
  return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
         std::isfinite(q.w);
}

Quat quat_conjugate(const Quat& q) { return Quat{-q.x, -q.y, -q.z, q.w}; }

// Rotates by the inverse of a (normalized) quaternion.
Vec3 rotate_inv(const Quat& q, const Vec3& v) { return quat_conjugate(q).rotate(v); }

Vec3 to_shape_local(const ShapeInstance& inst, const Vec3& p) {
  return rotate_inv(inst.orientation, p - inst.position);
}

// Double-precision anchor recomputation (WF-M5-007 P3,
// TD-M5-007-01): shape-local anchor from the double world point
// and double body/sub-shape transforms. The float anchor path
// quantizes at shape-local magnitude (ulp ~3e-5 m for a 500 m
// terrain), which the solver's friction torque arms amplify;
// this path keeps the anchor exact to double rounding.
std::array<double, 3> rotate_inv_d(const Quat& q, const std::array<double, 3>& v) {
  const double x = -static_cast<double>(q.x), y = -static_cast<double>(q.y),
               z = -static_cast<double>(q.z), w = static_cast<double>(q.w);
  const double n = std::sqrt(x * x + y * y + z * z + w * w);
  const double ix = x / n, iy = y / n, iz = z / n, iw = w / n;
  // v' = v + 2w (q x v) + 2 q x (q x v)
  const double cx = iy * v[2] - iz * v[1];
  const double cy = iz * v[0] - ix * v[2];
  const double cz = ix * v[1] - iy * v[0];
  const double ccx = iy * cz - iz * cy;
  const double ccy = iz * cx - ix * cz;
  const double ccz = ix * cy - iy * cx;
  return {v[0] + 2.0 * iw * cx + 2.0 * ccx, v[1] + 2.0 * iw * cy + 2.0 * ccy,
          v[2] + 2.0 * iw * cz + 2.0 * ccz};
}

std::array<double, 3> rotate_d(const Quat& q, const std::array<double, 3>& v) {
  return rotate_inv_d(Quat{-q.x, -q.y, -q.z, q.w}, v);
}

std::array<double, 3> anchor_double(const NarrowphaseBodyInput& body,
                                    std::uint32_t sub_shape,
                                    const world::WorldPosition& point) {
  std::array<double, 3> origin{body.position.x, body.position.y, body.position.z};
  Quat orientation = body.orientation;
  // sub_shape encoding: child index + 1 (0 = not a compound child).
  if (body.cooked != nullptr && body.cooked->kind == ShapeKind::Compound &&
      sub_shape >= 1 && sub_shape - 1 < body.cooked->children.size()) {
    const CookedCompoundChild& child = body.cooked->children[sub_shape - 1];
    const std::array<double, 3> offset = rotate_d(
        orientation, {child.position.x, child.position.y, child.position.z});
    origin = {origin[0] + offset[0], origin[1] + offset[1], origin[2] + offset[2]};
    orientation = (orientation * child.orientation).normalized();
  }
  const std::array<double, 3> rel{point.x - origin[0], point.y - origin[1],
                                  point.z - origin[2]};
  return rotate_inv_d(orientation, rel);
}

Vec3 to_frame(const ShapeInstance& inst, const Vec3& local) {
  return inst.position + inst.orientation.rotate(local);
}

// Deterministic unit vector perpendicular to `dir` (dir assumed
// non-zero): crosses with the least-aligned coordinate axis.
Vec3 any_perpendicular(const Vec3& dir) {
  const Vec3 d = dir.normalized();
  const float ax = std::fabs(d.x), ay = std::fabs(d.y), az = std::fabs(d.z);
  Vec3 axis{1.0f, 0.0f, 0.0f};
  if (ay <= ax && ay <= az) axis = Vec3{0.0f, 1.0f, 0.0f};
  if (az <= ax && az <= ay) axis = Vec3{0.0f, 0.0f, 1.0f};
  return d.cross(axis).normalized();
}

// Closest point on segment [a,b] to p; returns parameter t in [0,1].
float closest_point_segment(const Vec3& p, const Vec3& a, const Vec3& b,
                            Vec3& closest) {
  const Vec3 ab = b - a;
  const float len2 = ab.dot(ab);
  float t = 0.0f;
  if (len2 > 0.0f) t = std::clamp((p - a).dot(ab) / len2, 0.0f, 1.0f);
  closest = a + ab * t;
  return t;
}

// Segment-segment closest points (Ericson 5.1.9). Returns squared
// distance; s/t are the parameters on [p1,q1] / [p2,q2].
float segment_segment_closest(const Vec3& p1, const Vec3& q1, const Vec3& p2,
                              const Vec3& q2, float& s, float& t, Vec3& c1,
                              Vec3& c2) {
  const Vec3 d1 = q1 - p1;
  const Vec3 d2 = q2 - p2;
  const Vec3 r = p1 - p2;
  const float a = d1.dot(d1);
  const float e = d2.dot(d2);
  const float f = d2.dot(r);
  const float eps = 1e-12f;
  if (a <= eps && e <= eps) {
    s = 0.0f;
    t = 0.0f;
  } else if (a <= eps) {
    s = 0.0f;
    t = std::clamp(f / e, 0.0f, 1.0f);
  } else {
    const float c = d1.dot(r);
    if (e <= eps) {
      t = 0.0f;
      s = std::clamp(-c / a, 0.0f, 1.0f);
    } else {
      const float b = d1.dot(d2);
      const float denom = a * e - b * b;
      s = denom > eps ? std::clamp((b * f - c * e) / denom, 0.0f, 1.0f) : 0.0f;
      t = (b * s + f) / e;
      if (t < 0.0f) {
        t = 0.0f;
        s = std::clamp(-c / a, 0.0f, 1.0f);
      } else if (t > 1.0f) {
        t = 1.0f;
        s = std::clamp((b - c) / a, 0.0f, 1.0f);
      }
    }
  }
  c1 = p1 + d1 * s;
  c2 = p2 + d2 * t;
  const Vec3 diff = c1 - c2;
  return diff.dot(diff);
}

std::uint32_t capsule_feature(float t, double endpoint_eps) {
  if (t <= static_cast<float>(endpoint_eps)) return kCapsuleFeatureCapNegY;
  if (t >= 1.0f - static_cast<float>(endpoint_eps)) return kCapsuleFeatureCapPosY;
  return kCapsuleFeatureSide;
}

float comp(const Vec3& v, int axis) { return axis == 0 ? v.x : (axis == 1 ? v.y : v.z); }
void set_comp(Vec3& v, int axis, float value) {
  if (axis == 0) v.x = value;
  if (axis == 1) v.y = value;
  if (axis == 2) v.z = value;
}
Vec3 axis_vec(int axis) {
  Vec3 v{};
  set_comp(v, axis, 1.0f);
  return v;
}

// Box vertex local position; index bits x=1,y=2,z=4 (1 = +half).
Vec3 box_vertex_local(std::uint32_t index, const Vec3& half) {
  return Vec3{(index & 1u) ? half.x : -half.x, (index & 2u) ? half.y : -half.y,
              (index & 4u) ? half.z : -half.z};
}

// Edge feature index for the box edge parallel to `axis` whose
// other two coordinates have signs su (lower other axis) / sv.
std::uint32_t box_edge_feature(int axis, bool su, bool sv) {
  return kBoxFeatureEdgeBase + static_cast<std::uint32_t>(axis) * 4u +
         (su ? 2u : 0u) + (sv ? 1u : 0u);
}

// Edge feature between two box vertices differing in exactly one bit.
std::uint32_t box_edge_feature_between(std::uint32_t v0, std::uint32_t v1) {
  const std::uint32_t diff = v0 ^ v1;
  const int axis = (diff & 1u) ? 0 : ((diff & 2u) ? 1 : 2);
  const int u = (axis + 1) % 3;
  const int v = (axis + 2) % 3;
  const bool su = (v0 & (1u << u)) != 0;
  const bool sv = (v0 & (1u << v)) != 0;
  // su/sv must follow (lower other axis, higher other axis) order.
  const int lo = std::min(u, v), hi = std::max(u, v);
  const bool slo = (v0 & (1u << lo)) != 0;
  const bool shi = (v0 & (1u << hi)) != 0;
  (void)su;
  (void)sv;
  return box_edge_feature(axis, slo, shi);
}

std::uint32_t box_face_feature(int axis, bool positive) {
  return kBoxFeatureFaceBase + static_cast<std::uint32_t>(axis) * 2u +
         (positive ? 0u : 1u);
}

// Classifies a box-local surface point as vertex/edge/face feature.
std::uint32_t classify_box_feature(const Vec3& local, const Vec3& half) {
  const float tol = 1e-4f;
  bool at[3];
  int count = 0;
  for (int i = 0; i < 3; ++i) {
    at[i] = std::fabs(std::fabs(comp(local, i)) - comp(half, i)) <= tol;
    if (at[i]) ++count;
  }
  if (count >= 3) {
    std::uint32_t idx = 0;
    for (int i = 0; i < 3; ++i) {
      if (comp(local, i) > 0.0f) idx |= (1u << i);
    }
    return kBoxFeatureVertexBase + idx;
  }
  if (count == 2) {
    int axis = 0;
    for (int i = 0; i < 3; ++i) {
      if (!at[i]) axis = i;
    }
    const int lo = (axis == 0) ? 1 : 0;
    const int hi = (axis == 2) ? 1 : 2;
    return box_edge_feature(axis, comp(local, lo) > 0.0f, comp(local, hi) > 0.0f);
  }
  if (count == 1) {
    for (int i = 0; i < 3; ++i) {
      if (at[i]) return box_face_feature(i, comp(local, i) > 0.0f);
    }
  }
  // Interior point (should not happen for surface witnesses):
  // classify by the nearest face.
  int best = 0;
  float best_dist = kInf;
  for (int i = 0; i < 3; ++i) {
    const float d = comp(half, i) - std::fabs(comp(local, i));
    if (d < best_dist) {
      best_dist = d;
      best = i;
    }
  }
  return box_face_feature(best, comp(local, best) > 0.0f);
}

// Closest point on/in a box (local frame). When p is inside,
// `inside` is true and exit_axis/exit_sign/exit_dist describe the
// cheapest exit face.
Vec3 closest_point_box_local(const Vec3& p, const Vec3& half, bool& inside,
                             int& exit_axis, float& exit_sign, float& exit_dist) {
  Vec3 closest{std::clamp(p.x, -half.x, half.x), std::clamp(p.y, -half.y, half.y),
               std::clamp(p.z, -half.z, half.z)};
  inside = (closest.x == p.x && closest.y == p.y && closest.z == p.z);
  exit_axis = 0;
  exit_sign = 1.0f;
  exit_dist = kInf;
  if (inside) {
    for (int i = 0; i < 3; ++i) {
      const float d = comp(half, i) - std::fabs(comp(p, i));
      if (d < exit_dist) {
        exit_dist = d;
        exit_axis = i;
        exit_sign = comp(p, i) >= 0.0f ? 1.0f : -1.0f;
      }
    }
  }
  return closest;
}

void capsule_segment(const ShapeInstance& inst, Vec3& a, Vec3& b) {
  const float hh = inst.shape->half_height;
  a = to_frame(inst, Vec3{0.0f, -hh, 0.0f});
  b = to_frame(inst, Vec3{0.0f, hh, 0.0f});
}

void plane_world(const ShapeInstance& inst, Vec3& normal, float& offset) {
  normal = inst.orientation.rotate(inst.shape->plane_normal).normalized();
  offset = inst.shape->plane_offset + normal.dot(inst.position);
}

// RawPair is defined in narrowphase_internal.h (shared with
// narrowphase_convex.cpp).

RawPair fail(NarrowphaseOutcome outcome, std::string message) {
  RawPair r;
  r.outcome = outcome;
  r.message = std::move(message);
  return r;
}

LocalContactPoint make_point(const Vec3& pos, const Vec3& normal, float separation,
                             const Vec3& anchor_a, const Vec3& anchor_b,
                             std::uint32_t feature_a, std::uint32_t feature_b,
                             std::uint32_t sub_a, std::uint32_t sub_b) {
  LocalContactPoint p;
  p.position = pos;
  p.normal = normal;
  p.separation = separation;
  p.penetration_depth = separation < 0.0f ? -separation : 0.0f;
  p.anchor_a = anchor_a;
  p.anchor_b = anchor_b;
  p.feature_id = make_feature_id(feature_a, feature_b);
  p.sub_shape_a = sub_a;
  p.sub_shape_b = sub_b;
  return p;
}

// Flips a raw result computed as (B,A) into (A,B) semantics.
RawPair flipped(RawPair r) {
  r.normal = -r.normal;
  for (LocalContactPoint& p : r.points) {
    p.normal = -p.normal;
    std::swap(p.anchor_a, p.anchor_b);
    std::swap(p.sub_shape_a, p.sub_shape_b);
    p.feature_id = make_feature_id(feature_id_b(p.feature_id),
                                   feature_id_a(p.feature_id));
  }
  return r;
}

}  // namespace detail_np

namespace {

using namespace detail_np;

// --- Core pair strategies (normal = first -> second) ------------------------

RawPair sphere_sphere(const ShapeInstance& a, const ShapeInstance& b,
                      const NarrowphaseConfig& cfg) {
  RawPair r;
  const float ra = a.shape->radius;
  const float rb = b.shape->radius;
  const Vec3 d = b.position - a.position;
  const float dist = d.length();
  r.separation = dist - (ra + rb);
  if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
  Vec3 n = dist > 1e-12f ? d * (1.0f / dist) : Vec3{1.0f, 0.0f, 0.0f};
  r.normal = n;
  r.outcome = NarrowphaseOutcome::Contact;
  const Vec3 pa = a.position + n * ra;
  const Vec3 pb = b.position - n * rb;
  const Vec3 pos = (pa + pb) * 0.5f;
  r.points.push_back(make_point(pos, n, r.separation, to_shape_local(a, pa),
                                to_shape_local(b, pb), 0, 0, a.sub_shape, b.sub_shape));
  return r;
}

RawPair sphere_plane(const ShapeInstance& s, const ShapeInstance& p,
                     const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 n;
  float off = 0.0f;
  plane_world(p, n, off);
  const float r_s = s.shape->radius;
  const float dist_c = n.dot(s.position) - off;
  r.separation = dist_c - r_s;
  if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
  r.normal = -n;  // sphere -> plane
  r.outcome = NarrowphaseOutcome::Contact;
  const Vec3 pos = s.position - n * r_s;
  r.points.push_back(make_point(pos, r.normal, r.separation, to_shape_local(s, pos),
                                to_shape_local(p, pos), 0, 0, s.sub_shape, p.sub_shape));
  return r;
}

RawPair sphere_box(const ShapeInstance& s, const ShapeInstance& b,
                   const NarrowphaseConfig& cfg) {
  RawPair r;
  const Vec3 half = b.shape->half_extents;
  const Vec3 cl = to_shape_local(b, s.position);
  bool inside = false;
  int exit_axis = 0;
  float exit_sign = 1.0f;
  float exit_dist = 0.0f;
  const Vec3 closest_local =
      closest_point_box_local(cl, half, inside, exit_axis, exit_sign, exit_dist);
  const float r_s = s.shape->radius;
  if (!inside) {
    const Vec3 dvec_local = cl - closest_local;
    const float dist = dvec_local.length();
    r.separation = dist - r_s;
    if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
    const Vec3 dvec_world = b.orientation.rotate(dvec_local);
    r.normal = dvec_world * (-1.0f / dist);  // sphere -> box
    r.outcome = NarrowphaseOutcome::Contact;
    const Vec3 box_point = to_frame(b, closest_local);
    const Vec3 sphere_point = s.position + r.normal * r_s;
    const Vec3 pos = (box_point + sphere_point) * 0.5f;
    r.points.push_back(make_point(pos, r.normal, r.separation,
                                  to_shape_local(s, sphere_point), closest_local, 0,
                                  classify_box_feature(closest_local, half),
                                  s.sub_shape, b.sub_shape));
    return r;
  }
  // Center inside the box: penetration = exit distance + radius.
  r.separation = -(exit_dist + r_s);
  const Vec3 exit_local = axis_vec(exit_axis) * exit_sign;
  const Vec3 exit_world = b.orientation.rotate(exit_local);
  r.normal = -exit_world;  // sphere -> box
  r.outcome = NarrowphaseOutcome::Contact;
  Vec3 surface_local = cl;
  set_comp(surface_local, exit_axis, exit_sign * comp(half, exit_axis));
  const Vec3 box_point = to_frame(b, surface_local);
  const Vec3 sphere_point = s.position + exit_world * r_s;
  const Vec3 pos = (box_point + sphere_point) * 0.5f;
  r.points.push_back(make_point(pos, r.normal, r.separation,
                                to_shape_local(s, sphere_point), surface_local, 0,
                                box_face_feature(exit_axis, exit_sign > 0.0f),
                                s.sub_shape, b.sub_shape));
  return r;
}

RawPair sphere_capsule(const ShapeInstance& s, const ShapeInstance& c,
                       const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 a, b;
  capsule_segment(c, a, b);
  Vec3 closest;
  const float t = closest_point_segment(s.position, a, b, closest);
  const Vec3 dvec = closest - s.position;
  const float dist = dvec.length();
  const float r_sum = s.shape->radius + c.shape->radius;
  r.separation = dist - r_sum;
  if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
  Vec3 n;
  if (dist > 1e-12f) {
    n = dvec * (1.0f / dist);
  } else {
    n = any_perpendicular(b - a);
  }
  r.normal = n;  // sphere -> capsule
  r.outcome = NarrowphaseOutcome::Contact;
  const Vec3 sphere_point = s.position + n * s.shape->radius;
  const Vec3 capsule_point = closest - n * c.shape->radius;
  const Vec3 pos = (sphere_point + capsule_point) * 0.5f;
  r.points.push_back(make_point(pos, n, r.separation, to_shape_local(s, sphere_point),
                                to_shape_local(c, capsule_point), 0,
                                capsule_feature(t, cfg.feature_endpoint_epsilon),
                                s.sub_shape, c.sub_shape));
  return r;
}

RawPair capsule_plane(const ShapeInstance& c, const ShapeInstance& p,
                      const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 n;
  float off = 0.0f;
  plane_world(p, n, off);
  Vec3 a, b;
  capsule_segment(c, a, b);
  const float r_c = c.shape->radius;
  const float da = n.dot(a) - off;
  const float db = n.dot(b) - off;
  r.separation = std::min(da, db) - r_c;
  if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
  r.normal = -n;  // capsule -> plane
  r.outcome = NarrowphaseOutcome::Contact;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  auto add_endpoint = [&](const Vec3& e, float d, std::uint32_t feature) {
    if (d - r_c > threshold) return;
    const Vec3 pos = e - n * r_c;
    r.points.push_back(make_point(pos, r.normal, d - r_c, to_shape_local(c, pos),
                                  to_shape_local(p, pos), feature, 0, c.sub_shape,
                                  p.sub_shape));
  };
  add_endpoint(a, da, kCapsuleFeatureCapNegY);
  add_endpoint(b, db, kCapsuleFeatureCapPosY);
  return r;
}

RawPair capsule_capsule(const ShapeInstance& a, const ShapeInstance& b,
                        const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 a1, a2, b1, b2;
  capsule_segment(a, a1, a2);
  capsule_segment(b, b1, b2);
  float s = 0.0f, t = 0.0f;
  Vec3 ca, cb;
  const float dist2 = segment_segment_closest(a1, a2, b1, b2, s, t, ca, cb);
  const float dist = std::sqrt(dist2);
  const float r_sum = a.shape->radius + b.shape->radius;
  r.separation = dist - r_sum;
  if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
  const Vec3 d1 = a2 - a1;
  const Vec3 d2 = b2 - b1;
  Vec3 n;
  if (dist > 1e-12f) {
    n = (cb - ca) * (1.0f / dist);
  } else {
    n = any_perpendicular(d1);
  }
  r.normal = n;
  r.outcome = NarrowphaseOutcome::Contact;
  auto add_point = [&](float ss, float tt, const Vec3& pa, const Vec3& pb,
                       float sep) {
    const Vec3 surf_a = pa + n * a.shape->radius;
    const Vec3 surf_b = pb - n * b.shape->radius;
    const Vec3 pos = (surf_a + surf_b) * 0.5f;
    r.points.push_back(make_point(
        pos, n, sep, to_shape_local(a, surf_a), to_shape_local(b, surf_b),
        capsule_feature(ss, cfg.feature_endpoint_epsilon),
        capsule_feature(tt, cfg.feature_endpoint_epsilon), a.sub_shape, b.sub_shape));
  };
  // Near-parallel segments with overlapping projections produce two
  // points spanning the overlap (stable side contact).
  const float len1 = d1.length();
  const float len2 = d2.length();
  bool parallel = false;
  if (len1 > 0.0f && len2 > 0.0f) {
    const Vec3 u1 = d1 * (1.0f / len1);
    const Vec3 u2 = d2 * (1.0f / len2);
    const float sin2 = u1.cross(u2).dot(u1.cross(u2));
    parallel = sin2 <= static_cast<float>(cfg.parallel_axis_epsilon);
  }
  bool two_points = false;
  if (parallel && len1 > 0.0f) {
    const Vec3 u1 = d1 * (1.0f / len1);
    float sb0 = (b1 - a1).dot(u1) / len1;
    float sb1 = (b2 - a1).dot(u1) / len1;
    if (sb0 > sb1) std::swap(sb0, sb1);
    const float lo = std::max(0.0f, sb0);
    const float hi = std::min(1.0f, sb1);
    if ((hi - lo) * len1 > static_cast<float>(cfg.dedup_epsilon_m)) {
      two_points = true;
      for (float ss : {lo, hi}) {
        const Vec3 pa = a1 + d1 * ss;
        Vec3 pb;
        const float tt = closest_point_segment(pa, b1, b2, pb);
        const float d = (pb - pa).length();
        add_point(ss, tt, pa, pb, d - r_sum);
      }
    }
  }
  if (!two_points) add_point(s, t, ca, cb, r.separation);
  return r;
}

RawPair box_plane(const ShapeInstance& b, const ShapeInstance& p,
                  const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 n;
  float off = 0.0f;
  plane_world(p, n, off);
  const Vec3 half = b.shape->half_extents;
  float min_d = kInf;
  float dists[8];
  Vec3 corners[8];
  for (std::uint32_t i = 0; i < 8; ++i) {
    corners[i] = to_frame(b, box_vertex_local(i, half));
    dists[i] = n.dot(corners[i]) - off;
    min_d = std::min(min_d, dists[i]);
  }
  r.separation = min_d;
  if (min_d > static_cast<float>(cfg.contact_threshold_m)) return r;
  r.normal = -n;  // box -> plane
  r.outcome = NarrowphaseOutcome::Contact;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  for (std::uint32_t i = 0; i < 8; ++i) {
    if (dists[i] > threshold) continue;
    r.points.push_back(make_point(corners[i], r.normal, dists[i],
                                  box_vertex_local(i, half),
                                  to_shape_local(p, corners[i]),
                                  kBoxFeatureVertexBase + i, 0, b.sub_shape,
                                  p.sub_shape));
  }
  return r;
}

// --- Box-box helpers ---------------------------------------------------------

struct BoxFrame {
  Vec3 center;
  Vec3 axis[3];  // world axes (unit)
  Vec3 half;
};

BoxFrame box_frame(const ShapeInstance& inst) {
  BoxFrame f;
  f.center = inst.position;
  for (int i = 0; i < 3; ++i) f.axis[i] = inst.orientation.rotate(axis_vec(i));
  f.half = inst.shape->half_extents;
  return f;
}

float box_radius_on_axis(const BoxFrame& f, const Vec3& axis) {
  return f.half.x * std::fabs(f.axis[0].dot(axis)) +
         f.half.y * std::fabs(f.axis[1].dot(axis)) +
         f.half.z * std::fabs(f.axis[2].dot(axis));
}

struct BoxClosest {
  float dist = kInf;
  Vec3 pa;  // witness on A
  Vec3 pb;  // witness on B
  std::uint32_t feature_a = 0;
  std::uint32_t feature_b = 0;
};

// Exact closest-feature enumeration between two boxes (vertices vs
// box + edge-edge). Deterministic candidate order: A vertices, B
// vertices, then edge pairs (A edge major). Ties keep the earliest
// candidate (strict < comparison).
BoxClosest box_box_closest(const ShapeInstance& a, const ShapeInstance& b) {
  BoxClosest best;
  const Vec3 half_a = a.shape->half_extents;
  const Vec3 half_b = b.shape->half_extents;
  auto consider = [&](float dist, const Vec3& pa, const Vec3& pb, std::uint32_t fa,
                      std::uint32_t fb) {
    if (dist < best.dist) {
      best.dist = dist;
      best.pa = pa;
      best.pb = pb;
      best.feature_a = fa;
      best.feature_b = fb;
    }
  };
  // Vertices of A against box B.
  for (std::uint32_t i = 0; i < 8; ++i) {
    const Vec3 va = to_frame(a, box_vertex_local(i, half_a));
    const Vec3 local = to_shape_local(b, va);
    bool inside = false;
    int ea = 0;
    float es = 1.0f, ed = 0.0f;
    const Vec3 closest = closest_point_box_local(local, half_b, inside, ea, es, ed);
    const Vec3 pb = to_frame(b, closest);
    const float dist = inside ? 0.0f : (va - pb).length();
    consider(dist, va, pb, kBoxFeatureVertexBase + i,
             classify_box_feature(closest, half_b));
  }
  // Vertices of B against box A.
  for (std::uint32_t i = 0; i < 8; ++i) {
    const Vec3 vb = to_frame(b, box_vertex_local(i, half_b));
    const Vec3 local = to_shape_local(a, vb);
    bool inside = false;
    int ea = 0;
    float es = 1.0f, ed = 0.0f;
    const Vec3 closest = closest_point_box_local(local, half_a, inside, ea, es, ed);
    const Vec3 pa = to_frame(a, closest);
    const float dist = inside ? 0.0f : (vb - pa).length();
    consider(dist, pa, vb, classify_box_feature(closest, half_a),
             kBoxFeatureVertexBase + i);
  }
  // Edge-edge pairs.
  auto edges = [](const Vec3& half, Vec3 (&out)[12][2], std::uint32_t (&feat)[12]) {
    int idx = 0;
    for (int axis = 0; axis < 3; ++axis) {
      const int lo = (axis == 0) ? 1 : 0;
      const int hi = (axis == 2) ? 1 : 2;
      for (int slo = 0; slo < 2; ++slo) {
        for (int shi = 0; shi < 2; ++shi) {
          std::uint32_t v0 = 0;
          if (slo) v0 |= (1u << lo);
          if (shi) v0 |= (1u << hi);
          const std::uint32_t v1 = v0 | (1u << axis);
          out[idx][0] = box_vertex_local(v0, half);
          out[idx][1] = box_vertex_local(v1, half);
          feat[idx] = box_edge_feature(axis, slo != 0, shi != 0);
          ++idx;
        }
      }
    }
  };
  Vec3 ea_local[12][2];
  Vec3 eb_local[12][2];
  std::uint32_t fa_list[12];
  std::uint32_t fb_list[12];
  edges(half_a, ea_local, fa_list);
  edges(half_b, eb_local, fb_list);
  for (int i = 0; i < 12; ++i) {
    const Vec3 a1 = to_frame(a, ea_local[i][0]);
    const Vec3 a2 = to_frame(a, ea_local[i][1]);
    for (int j = 0; j < 12; ++j) {
      const Vec3 b1 = to_frame(b, eb_local[j][0]);
      const Vec3 b2 = to_frame(b, eb_local[j][1]);
      float s = 0.0f, t = 0.0f;
      Vec3 ca, cb;
      const float d2 = segment_segment_closest(a1, a2, b1, b2, s, t, ca, cb);
      consider(std::sqrt(d2), ca, cb, fa_list[i], fb_list[j]);
    }
  }
  return best;
}

struct ClipVertex {
  Vec3 p;
  std::uint32_t feature = 0;  // incident-box vertex/edge feature
};

// Sutherland-Hodgman clip of a polygon against one half-space
// (keep dot(p - plane_point, plane_normal) <= 0). Intersection
// points inherit the incident edge feature between the two
// endpoint vertices when both endpoints are box vertices.
std::vector<ClipVertex> clip_polygon(const std::vector<ClipVertex>& poly,
                                     const Vec3& plane_point, const Vec3& plane_normal) {
  std::vector<ClipVertex> out;
  if (poly.empty()) return out;
  auto dist = [&](const Vec3& p) { return (p - plane_point).dot(plane_normal); };
  for (std::size_t i = 0; i < poly.size(); ++i) {
    const ClipVertex& cur = poly[i];
    const ClipVertex& prev = poly[(i + poly.size() - 1) % poly.size()];
    const float d_cur = dist(cur.p);
    const float d_prev = dist(prev.p);
    const bool cur_in = d_cur <= 0.0f;
    const bool prev_in = d_prev <= 0.0f;
    if (cur_in != prev_in) {
      const float t = d_prev / (d_prev - d_cur);
      ClipVertex hit;
      hit.p = prev.p + (cur.p - prev.p) * t;
      const bool prev_is_vertex = prev.feature < kBoxFeatureEdgeBase;
      const bool cur_is_vertex = cur.feature < kBoxFeatureEdgeBase;
      if (prev_is_vertex && cur_is_vertex && prev.feature != cur.feature) {
        hit.feature = box_edge_feature_between(prev.feature, cur.feature);
      } else {
        hit.feature = prev_is_vertex ? prev.feature : cur.feature;
      }
      out.push_back(hit);
    }
    if (cur_in) out.push_back(cur);
  }
  return out;
}

RawPair box_box(const ShapeInstance& a, const ShapeInstance& b,
                const NarrowphaseConfig& cfg) {
  RawPair r;
  const BoxFrame fa = box_frame(a);
  const BoxFrame fb = box_frame(b);
  const Vec3 d = fb.center - fa.center;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);

  struct SatResult {
    float overlap = kInf;
    Vec3 axis{};
    int kind = -1;  // 0 = face A, 1 = face B, 2 = edge-edge
    int index_a = -1;
    int index_b = -1;
  };
  SatResult best;
  bool separated = false;
  float max_gap = -kInf;
  auto test_axis = [&](const Vec3& raw_axis, int kind, int ia, int ib) {
    const float len = raw_axis.length();
    if (len <= static_cast<float>(cfg.sat_axis_epsilon)) return;
    const Vec3 axis = raw_axis * (1.0f / len);
    const float overlap =
        box_radius_on_axis(fa, axis) + box_radius_on_axis(fb, axis) -
        std::fabs(d.dot(axis));
    if (overlap < 0.0f) {
      separated = true;
      max_gap = std::max(max_gap, -overlap);
      return;
    }
    if (overlap < best.overlap) {
      best.overlap = overlap;
      best.axis = axis;
      best.kind = kind;
      best.index_a = ia;
      best.index_b = ib;
    }
  };
  for (int i = 0; i < 3; ++i) test_axis(fa.axis[i], 0, i, -1);
  for (int i = 0; i < 3; ++i) test_axis(fb.axis[i], 1, -1, i);
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      test_axis(fa.axis[i].cross(fb.axis[j]), 2, i, j);
    }
  }

  if (separated) {
    if (max_gap > threshold) {
      // SAT gap is a lower bound on true distance only along that
      // axis; the true distance is >= the max gap, so this is a
      // safe NoContact with separation reported as the true
      // closest-feature distance when within reach. Compute the
      // exact distance for an honest separation value.
      const BoxClosest closest = box_box_closest(a, b);
      r.separation = closest.dist;
      return r;
    }
    // Near-touching: exact closest features decide.
    const BoxClosest closest = box_box_closest(a, b);
    r.separation = closest.dist;
    if (closest.dist > threshold) return r;
    Vec3 n;
    if (closest.dist > 1e-12f) {
      n = (closest.pb - closest.pa) * (1.0f / closest.dist);
    } else {
      n = best.axis;
      if (n.dot(d) < 0.0f) n = -n;
    }
    r.normal = n;
    r.outcome = NarrowphaseOutcome::Contact;
    const Vec3 pos = (closest.pa + closest.pb) * 0.5f;
    r.points.push_back(make_point(pos, n, closest.dist, to_shape_local(a, closest.pa),
                                  to_shape_local(b, closest.pb), closest.feature_a,
                                  closest.feature_b, a.sub_shape, b.sub_shape));
    return r;
  }

  // Penetrating: depth = minimum SAT overlap.
  const float depth = best.overlap;
  r.separation = -depth;
  Vec3 n = best.axis;
  if (n.dot(d) < 0.0f) n = -n;  // A -> B
  r.normal = n;
  r.outcome = NarrowphaseOutcome::Contact;

  if (best.kind == 2) {
    // Edge-edge: closest edge witnesses carry the point.
    const BoxClosest closest = box_box_closest(a, b);
    const Vec3 pos = (closest.pa + closest.pb) * 0.5f;
    r.points.push_back(make_point(pos, n, -depth, to_shape_local(a, closest.pa),
                                  to_shape_local(b, closest.pb), closest.feature_a,
                                  closest.feature_b, a.sub_shape, b.sub_shape));
    return r;
  }

  // Face contact: reference-face clipping.
  const bool ref_is_a = best.kind == 0;
  const ShapeInstance& ref = ref_is_a ? a : b;
  const ShapeInstance& inc = ref_is_a ? b : a;
  const BoxFrame& fr = ref_is_a ? fa : fb;
  const BoxFrame& fi = ref_is_a ? fb : fa;
  const int ref_axis = ref_is_a ? best.index_a : best.index_b;
  // Reference face normal points from reference toward incident.
  Vec3 ref_normal = fr.axis[ref_axis];
  if (ref_normal.dot(fi.center - fr.center) < 0.0f) ref_normal = -ref_normal;
  const bool ref_positive =
      ref_normal.dot(fr.axis[ref_axis]) > 0.0f;
  const Vec3 ref_face_center =
      fr.center + ref_normal * comp(fr.half, ref_axis);
  // Incident face: the face whose outward normal is most
  // anti-parallel to ref_normal (search all six faces).
  int inc_axis = 0;
  bool inc_positive = false;
  float inc_dot = kInf;
  for (int i = 0; i < 3; ++i) {
    for (int s = 0; s < 2; ++s) {
      const float sign = s == 0 ? 1.0f : -1.0f;
      const float dot = sign * fi.axis[i].dot(ref_normal);
      if (dot < inc_dot) {
        inc_dot = dot;
        inc_axis = i;
        inc_positive = sign > 0.0f;
      }
    }
  }
  // Incident face vertices in deterministic order (CCW seen from
  // outside the incident face).
  const int u = (inc_axis + 1) % 3;
  const int v = (inc_axis + 2) % 3;
  const int face_sign = inc_positive ? 1 : 0;  // vertex bit for inc_axis
  std::vector<ClipVertex> poly;
  const int order[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
  for (const auto& o : order) {
    std::uint32_t vtx = 0;
    if (face_sign) vtx |= (1u << inc_axis);
    if (o[0]) vtx |= (1u << u);
    if (o[1]) vtx |= (1u << v);
    ClipVertex cv;
    cv.p = to_frame(inc, box_vertex_local(vtx, inc.shape->half_extents));
    cv.feature = kBoxFeatureVertexBase + vtx;
    poly.push_back(cv);
  }
  // Clip against the four side planes of the reference face.
  const int t1 = (ref_axis + 1) % 3;
  const int t2 = (ref_axis + 2) % 3;
  for (int side = 0; side < 4; ++side) {
    const int tangent = side < 2 ? t1 : t2;
    const float sign = (side % 2 == 0) ? 1.0f : -1.0f;
    const Vec3 plane_normal = fr.axis[tangent] * sign;
    const Vec3 plane_point =
        ref_face_center + plane_normal * comp(fr.half, tangent);
    poly = clip_polygon(poly, plane_point, plane_normal);
    if (poly.empty()) break;
  }
  const std::uint32_t ref_feature = box_face_feature(ref_axis, ref_positive);
  for (const ClipVertex& cv : poly) {
    const float sep = (cv.p - ref_face_center).dot(ref_normal);
    if (sep > threshold) continue;
    // Anchor on the reference face: project onto the face plane.
    const Vec3 ref_point = cv.p - ref_normal * sep;
    const Vec3 anchor_ref = to_shape_local(ref, ref_point);
    const Vec3 anchor_inc = to_shape_local(inc, cv.p);
    if (ref_is_a) {
      r.points.push_back(make_point(cv.p, n, sep, anchor_ref, anchor_inc,
                                    ref_feature, cv.feature, a.sub_shape,
                                    b.sub_shape));
    } else {
      r.points.push_back(make_point(cv.p, n, sep, anchor_inc, anchor_ref,
                                    cv.feature, ref_feature, a.sub_shape,
                                    b.sub_shape));
    }
  }
  if (r.points.empty()) {
    return fail(NarrowphaseOutcome::ContactGenerationFailed,
                "box-box face clipping produced no points under SAT penetration");
  }
  return r;
}

// --- Capsule-box -------------------------------------------------------------

struct SegBoxWitness {
  float dist = kInf;
  Vec3 seg_point;   // frame space
  Vec3 box_point;   // frame space (on box surface)
  float seg_t = 0.0f;
};

// Closest distance between a segment (box-local) and the box solid
// surface for the separated case; witnesses in box-local space.
SegBoxWitness segment_box_closest_local(const Vec3& a, const Vec3& b,
                                        const Vec3& half) {
  SegBoxWitness best;
  auto consider = [&](float dist, const Vec3& seg_p, const Vec3& box_p, float t) {
    if (dist < best.dist) {
      best.dist = dist;
      best.seg_point = seg_p;
      best.box_point = box_p;
      best.seg_t = t;
    }
  };
  // Endpoints vs box.
  for (int e = 0; e < 2; ++e) {
    const Vec3& p = e == 0 ? a : b;
    bool inside = false;
    int ea = 0;
    float es = 1.0f, ed = 0.0f;
    const Vec3 closest = closest_point_box_local(p, half, inside, ea, es, ed);
    const float dist = inside ? 0.0f : (p - closest).length();
    consider(dist, p, closest, e == 0 ? 0.0f : 1.0f);
  }
  // Segment vs 12 edges.
  for (int axis = 0; axis < 3; ++axis) {
    const int lo = (axis == 0) ? 1 : 0;
    const int hi = (axis == 2) ? 1 : 2;
    for (int slo = 0; slo < 2; ++slo) {
      for (int shi = 0; shi < 2; ++shi) {
        std::uint32_t v0 = 0;
        if (slo) v0 |= (1u << lo);
        if (shi) v0 |= (1u << hi);
        const std::uint32_t v1 = v0 | (1u << axis);
        const Vec3 e1 = box_vertex_local(v0, half);
        const Vec3 e2 = box_vertex_local(v1, half);
        float s = 0.0f, t = 0.0f;
        Vec3 cs, ce;
        const float d2 = segment_segment_closest(a, b, e1, e2, s, t, cs, ce);
        consider(std::sqrt(d2), cs, ce, s);
      }
    }
  }
  // Segment vs 6 faces (rectangle distance).
  const Vec3 dir = b - a;
  for (int axis = 0; axis < 3; ++axis) {
    const int u = (axis + 1) % 3;
    const int v = (axis + 2) % 3;
    for (int sgn = 0; sgn < 2; ++sgn) {
      const float plane_c = (sgn == 0 ? 1.0f : -1.0f) * comp(half, axis);
      // Segment piercing the face rectangle?
      const float da = comp(a, axis) - plane_c;
      const float db = comp(b, axis) - plane_c;
      if ((da <= 0.0f && db >= 0.0f) || (da >= 0.0f && db <= 0.0f)) {
        const float denom = da - db;
        if (std::fabs(denom) > 1e-12f) {
          const float t = da / denom;
          const Vec3 hit = a + dir * t;
          if (std::fabs(comp(hit, u)) <= comp(half, u) &&
              std::fabs(comp(hit, v)) <= comp(half, v)) {
            consider(0.0f, hit, hit, t);
            continue;
          }
        }
      }
      // Segment interior vs face interior: clip the segment to
      // the rectangle's projection interval; over it the lateral
      // distance is zero and only the axial distance remains.
      {
        float t0 = 0.0f, t1 = 1.0f;
        bool interval_ok = true;
        for (int i : {u, v}) {
          const float o = comp(a, i);
          const float dd = comp(dir, i);
          const float h = comp(half, i);
          if (std::fabs(dd) < 1e-12f) {
            if (o < -h || o > h) interval_ok = false;
          } else {
            float s1 = (-h - o) / dd;
            float s2 = (h - o) / dd;
            if (s1 > s2) std::swap(s1, s2);
            t0 = std::max(t0, s1);
            t1 = std::min(t1, s2);
            if (t0 > t1) interval_ok = false;
          }
        }
        if (interval_ok) {
          float t_star = t0;
          const float denom = da - db;
          if (std::fabs(denom) > 1e-12f) {
            t_star = std::clamp(da / denom, t0, t1);
          }
          const Vec3 seg_p = a + dir * t_star;
          Vec3 rect_p = seg_p;
          set_comp(rect_p, axis, plane_c);
          consider(std::fabs(comp(seg_p, axis) - plane_c), seg_p, rect_p, t_star);
        }
      }
      // Endpoints clamped onto the rectangle.
      for (int e = 0; e < 2; ++e) {
        const Vec3& p = e == 0 ? a : b;
        Vec3 rect_p = p;
        set_comp(rect_p, axis, plane_c);
        set_comp(rect_p, u, std::clamp(comp(p, u), -comp(half, u), comp(half, u)));
        set_comp(rect_p, v, std::clamp(comp(p, v), -comp(half, v), comp(half, v)));
        consider((p - rect_p).length(), p, rect_p, e == 0 ? 0.0f : 1.0f);
      }
      // Rectangle corners vs segment.
      for (int cu = 0; cu < 2; ++cu) {
        for (int cv = 0; cv < 2; ++cv) {
          Vec3 corner{};
          set_comp(corner, axis, plane_c);
          set_comp(corner, u, cu ? comp(half, u) : -comp(half, u));
          set_comp(corner, v, cv ? comp(half, v) : -comp(half, v));
          Vec3 cs;
          const float t = closest_point_segment(corner, a, b, cs);
          consider((corner - cs).length(), cs, corner, t);
        }
      }
    }
  }
  return best;
}

bool segment_intersects_box_local(const Vec3& a, const Vec3& b, const Vec3& half) {
  const Vec3 dir = b - a;
  float tmin = 0.0f;
  float tmax = 1.0f;
  for (int i = 0; i < 3; ++i) {
    const float o = comp(a, i);
    const float d = comp(dir, i);
    const float h = comp(half, i);
    if (std::fabs(d) < 1e-12f) {
      if (o < -h || o > h) return false;
    } else {
      float t1 = (-h - o) / d;
      float t2 = (h - o) / d;
      if (t1 > t2) std::swap(t1, t2);
      tmin = std::max(tmin, t1);
      tmax = std::min(tmax, t2);
      if (tmin > tmax) return false;
    }
  }
  return true;
}

// Parameter interval of segment a->b (box-local) whose projection
// onto the face perpendicular to `axis` lies inside the face
// rectangle. False when the projection misses the rectangle.
bool segment_face_interval(const Vec3& a, const Vec3& b, const Vec3& half, int axis,
                           float& t0, float& t1) {
  t0 = 0.0f;
  t1 = 1.0f;
  const Vec3 dir = b - a;
  for (int i = 0; i < 3; ++i) {
    if (i == axis) continue;
    const float o = comp(a, i);
    const float d = comp(dir, i);
    const float h = comp(half, i);
    if (std::fabs(d) < 1e-12f) {
      if (o < -h || o > h) return false;
    } else {
      float s1 = (-h - o) / d;
      float s2 = (h - o) / d;
      if (s1 > s2) std::swap(s1, s2);
      t0 = std::max(t0, s1);
      t1 = std::min(t1, s2);
      if (t0 > t1) return false;
    }
  }
  return true;
}

RawPair capsule_box(const ShapeInstance& c, const ShapeInstance& b,
                    const NarrowphaseConfig& cfg) {
  RawPair r;
  const Vec3 half = b.shape->half_extents;
  Vec3 seg_a, seg_b;
  capsule_segment(c, seg_a, seg_b);
  const Vec3 al = to_shape_local(b, seg_a);
  const Vec3 bl = to_shape_local(b, seg_b);
  const float r_c = c.shape->radius;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const bool intersects = segment_intersects_box_local(al, bl, half);

  if (!intersects) {
    const SegBoxWitness w = segment_box_closest_local(al, bl, half);
    r.separation = w.dist - r_c;
    if (r.separation > threshold) return r;
    const Vec3 seg_world = to_frame(b, w.seg_point);
    const Vec3 box_world = to_frame(b, w.box_point);
    Vec3 n;
    if (w.dist > 1e-12f) {
      n = (box_world - seg_world) * (1.0f / w.dist);
    } else {
      // Segment touches the surface without entering: use the box
      // face normal at the witness.
      const std::uint32_t feat = classify_box_feature(w.box_point, half);
      if (feat >= kBoxFeatureFaceBase) {
        const int axis = static_cast<int>((feat - kBoxFeatureFaceBase) / 2);
        const bool positive = ((feat - kBoxFeatureFaceBase) % 2) == 0;
        n = b.orientation.rotate(axis_vec(axis) * (positive ? 1.0f : -1.0f));
      } else {
        n = any_perpendicular(seg_b - seg_a);
      }
    }
    r.normal = n;  // capsule -> box
    r.outcome = NarrowphaseOutcome::Contact;
    const std::uint32_t feat = classify_box_feature(w.box_point, half);
    // Face-parallel segment: when a box face is the closest
    // feature and the segment runs parallel to it, emit two
    // witnesses at the ends of the face-overlap interval so the
    // manifold resists torque. Checked per face directly (the
    // single closest witness may classify as an edge at exact
    // face boundaries).
    bool two_points = false;
    {
      const Vec3 dl = bl - al;
      const float len2 = dl.dot(dl);
      for (int axis = 0; axis < 3 && !two_points; ++axis) {
        const float axial = comp(dl, axis);
        if (len2 <= 0.0f ||
            axial * axial >
                static_cast<float>(cfg.parallel_axis_epsilon) * len2) {
          continue;
        }
        float t0 = 0.0f, t1 = 1.0f;
        if (!segment_face_interval(al, bl, half, axis, t0, t1) || t1 <= t0) {
          continue;
        }
        for (int s = 0; s < 2 && !two_points; ++s) {
          const float sign = s == 0 ? 1.0f : -1.0f;
          const Vec3 p0 = al + dl * t0;
          const Vec3 p1 = al + dl * t1;
          const float dist0 = sign * (comp(p0, axis) - sign * comp(half, axis));
          const float dist1 = sign * (comp(p1, axis) - sign * comp(half, axis));
          if (dist0 < 0.0f || dist1 < 0.0f) continue;
          const float sep0 = dist0 - r_c;
          const float sep1 = dist1 - r_c;
          if (sep0 > threshold || sep1 > threshold) continue;
          if (std::fabs(std::min(sep0, sep1) - r.separation) > 1e-4f) continue;
          const Vec3 face_normal_world =
              b.orientation.rotate(axis_vec(axis) * sign);
          const Vec3 fn = face_normal_world * -1.0f;  // capsule -> box
          const std::uint32_t face_feat = box_face_feature(axis, sign > 0.0f);
          r.normal = fn;
          for (float t : {t0, t1}) {
            Vec3 seg_local = al + dl * t;
            Vec3 box_local = seg_local;
            set_comp(box_local, axis, sign * comp(half, axis));
            const float sep_t =
                sign * (comp(seg_local, axis) - sign * comp(half, axis)) - r_c;
            const Vec3 seg_w = to_frame(b, seg_local);
            const Vec3 box_w = to_frame(b, box_local);
            const Vec3 surf = seg_w + fn * r_c;
            const Vec3 pos = (surf + box_w) * 0.5f;
            r.points.push_back(make_point(
                pos, fn, sep_t, to_shape_local(c, surf), box_local,
                capsule_feature(t, cfg.feature_endpoint_epsilon), face_feat,
                c.sub_shape, b.sub_shape));
          }
          two_points = true;
        }
      }
    }
    if (!two_points) {
      const Vec3 surf = seg_world + n * r_c;
      const Vec3 pos = (surf + box_world) * 0.5f;
      r.points.push_back(make_point(pos, n, r.separation, to_shape_local(c, surf),
                                    w.box_point,
                                    capsule_feature(w.seg_t,
                                                    cfg.feature_endpoint_epsilon),
                                    feat, c.sub_shape, b.sub_shape));
    }
    return r;
  }

  // Penetrating: SAT over box axes + segment-axis cross axes.
  const BoxFrame fb = box_frame(b);
  const Vec3 seg_dir = (seg_b - seg_a);
  const float seg_len = seg_dir.length();
  const Vec3 seg_axis = seg_len > 0.0f ? seg_dir * (1.0f / seg_len) : Vec3{0, 1, 0};
  const Vec3 cap_center = (seg_a + seg_b) * 0.5f;
  const Vec3 d = fb.center - cap_center;
  float best_overlap = kInf;
  Vec3 best_axis{1.0f, 0.0f, 0.0f};
  int best_kind = 0;  // 0 = box face axis, 1 = cross axis
  int best_index = 0;
  auto test_axis = [&](const Vec3& raw, int kind, int index) {
    const float len = raw.length();
    if (len <= static_cast<float>(cfg.sat_axis_epsilon)) return;
    const Vec3 axis = raw * (1.0f / len);
    const float r_box = box_radius_on_axis(fb, axis);
    const float r_cap = c.shape->half_height * std::fabs(axis.dot(seg_axis)) + r_c;
    const float overlap = r_box + r_cap - std::fabs(d.dot(axis));
    if (overlap < best_overlap) {
      best_overlap = overlap;
      best_axis = axis;
      best_kind = kind;
      best_index = index;
    }
  };
  for (int i = 0; i < 3; ++i) test_axis(fb.axis[i], 0, i);
  for (int i = 0; i < 3; ++i) test_axis(seg_axis.cross(fb.axis[i]), 1, i);
  if (best_overlap == kInf) {
    return fail(NarrowphaseOutcome::NarrowphaseFailed,
                "capsule-box SAT found no usable axis");
  }
  const float depth = std::max(0.0f, best_overlap);
  r.separation = -depth;
  Vec3 n = best_axis;
  if (n.dot(d) < 0.0f) n = -n;  // capsule -> box
  r.normal = n;
  r.outcome = NarrowphaseOutcome::Contact;

  auto add_witness = [&](const Vec3& seg_world_point, float t) {
    const Vec3 local = to_shape_local(b, seg_world_point);
    bool inside = false;
    int ea = 0;
    float es = 1.0f, ed = 0.0f;
    Vec3 surf_local = closest_point_box_local(local, half, inside, ea, es, ed);
    if (inside) set_comp(surf_local, ea, es * comp(half, ea));
    const Vec3 box_world = to_frame(b, surf_local);
    const Vec3 surf = seg_world_point + n * r_c;
    const Vec3 pos = (surf + box_world) * 0.5f;
    r.points.push_back(make_point(pos, n, -depth, to_shape_local(c, surf),
                                  surf_local,
                                  capsule_feature(t, cfg.feature_endpoint_epsilon),
                                  classify_box_feature(surf_local, half),
                                  c.sub_shape, b.sub_shape));
  };
  // Face-axis contact with a near-parallel segment: witnesses at
  // both ends of the face-overlap interval (two-point manifold).
  bool interval_witnesses = false;
  if (best_kind == 0 && seg_len > 0.0f) {
    const Vec3 face_normal = fb.axis[best_index];
    const Vec3 cross = seg_axis.cross(face_normal);
    if (cross.dot(cross) <= static_cast<float>(cfg.parallel_axis_epsilon)) {
      float t0 = 0.0f, t1 = 1.0f;
      if (segment_face_interval(al, bl, half, best_index, t0, t1) && t1 > t0) {
        add_witness(seg_a + seg_dir * t0, t0);
        add_witness(seg_a + seg_dir * t1, t1);
        interval_witnesses = true;
      }
    }
  }
  if (!interval_witnesses) {
    Vec3 closest_seg;
    const float t_mid = closest_point_segment(fb.center, seg_a, seg_b, closest_seg);
    add_witness(closest_seg, t_mid);
  }
  return r;
}

RawPair plane_plane(const ShapeInstance& a, const ShapeInstance& b,
                    const NarrowphaseConfig& cfg) {
  (void)cfg;
  Vec3 na, nb;
  float oa = 0.0f, ob = 0.0f;
  plane_world(a, na, oa);
  plane_world(b, nb, ob);
  // Solids are disjoint iff normals are opposed and offsets
  // separate: solid A {na.p <= oa}, solid B {nb.p <= ob}. With
  // nb = -na they are disjoint when oa + ob < 0 (in the shared
  // frame where both planes pass through their offsets).
  const float dot = na.dot(nb);
  if (dot < -1.0f + 1e-6f) {
    // Opposed: gap = -(oa + ob) along na.
    const float gap = -(oa + ob);
    RawPair r;
    r.separation = gap;
    if (gap > 0.0f) return r;  // disjoint: NoContact
  }
  return fail(NarrowphaseOutcome::ContactGenerationFailed,
              "plane-plane solids overlap with no finite manifold; "
              "excluded by participation rules (planes are Static-only)");
}

bool is_core_kind(ShapeKind kind) {
  return kind == ShapeKind::Sphere || kind == ShapeKind::Box ||
         kind == ShapeKind::Capsule || kind == ShapeKind::Plane;
}

}  // namespace

namespace detail_np {

RawPair collide_core_pair(const ShapeInstance& a, const ShapeInstance& b,
                          const NarrowphaseConfig& cfg) {
  const ShapeKind ka = a.shape->kind;
  const ShapeKind kb = b.shape->kind;
  using K = ShapeKind;
  if (ka == K::Sphere && kb == K::Sphere) return sphere_sphere(a, b, cfg);
  if (ka == K::Sphere && kb == K::Plane) return sphere_plane(a, b, cfg);
  if (ka == K::Plane && kb == K::Sphere) return flipped(sphere_plane(b, a, cfg));
  if (ka == K::Sphere && kb == K::Box) return sphere_box(a, b, cfg);
  if (ka == K::Box && kb == K::Sphere) return flipped(sphere_box(b, a, cfg));
  if (ka == K::Sphere && kb == K::Capsule) return sphere_capsule(a, b, cfg);
  if (ka == K::Capsule && kb == K::Sphere) return flipped(sphere_capsule(b, a, cfg));
  if (ka == K::Capsule && kb == K::Plane) return capsule_plane(a, b, cfg);
  if (ka == K::Plane && kb == K::Capsule) return flipped(capsule_plane(b, a, cfg));
  if (ka == K::Capsule && kb == K::Capsule) return capsule_capsule(a, b, cfg);
  if (ka == K::Box && kb == K::Plane) return box_plane(a, b, cfg);
  if (ka == K::Plane && kb == K::Box) return flipped(box_plane(b, a, cfg));
  if (ka == K::Box && kb == K::Box) return box_box(a, b, cfg);
  if (ka == K::Capsule && kb == K::Box) return capsule_box(a, b, cfg);
  if (ka == K::Box && kb == K::Capsule) return flipped(capsule_box(b, a, cfg));
  if (ka == K::Plane && kb == K::Plane) return plane_plane(a, b, cfg);
  return fail(NarrowphaseOutcome::NarrowphaseFailed,
              std::string("unsupported core pair ") + to_string(ka) + "-" +
                  to_string(kb));
}

}  // namespace detail_np

namespace {

using namespace detail_np;

bool point_less(const LocalContactPoint& x, const LocalContactPoint& y) {
  if (x.feature_id != y.feature_id) return x.feature_id < y.feature_id;
  if (x.position.x != y.position.x) return x.position.x < y.position.x;
  if (x.position.y != y.position.y) return x.position.y < y.position.y;
  return x.position.z < y.position.z;
}

}  // namespace

const char* to_string(NarrowphaseOutcome outcome) {
  switch (outcome) {
    case NarrowphaseOutcome::Contact: return "Contact";
    case NarrowphaseOutcome::NoContact: return "NoContact";
    case NarrowphaseOutcome::FilteredOut: return "FilteredOut";
    case NarrowphaseOutcome::InvalidInput: return "InvalidInput";
    case NarrowphaseOutcome::StaleGeneration: return "StaleGeneration";
    case NarrowphaseOutcome::CapacityExceeded: return "CapacityExceeded";
    case NarrowphaseOutcome::AllocationFailed: return "AllocationFailed";
    case NarrowphaseOutcome::NarrowphaseFailed: return "NarrowphaseFailed";
    case NarrowphaseOutcome::ContactGenerationFailed:
      return "ContactGenerationFailed";
  }
  return "Unknown";
}

bool narrowphase_outcome_is_hard_failure(NarrowphaseOutcome outcome) {
  switch (outcome) {
    case NarrowphaseOutcome::Contact:
    case NarrowphaseOutcome::NoContact:
    case NarrowphaseOutcome::FilteredOut:
      return false;
    default:
      return true;
  }
}

const char* to_string(NarrowphaseFilterReason reason) {
  switch (reason) {
    case NarrowphaseFilterReason::None: return "None";
    case NarrowphaseFilterReason::InvalidBodyId: return "InvalidBodyId";
    case NarrowphaseFilterReason::UnregisteredBody: return "UnregisteredBody";
    case NarrowphaseFilterReason::ShapeNotReady: return "ShapeNotReady";
    case NarrowphaseFilterReason::StaleShapeRevision: return "StaleShapeRevision";
    case NarrowphaseFilterReason::RegionInactive: return "RegionInactive";
    case NarrowphaseFilterReason::FilteredByClass: return "FilteredByClass";
    case NarrowphaseFilterReason::FilteredByLayerMask: return "FilteredByLayerMask";
    case NarrowphaseFilterReason::StaticStaticPair: return "StaticStaticPair";
    case NarrowphaseFilterReason::NonDynamicPair: return "NonDynamicPair";
    case NarrowphaseFilterReason::ForbiddenPair: return "ForbiddenPair";
    case NarrowphaseFilterReason::UserFilter: return "UserFilter";
  }
  return "Unknown";
}

const char* to_string(ContactInvalidationReason reason) {
  switch (reason) {
    case ContactInvalidationReason::TeleportCommitted: return "TeleportCommitted";
    case ContactInvalidationReason::BodyDestroyed: return "BodyDestroyed";
    case ContactInvalidationReason::ShapeChanged: return "ShapeChanged";
    case ContactInvalidationReason::WorldInstanceChanged:
      return "WorldInstanceChanged";
    case ContactInvalidationReason::RegionUnloaded: return "RegionUnloaded";
  }
  return "Unknown";
}

Status validate_narrowphase_config(const NarrowphaseConfig& config) {
  auto bad = [](const char* field) {
    return make_error(ErrorCode::InvalidArgument,
                           std::string("narrowphase config field out of range: ") +
                               field);
  };
  if (!std::isfinite(config.contact_threshold_m) || config.contact_threshold_m < 0.0 ||
      config.contact_threshold_m > 0.1)
    return bad("contact_threshold_m");
  if (!std::isfinite(config.dedup_epsilon_m) || config.dedup_epsilon_m <= 0.0 ||
      config.dedup_epsilon_m > 0.1)
    return bad("dedup_epsilon_m");
  if (!std::isfinite(config.normal_length_tolerance) ||
      config.normal_length_tolerance <= 0.0 || config.normal_length_tolerance > 0.1)
    return bad("normal_length_tolerance");
  if (!std::isfinite(config.feature_endpoint_epsilon) ||
      config.feature_endpoint_epsilon < 0.0 || config.feature_endpoint_epsilon > 0.25)
    return bad("feature_endpoint_epsilon");
  if (!std::isfinite(config.parallel_axis_epsilon) ||
      config.parallel_axis_epsilon <= 0.0 || config.parallel_axis_epsilon > 0.1)
    return bad("parallel_axis_epsilon");
  if (!std::isfinite(config.sat_axis_epsilon) || config.sat_axis_epsilon <= 0.0 ||
      config.sat_axis_epsilon > 0.1)
    return bad("sat_axis_epsilon");
  if (config.max_points_per_manifold < 1 || config.max_points_per_manifold > 32)
    return bad("max_points_per_manifold");
  if (config.max_manifolds < 1) return bad("max_manifolds");
  if (!std::isfinite(config.shapecast_epsilon_m) ||
      config.shapecast_epsilon_m <= 0.0 || config.shapecast_epsilon_m > 0.1)
    return bad("shapecast_epsilon_m");
  if (config.gjk_max_iterations < 1 || config.gjk_max_iterations > 4096)
    return bad("gjk_max_iterations");
  if (config.epa_max_iterations < 1 || config.epa_max_iterations > 65536)
    return bad("epa_max_iterations");
  if (config.max_triangle_pairs < 1) return bad("max_triangle_pairs");
  if (!std::isfinite(config.face_coplanar_epsilon) ||
      config.face_coplanar_epsilon <= 0.0 || config.face_coplanar_epsilon > 0.1)
    return bad("face_coplanar_epsilon");
  return ok_status();
}

std::uint64_t compute_manifold_id(const BroadphasePair& pair, std::uint32_t sub_shape_a,
                                  std::uint32_t sub_shape_b,
                                  const std::vector<ContactPoint>& points) {
  std::uint64_t hash = 1469598103934665603ull;
  auto mix = [&](std::uint64_t value) {
    for (int i = 0; i < 8; ++i) {
      hash ^= (value >> (i * 8)) & 0xFFu;
      hash *= 1099511628211ull;
    }
  };
  mix(pair.a.high);
  mix(pair.a.low);
  mix(pair.b.high);
  mix(pair.b.low);
  mix(sub_shape_a);
  mix(sub_shape_b);
  // Per-point (sub_shape_a, sub_shape_b, feature_id) tuples,
  // sorted: compound child identity is part of manifold identity
  // (Phase B), so a contact patch moving to another child pair
  // regenerates a different id instead of silently reusing one.
  std::vector<std::uint64_t> tuples;
  tuples.reserve(points.size());
  for (const ContactPoint& p : points) {
    std::uint64_t tuple = p.feature_id;
    tuple ^= static_cast<std::uint64_t>(p.sub_shape_a) * 1099511628211ull;
    tuple ^= static_cast<std::uint64_t>(p.sub_shape_b) * 1469598103934665603ull;
    tuples.push_back(tuple);
  }
  std::sort(tuples.begin(), tuples.end());
  for (std::uint64_t t : tuples) mix(t);
  return hash;
}

Status validate_contact_manifold(const ContactManifold& manifold,
                                 const NarrowphaseConfig& config) {
  auto bad = [](const char* what) {
    return make_error(ErrorCode::Internal,
                           std::string("contact manifold invariant violated: ") +
                               what);
  };
  if (!(manifold.pair.a < manifold.pair.b)) return bad("pair not canonical");
  if (manifold.points.empty()) return bad("no points");
  if (manifold.points.size() > config.max_points_per_manifold)
    return bad("point count over cap");
  auto unit_ok = [&](const Vec3& n) {
    if (!finite_vec(n)) return false;
    const float len = n.length();
    return std::fabs(len - 1.0f) <=
           static_cast<float>(config.normal_length_tolerance) + 1e-6f;
  };
  if (!unit_ok(manifold.normal)) return bad("manifold normal not unit/finite");
  for (std::size_t i = 0; i < manifold.points.size(); ++i) {
    const ContactPoint& p = manifold.points[i];
    if (!std::isfinite(p.position.x) || !std::isfinite(p.position.y) ||
        !std::isfinite(p.position.z))
      return bad("non-finite position");
    if (!unit_ok(p.normal)) return bad("point normal not unit/finite");
    if (!std::isfinite(p.penetration_depth) || p.penetration_depth < 0.0f)
      return bad("invalid penetration depth");
    if (!std::isfinite(p.separation)) return bad("non-finite separation");
    const float expected = p.separation < 0.0f ? -p.separation : 0.0f;
    if (std::fabs(p.penetration_depth - expected) > 1e-6f)
      return bad("depth/separation inconsistent");
    if (!finite_vec(p.anchor_a) || !finite_vec(p.anchor_b))
      return bad("non-finite anchor");
    if (i > 0) {
      const ContactPoint& prev = manifold.points[i - 1];
      LocalContactPoint lp, lc;
      lp.feature_id = prev.feature_id;
      lp.position = Vec3{static_cast<float>(prev.position.x),
                         static_cast<float>(prev.position.y),
                         static_cast<float>(prev.position.z)};
      lc.feature_id = p.feature_id;
      lc.position = Vec3{static_cast<float>(p.position.x),
                         static_cast<float>(p.position.y),
                         static_cast<float>(p.position.z)};
      if (point_less(lc, lp)) return bad("points not in canonical order");
    }
  }
  return ok_status();
}

void reduce_contact_points(std::vector<LocalContactPoint>& points,
                           const NarrowphaseConfig& config) {
  const float threshold = static_cast<float>(config.contact_threshold_m);
  points.erase(std::remove_if(points.begin(), points.end(),
                              [&](const LocalContactPoint& p) {
                                return p.separation > threshold;
                              }),
               points.end());
  if (points.empty()) return;
  // Relative band: only points within one threshold of the
  // deepest point belong to this contact patch. Without it, a
  // thin shape's far-side features (separation == threshold)
  // would publish phantom points on the wrong side.
  float min_sep = points[0].separation;
  for (const LocalContactPoint& p : points) {
    min_sep = std::min(min_sep, p.separation);
  }
  points.erase(std::remove_if(points.begin(), points.end(),
                              [&](const LocalContactPoint& p) {
                                return p.separation > min_sep &&
                                       p.separation >= min_sep + threshold;
                              }),
               points.end());
  std::sort(points.begin(), points.end(), point_less);
  // Dedup: canonical order sweep, keep the deeper point.
  std::vector<LocalContactPoint> deduped;
  const float eps = static_cast<float>(config.dedup_epsilon_m);
  for (const LocalContactPoint& p : points) {
    bool merged = false;
    for (LocalContactPoint& kept : deduped) {
      if ((kept.position - p.position).length() <= eps) {
        if (p.separation < kept.separation) kept = p;
        merged = true;
        break;
      }
    }
    if (!merged) deduped.push_back(p);
  }
  points = std::move(deduped);
  // Deterministic farthest-point reduction.
  const std::size_t cap = config.max_points_per_manifold;
  if (points.size() > cap) {
    std::vector<LocalContactPoint> selected;
    // Seed: deepest point, ties by canonical order (points sorted).
    std::size_t seed = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
      if (points[i].separation < points[seed].separation) seed = i;
    }
    selected.push_back(points[seed]);
    std::vector<bool> used(points.size(), false);
    used[seed] = true;
    while (selected.size() < cap) {
      std::size_t best_idx = points.size();
      float best_dist = -1.0f;
      for (std::size_t i = 0; i < points.size(); ++i) {
        if (used[i]) continue;
        float min_dist = kInf;
        for (const LocalContactPoint& s : selected) {
          min_dist = std::min(min_dist, (points[i].position - s.position).length());
        }
        if (min_dist > best_dist) {
          best_dist = min_dist;
          best_idx = i;
        }
      }
      if (best_idx == points.size()) break;
      used[best_idx] = true;
      selected.push_back(points[best_idx]);
    }
    points = std::move(selected);
  }
  std::sort(points.begin(), points.end(), point_less);
}

// cache == nullptr: per-call topology cache (public entry point).
// The engine passes its persistent cache so hull topology builds
// are amortized across pairs and steps.
PairCollisionResult collide_pair_cached(const ShapeInstance& a_in,
                                        const ShapeInstance& b_in,
                                        const NarrowphaseConfig& config,
                                        detail_np::TopologyCache* cache) {
  PairCollisionResult out;
  try {
    if (Status status = validate_narrowphase_config(config); !status) {
      out.outcome = NarrowphaseOutcome::InvalidInput;
      out.message = status.error().message;
      return out;
    }
    ShapeInstance a = a_in;
    ShapeInstance b = b_in;
    for (const ShapeInstance* inst : {&a, &b}) {
      if (inst->shape == nullptr) {
        out.outcome = NarrowphaseOutcome::InvalidInput;
        out.message = "null cooked shape";
        return out;
      }
      if (!finite_vec(inst->position) || !finite_quat(inst->orientation)) {
        out.outcome = NarrowphaseOutcome::InvalidInput;
        out.message = "non-finite transform";
        return out;
      }
    }
    const float qa_len = std::sqrt(a.orientation.x * a.orientation.x +
                                   a.orientation.y * a.orientation.y +
                                   a.orientation.z * a.orientation.z +
                                   a.orientation.w * a.orientation.w);
    const float qb_len = std::sqrt(b.orientation.x * b.orientation.x +
                                   b.orientation.y * b.orientation.y +
                                   b.orientation.z * b.orientation.z +
                                   b.orientation.w * b.orientation.w);
    if (qa_len <= 0.0f || qb_len <= 0.0f) {
      out.outcome = NarrowphaseOutcome::InvalidInput;
      out.message = "zero-length orientation quaternion";
      return out;
    }
    a.orientation = a.orientation.normalized();
    b.orientation = b.orientation.normalized();

    // Pair-relative frame (WF-M5-007 P3, TD-M5-007-01): geometry
    // runs in a frame centered on the pair midpoint, computed in
    // double from the float inputs, so frame coordinates stay
    // O(separation + shape extent) instead of O(region size).
    // Float quantization of contact geometry therefore no longer
    // scales with the pair's offset inside its region frame
    // (region-frame ulp at 500 m is ~3e-5 m, which drove the R4
    // world-scale trajectory divergence). The translation is
    // exact-math invariant for every pair path (all geometry is
    // built from relative positions; anchors are shape-local);
    // point positions are translated back below. Deterministic:
    // the offset is a pure function of the two input positions.
    const double off_x =
        (static_cast<double>(a.position.x) + static_cast<double>(b.position.x)) * 0.5;
    const double off_y =
        (static_cast<double>(a.position.y) + static_cast<double>(b.position.y)) * 0.5;
    const double off_z =
        (static_cast<double>(a.position.z) + static_cast<double>(b.position.z)) * 0.5;
    a.position = Vec3{static_cast<float>(static_cast<double>(a.position.x) - off_x),
                      static_cast<float>(static_cast<double>(a.position.y) - off_y),
                      static_cast<float>(static_cast<double>(a.position.z) - off_z)};
    b.position = Vec3{static_cast<float>(static_cast<double>(b.position.x) - off_x),
                      static_cast<float>(static_cast<double>(b.position.y) - off_y),
                      static_cast<float>(static_cast<double>(b.position.z) - off_z)};

    RawPair raw;
    if (!is_core_kind(a.shape->kind) || !is_core_kind(b.shape->kind)) {
      raw = cache != nullptr ? collide_extended_pair(a, b, config, *cache)
                             : collide_extended_pair(a, b, config);
    } else {
      raw = collide_core_pair(a, b, config);
    }
    out.outcome = raw.outcome;
    out.message = raw.message;
    out.separation = raw.separation;
    if (raw.outcome != NarrowphaseOutcome::Contact) return out;
    // Translate contact points back into the caller's frame (see
    // the pair-relative frame note above). Anchors are shape-local
    // and separation/normals are translation-invariant.
    for (LocalContactPoint& p : raw.points) {
      p.position = Vec3{static_cast<float>(static_cast<double>(p.position.x) + off_x),
                        static_cast<float>(static_cast<double>(p.position.y) + off_y),
                        static_cast<float>(static_cast<double>(p.position.z) + off_z)};
    }

    // Normalize/validate the manifold normal once.
    const float n_len = raw.normal.length();
    if (!std::isfinite(n_len) || n_len <= 0.0f ||
        std::fabs(n_len - 1.0f) > static_cast<float>(config.normal_length_tolerance) +
                                      1.0f) {
      out.outcome = NarrowphaseOutcome::NarrowphaseFailed;
      out.message = "computed normal cannot be reliably normalized";
      return out;
    }
    raw.normal = raw.normal * (1.0f / n_len);
    for (LocalContactPoint& p : raw.points) {
      const float plen = p.normal.length();
      if (!std::isfinite(plen) || plen <= 0.0f) {
        out.outcome = NarrowphaseOutcome::NarrowphaseFailed;
        out.message = "computed point normal cannot be reliably normalized";
        return out;
      }
      p.normal = p.normal * (1.0f / plen);
      if (!finite_vec(p.position) || !finite_vec(p.anchor_a) ||
          !finite_vec(p.anchor_b) || !std::isfinite(p.separation)) {
        out.outcome = NarrowphaseOutcome::NarrowphaseFailed;
        out.message = "non-finite contact data from geometry";
        return out;
      }
    }
    reduce_contact_points(raw.points, config);
    if (raw.points.empty()) {
      out.outcome = NarrowphaseOutcome::ContactGenerationFailed;
      out.message = "contact points all filtered by threshold after generation";
      return out;
    }
    // Manifold normal = deepest point's normal.
    const LocalContactPoint* deepest = &raw.points.front();
    for (const LocalContactPoint& p : raw.points) {
      if (p.separation < deepest->separation) deepest = &p;
    }
    out.normal = deepest->normal;
    out.separation = deepest->separation;
    out.points = std::move(raw.points);
    return out;
  } catch (const std::bad_alloc&) {
    out.outcome = NarrowphaseOutcome::AllocationFailed;
    out.message = "allocation failure in narrowphase";
    out.points.clear();
    return out;
  }
}

// --- Exact ray queries -------------------------------------------------------

PairCollisionResult collide_pair(const ShapeInstance& a_in,
                                 const ShapeInstance& b_in,
                                 const NarrowphaseConfig& config) {
  return collide_pair_cached(a_in, b_in, config, nullptr);
}

namespace {

Result<std::optional<LocalRayHit>> raycast_sphere(const ShapeInstance& inst,
                                                  const Vec3& origin,
                                                  const Vec3& dir,
                                                  float max_distance) {
  const Vec3 oc = origin - inst.position;
  const float r = inst.shape->radius;
  const float b = oc.dot(dir);
  const float c = oc.dot(oc) - r * r;
  const float disc = b * b - c;
  if (disc < 0.0f) return std::optional<LocalRayHit>{};
  const float sq = std::sqrt(disc);
  LocalRayHit hit;
  if (c < 0.0f) {
    hit.started_inside = true;
    hit.distance = -b + sq;
  } else {
    hit.distance = -b - sq;
    if (hit.distance < 0.0f) return std::optional<LocalRayHit>{};
  }
  if (hit.distance > max_distance) return std::optional<LocalRayHit>{};
  hit.point = origin + dir * hit.distance;
  hit.normal = (hit.point - inst.position) * (1.0f / r);
  hit.feature_id = 0;
  return std::optional<LocalRayHit>{hit};
}

Result<std::optional<LocalRayHit>> raycast_box(const ShapeInstance& inst,
                                               const Vec3& origin, const Vec3& dir,
                                               float max_distance) {
  const Vec3 half = inst.shape->half_extents;
  const Vec3 o = to_shape_local(inst, origin);
  const Vec3 d = rotate_inv(inst.orientation, dir);
  float tmin = -kInf;
  float tmax = kInf;
  int entry_axis = -1;
  int exit_axis = -1;
  float entry_sign = 1.0f;
  float exit_sign = 1.0f;
  for (int i = 0; i < 3; ++i) {
    const float oi = comp(o, i);
    const float di = comp(d, i);
    const float h = comp(half, i);
    if (std::fabs(di) < 1e-12f) {
      if (oi < -h || oi > h) return std::optional<LocalRayHit>{};
      continue;
    }
    float t1 = (-h - oi) / di;
    float t2 = (h - oi) / di;
    float sign1 = -1.0f;
    if (t1 > t2) {
      std::swap(t1, t2);
      sign1 = 1.0f;
    }
    if (t1 > tmin) {
      tmin = t1;
      entry_axis = i;
      entry_sign = sign1;
    }
    if (t2 < tmax) {
      tmax = t2;
      exit_axis = i;
      exit_sign = -sign1;
    }
  }
  if (tmax < 0.0f || tmin > tmax) return std::optional<LocalRayHit>{};
  LocalRayHit hit;
  if (tmin < 0.0f) {
    hit.started_inside = true;
    hit.distance = tmax;
    const Vec3 local_point = o + d * tmax;
    hit.point = to_frame(inst, local_point);
    hit.normal = inst.orientation.rotate(axis_vec(exit_axis) * exit_sign);
    hit.feature_id = box_face_feature(exit_axis, exit_sign > 0.0f);
  } else {
    hit.distance = tmin;
    const Vec3 local_point = o + d * tmin;
    hit.point = to_frame(inst, local_point);
    hit.normal = inst.orientation.rotate(axis_vec(entry_axis) * entry_sign);
    hit.feature_id = box_face_feature(entry_axis, entry_sign > 0.0f);
  }
  if (hit.distance > max_distance) return std::optional<LocalRayHit>{};
  return std::optional<LocalRayHit>{hit};
}

Result<std::optional<LocalRayHit>> raycast_capsule(const ShapeInstance& inst,
                                                   const Vec3& origin,
                                                   const Vec3& dir,
                                                   float max_distance,
                                                   const NarrowphaseConfig& cfg) {
  const float r = inst.shape->radius;
  const float hh = inst.shape->half_height;
  const Vec3 o = to_shape_local(inst, origin);
  const Vec3 d = rotate_inv(inst.orientation, dir);
  // Inside test: distance from origin to the segment.
  Vec3 closest;
  closest_point_segment(o, Vec3{0, -hh, 0}, Vec3{0, hh, 0}, closest);
  const bool inside = (o - closest).length() < r;

  float best_t = kInf;
  Vec3 best_normal_local{};
  std::uint32_t best_feature = kCapsuleFeatureSide;
  // Cylinder around Y axis (radius r), |y| <= hh.
  const float a2 = d.x * d.x + d.z * d.z;
  if (a2 > 1e-12f) {
    const float b2 = o.x * d.x + o.z * d.z;
    const float c2 = o.x * o.x + o.z * o.z - r * r;
    const float disc = b2 * b2 - a2 * c2;
    if (disc >= 0.0f) {
      const float sq = std::sqrt(disc);
      for (float t : {(-b2 - sq) / a2, (-b2 + sq) / a2}) {
        if (t < 0.0f) continue;
        const float y = o.y + d.y * t;
        if (y < -hh || y > hh) continue;
        if (t < best_t) {
          best_t = t;
          const Vec3 p = o + d * t;
          best_normal_local = Vec3{p.x, 0.0f, p.z} * (1.0f / r);
          best_feature = kCapsuleFeatureSide;
        }
      }
    }
  }
  // Cap spheres.
  for (int cap = 0; cap < 2; ++cap) {
    const Vec3 center{0.0f, cap == 0 ? -hh : hh, 0.0f};
    const Vec3 oc = o - center;
    const float b = oc.dot(d);
    const float c = oc.dot(oc) - r * r;
    const float disc = b * b - c;
    if (disc < 0.0f) continue;
    const float sq = std::sqrt(disc);
    for (float t : {-b - sq, -b + sq}) {
      if (t < 0.0f || t >= best_t) continue;
      const Vec3 p = o + d * t;
      // Cap hits must lie on the outward hemisphere of the cap.
      if (cap == 0 && p.y > -hh) continue;
      if (cap == 1 && p.y < hh) continue;
      best_t = t;
      best_normal_local = (p - center) * (1.0f / r);
      best_feature = cap == 0 ? kCapsuleFeatureCapNegY : kCapsuleFeatureCapPosY;
    }
  }
  (void)cfg;
  if (best_t == kInf || best_t > max_distance) return std::optional<LocalRayHit>{};
  LocalRayHit hit;
  hit.distance = best_t;
  hit.point = to_frame(inst, o + d * best_t);
  hit.normal = inst.orientation.rotate(best_normal_local).normalized();
  hit.feature_id = best_feature;
  hit.started_inside = inside;
  return std::optional<LocalRayHit>{hit};
}

Result<std::optional<LocalRayHit>> raycast_plane(const ShapeInstance& inst,
                                                 const Vec3& origin,
                                                 const Vec3& dir,
                                                 float max_distance) {
  Vec3 n;
  float off = 0.0f;
  plane_world(inst, n, off);
  const float dist0 = n.dot(origin) - off;
  LocalRayHit hit;
  hit.normal = n;
  hit.feature_id = 0;
  if (dist0 <= 0.0f) {
    hit.started_inside = true;
    hit.distance = 0.0f;
    hit.point = origin;
    return std::optional<LocalRayHit>{hit};
  }
  const float denom = dir.dot(n);
  if (denom >= 0.0f) return std::optional<LocalRayHit>{};
  hit.distance = dist0 / -denom;
  if (hit.distance > max_distance) return std::optional<LocalRayHit>{};
  hit.point = origin + dir * hit.distance;
  return std::optional<LocalRayHit>{hit};
}

}  // namespace

Result<std::optional<LocalRayHit>> raycast_shape(const ShapeInstance& instance,
                                                 const Vec3& origin,
                                                 const Vec3& direction,
                                                 float max_distance) {
  if (instance.shape == nullptr)
    return Error{ErrorCode::InvalidArgument, "raycast: null cooked shape"};
  if (!finite_vec(origin) || !finite_vec(direction) || !finite_vec(instance.position) ||
      !finite_quat(instance.orientation))
    return Error{ErrorCode::InvalidArgument, "raycast: non-finite input"};
  const float len = direction.length();
  if (len <= 0.0f || !std::isfinite(max_distance) || max_distance < 0.0f)
    return Error{ErrorCode::InvalidArgument, "raycast: invalid direction/range"};
  ShapeInstance inst = instance;
  inst.orientation = inst.orientation.normalized();
  const Vec3 dir = direction * (1.0f / len);
  const NarrowphaseConfig cfg;
  switch (inst.shape->kind) {
    case ShapeKind::Sphere: return raycast_sphere(inst, origin, dir, max_distance);
    case ShapeKind::Box: return raycast_box(inst, origin, dir, max_distance);
    case ShapeKind::Capsule:
      return raycast_capsule(inst, origin, dir, max_distance, cfg);
    case ShapeKind::Plane: return raycast_plane(inst, origin, dir, max_distance);
    case ShapeKind::ConvexHull:
    case ShapeKind::TriangleMesh:
    case ShapeKind::HeightField:
    case ShapeKind::Compound:
      return raycast_extended_shape(inst, origin, dir, max_distance);
  }
  return Error{ErrorCode::Internal, "raycast: unreachable shape kind"};
}

// --- Engine ------------------------------------------------------------------

struct NarrowphaseEngine::Impl {
  JobSystem* job_system = nullptr;
  std::unique_ptr<JobSystem> owned_jobs;
  std::uint32_t workers = 1;
  std::uint64_t peak_manifolds = 0;
  NarrowphaseMetrics last_failed_metrics;
  // Persistent hull-topology cache (content-fingerprinted keys,
  // thread-safe). Surface verdicts are pointer-keyed and cleared
  // at each generate() boundary.
  detail_np::TopologyCache topology_cache;
};

NarrowphaseMetrics NarrowphaseEngine::last_failed_metrics() const {
  return impl_->last_failed_metrics;
}

NarrowphaseEngine::NarrowphaseEngine() : impl_(std::make_unique<Impl>()) {}
NarrowphaseEngine::~NarrowphaseEngine() = default;

void NarrowphaseEngine::set_job_system(JobSystem* job_system) {
  impl_->job_system = job_system;
  if (job_system != nullptr) {
    impl_->workers = std::max<std::uint32_t>(1, static_cast<std::uint32_t>(job_system->worker_count()));
  }
}

void NarrowphaseEngine::set_worker_count(std::uint32_t workers) {
  impl_->workers = std::max<std::uint32_t>(1, workers);
  if (impl_->workers > 1 && impl_->job_system == nullptr) {
    impl_->owned_jobs = std::make_unique<JobSystem>(impl_->workers);
    impl_->job_system = impl_->owned_jobs.get();
  }
}

std::uint32_t NarrowphaseEngine::worker_count() const { return impl_->workers; }

namespace {

struct PairWork {
  PairOutcomeRecord record;
  std::optional<ContactManifold> manifold;
  std::string failure_message;
};

NarrowphaseFilterReason map_exclusion(BroadphaseExclusion e) {
  switch (e) {
    case BroadphaseExclusion::InvalidBodyId:
      return NarrowphaseFilterReason::InvalidBodyId;
    case BroadphaseExclusion::NoShape:
    case BroadphaseExclusion::ShapeNotReady:
      return NarrowphaseFilterReason::ShapeNotReady;
    case BroadphaseExclusion::RegionInactive:
      return NarrowphaseFilterReason::RegionInactive;
    case BroadphaseExclusion::FilteredByClass:
      return NarrowphaseFilterReason::FilteredByClass;
    case BroadphaseExclusion::FilteredByLayerMask:
      return NarrowphaseFilterReason::FilteredByLayerMask;
    case BroadphaseExclusion::StaticStaticPair:
      return NarrowphaseFilterReason::StaticStaticPair;
    case BroadphaseExclusion::NonDynamicPair:
      return NarrowphaseFilterReason::NonDynamicPair;
    case BroadphaseExclusion::ForbiddenPair:
      return NarrowphaseFilterReason::ForbiddenPair;
    default:
      return NarrowphaseFilterReason::None;
  }
}

Error outcome_error(NarrowphaseOutcome outcome, const std::string& message) {
  ErrorCode code = ErrorCode::Internal;
  switch (outcome) {
    case NarrowphaseOutcome::InvalidInput: code = ErrorCode::InvalidArgument; break;
    case NarrowphaseOutcome::StaleGeneration: code = ErrorCode::Unavailable; break;
    case NarrowphaseOutcome::CapacityExceeded: code = ErrorCode::CapacityExceeded; break;
    case NarrowphaseOutcome::AllocationFailed: code = ErrorCode::AllocationFailed; break;
    default: code = ErrorCode::Internal; break;
  }
  return Error{code, std::string(to_string(outcome)) + ": " + message};
}

}  // namespace

Result<NarrowphaseOutput> NarrowphaseEngine::generate(const NarrowphaseRunInput& input,
                                                      const NarrowphaseConfig& config) {
  const auto start = std::chrono::steady_clock::now();
  NarrowphaseOutput output;
  output.metrics.generation_id = input.generation_id;
  output.metrics.worker_count = impl_->workers;
  impl_->topology_cache.clear_surface_cache();
  try {
    if (Status status = validate_narrowphase_config(config); !status)
      return status.error();
    if (input.generation_id != input.expected_generation_id) {
      output.metrics.failures_stale_generation = 1;
      output.metrics.generation_failures = 1;
      impl_->last_failed_metrics = output.metrics;
      return outcome_error(NarrowphaseOutcome::StaleGeneration,
                           "bound generation " +
                               std::to_string(input.expected_generation_id) +
                               " != published generation " +
                               std::to_string(input.generation_id));
    }
    // Index bodies; duplicates are a registry inconsistency.
    std::unordered_map<BodyId, std::size_t, BodyIdHash> index;
    index.reserve(input.bodies.size() * 2);
    for (std::size_t i = 0; i < input.bodies.size(); ++i) {
      const BodyId id = input.bodies[i].broadphase.id;
      if (!id.valid())
        return outcome_error(NarrowphaseOutcome::InvalidInput,
                             "narrowphase input contains an invalid BodyId");
      if (!index.emplace(id, i).second)
        return outcome_error(NarrowphaseOutcome::InvalidInput,
                             "narrowphase input contains a duplicate BodyId");
    }
    std::vector<BroadphasePair> pairs = input.pairs;
    canonicalize_pairs(pairs);
    output.metrics.pairs_considered = pairs.size();
    output.pair_outcomes.resize(pairs.size());

    std::vector<PairWork> work(pairs.size());
    auto process_pair = [&](std::size_t pi) {
      PairWork& w = work[pi];
      const BroadphasePair& pair = pairs[pi];
      w.record.pair = pair;
      auto ia = index.find(pair.a);
      auto ib = index.find(pair.b);
      if (ia == index.end() || ib == index.end()) {
        w.record.outcome = NarrowphaseOutcome::InvalidInput;
        w.failure_message = "candidate pair references a body absent from input";
        return;
      }
      const NarrowphaseBodyInput& A = input.bodies[ia->second];
      const NarrowphaseBodyInput& B = input.bodies[ib->second];
      // Filter steps 1-3: registration and shape revision.
      if (!A.registered || !B.registered) {
        w.record.outcome = NarrowphaseOutcome::FilteredOut;
        w.record.filter_reason = NarrowphaseFilterReason::UnregisteredBody;
        return;
      }
      if (A.cooked == nullptr || B.cooked == nullptr) {
        w.record.outcome = NarrowphaseOutcome::FilteredOut;
        w.record.filter_reason = NarrowphaseFilterReason::ShapeNotReady;
        return;
      }
      if (A.shape_revision != A.broadphase.shape.version ||
          B.shape_revision != B.broadphase.shape.version) {
        w.record.outcome = NarrowphaseOutcome::InvalidInput;
        w.failure_message = "shape revision mismatch (stale cooked geometry)";
        return;
      }
      // Filter steps 4-6: centralized broadphase predicates.
      const BroadphaseExclusion exclusion =
          broadphase_pair_exclusion(A.broadphase, B.broadphase, input.filter);
      if (exclusion != BroadphaseExclusion::None) {
        w.record.outcome = NarrowphaseOutcome::FilteredOut;
        w.record.filter_reason = map_exclusion(exclusion);
        return;
      }
      // Filter step 7: user callback.
      if (config.user_filter) {
        bool accepted = false;
        try {
          accepted = config.user_filter(pair.a, pair.b);
        } catch (...) {
          w.record.outcome = NarrowphaseOutcome::NarrowphaseFailed;
          w.failure_message = "user pair filter threw an exception";
          return;
        }
        if (!accepted) {
          w.record.outcome = NarrowphaseOutcome::FilteredOut;
          w.record.filter_reason = NarrowphaseFilterReason::UserFilter;
          return;
        }
      }
      // Geometry in the pair-relative frame (WF-M5-007 P3,
      // TD-M5-007-01): the frame origin is the pair midpoint in
      // double world coordinates, so instance positions are
      // quantized at O(separation) scale instead of O(region)
      // scale. Pair ownership (003) still governs which pairs
      // exist; it no longer picks the arithmetic frame.
      const world::WorldPosition origin{
          (A.position.x + B.position.x) * 0.5,
          (A.position.y + B.position.y) * 0.5,
          (A.position.z + B.position.z) * 0.5};
      ShapeInstance sa;
      sa.shape = A.cooked;
      sa.position = to_region_local(A.position, origin);
      sa.orientation = A.orientation;
      ShapeInstance sb;
      sb.shape = B.cooked;
      sb.position = to_region_local(B.position, origin);
      sb.orientation = B.orientation;
      PairCollisionResult result =
          collide_pair_cached(sa, sb, config, &impl_->topology_cache);
      w.record.outcome = result.outcome;
      w.record.separation = result.separation;
      if (result.outcome != NarrowphaseOutcome::Contact) {
        w.failure_message = result.message;
        return;
      }
      ContactManifold manifold;
      manifold.pair = pair;
      manifold.generation_id = input.generation_id;
      manifold.shape_revision_a = A.shape_revision;
      manifold.shape_revision_b = B.shape_revision;
      manifold.normal = result.normal;
      manifold.points.reserve(result.points.size());
      for (const LocalContactPoint& lp : result.points) {
        ContactPoint cp;
        cp.position = to_world(lp.position, origin);
        cp.normal = lp.normal;
        cp.penetration_depth = lp.penetration_depth;
        cp.separation = lp.separation;
        cp.anchor_a = lp.anchor_a;
        cp.anchor_b = lp.anchor_b;
        cp.anchor_a_d = anchor_double(A, lp.sub_shape_a, cp.position);
        cp.anchor_b_d = anchor_double(B, lp.sub_shape_b, cp.position);
        cp.anchors_double = true;
        cp.feature_id = lp.feature_id;
        cp.sub_shape_a = lp.sub_shape_a;
        cp.sub_shape_b = lp.sub_shape_b;
        manifold.points.push_back(cp);
      }
      manifold.manifold_id = compute_manifold_id(pair, 0, 0, manifold.points);
      if (Status status = validate_contact_manifold(manifold, config); !status) {
        w.record.outcome = NarrowphaseOutcome::ContactGenerationFailed;
        w.failure_message = status.error().message;
        return;
      }
      w.manifold = std::move(manifold);
    };

    if (impl_->job_system != nullptr && impl_->workers > 1 && pairs.size() > 1) {
      std::vector<JobHandle> handles;
      handles.reserve(pairs.size());
      for (std::size_t i = 0; i < pairs.size(); ++i) {
        auto submitted = impl_->job_system->submit([&, i](JobContext&) { process_pair(i); });
        if (!submitted) {
          // Job submission failure: fall back to inline execution
          // for this pair (results identical by construction).
          process_pair(i);
        } else {
          handles.push_back(submitted.value());
        }
      }
      for (JobHandle handle : handles) {
        // Bounded waits, retried until the job reaches a terminal
        // state: work[] slots must never be read while a job may
        // still write them.
        while (true) {
          auto waited = impl_->job_system->wait(handle, 5.0);
          if (waited) break;
          if (waited.error().code != ErrorCode::Timeout) break;
        }
      }
    } else {
      for (std::size_t i = 0; i < pairs.size(); ++i) process_pair(i);
    }

    // Merge in canonical pair order; collect the first hard failure.
    std::optional<Error> failure;
    std::uint64_t contact_count = 0;
    for (std::size_t i = 0; i < pairs.size(); ++i) {
      PairWork& w = work[i];
      output.pair_outcomes[i] = w.record;
      switch (w.record.outcome) {
        case NarrowphaseOutcome::Contact:
          ++output.metrics.pairs_contact;
          ++contact_count;
          break;
        case NarrowphaseOutcome::NoContact:
          ++output.metrics.pairs_no_contact;
          break;
        case NarrowphaseOutcome::FilteredOut: {
          ++output.metrics.pairs_filtered;
          switch (w.record.filter_reason) {
            case NarrowphaseFilterReason::InvalidBodyId:
              ++output.metrics.filtered_invalid_body;
              break;
            case NarrowphaseFilterReason::UnregisteredBody:
              ++output.metrics.filtered_unregistered;
              break;
            case NarrowphaseFilterReason::ShapeNotReady:
              ++output.metrics.filtered_not_ready;
              break;
            case NarrowphaseFilterReason::StaleShapeRevision:
              ++output.metrics.filtered_stale_revision;
              break;
            case NarrowphaseFilterReason::RegionInactive:
              ++output.metrics.filtered_region_inactive;
              break;
            case NarrowphaseFilterReason::FilteredByClass:
              ++output.metrics.filtered_class;
              break;
            case NarrowphaseFilterReason::FilteredByLayerMask:
              ++output.metrics.filtered_layer_mask;
              break;
            case NarrowphaseFilterReason::StaticStaticPair:
            case NarrowphaseFilterReason::NonDynamicPair:
              ++output.metrics.filtered_participation;
              break;
            case NarrowphaseFilterReason::ForbiddenPair:
              ++output.metrics.filtered_forbidden;
              break;
            case NarrowphaseFilterReason::UserFilter:
              ++output.metrics.filtered_user;
              break;
            case NarrowphaseFilterReason::None:
              break;
          }
          break;
        }
        case NarrowphaseOutcome::InvalidInput:
          ++output.metrics.failures_invalid_input;
          break;
        case NarrowphaseOutcome::StaleGeneration:
          ++output.metrics.failures_stale_generation;
          break;
        case NarrowphaseOutcome::CapacityExceeded:
          ++output.metrics.failures_capacity;
          break;
        case NarrowphaseOutcome::AllocationFailed:
          ++output.metrics.failures_allocation;
          break;
        case NarrowphaseOutcome::NarrowphaseFailed:
          ++output.metrics.failures_narrowphase;
          break;
        case NarrowphaseOutcome::ContactGenerationFailed:
          ++output.metrics.failures_contact_generation;
          break;
      }
      if (!failure.has_value() &&
          narrowphase_outcome_is_hard_failure(w.record.outcome)) {
        failure = outcome_error(w.record.outcome, w.failure_message);
      }
    }
    if (!failure.has_value() && contact_count > config.max_manifolds) {
      output.metrics.failures_capacity += 1;
      output.metrics.capacity_manifolds_reached = contact_count;
      failure = outcome_error(NarrowphaseOutcome::CapacityExceeded,
                              "manifold count " + std::to_string(contact_count) +
                                  " exceeds max_manifolds " +
                                  std::to_string(config.max_manifolds));
    }
    if (failure.has_value()) {
      output.metrics.generation_failures = 1;
      output.metrics.generate_ms =
          std::chrono::duration<double, std::milli>(
              std::chrono::steady_clock::now() - start)
              .count();
      // The Error path carries no output; the failed run's metrics
      // stay available through last_failed_metrics().
      impl_->last_failed_metrics = output.metrics;
      return failure.value();
    }
    output.manifolds.reserve(static_cast<std::size_t>(contact_count));
    for (PairWork& w : work) {
      if (w.manifold.has_value()) {
        output.metrics.points_published += w.manifold->points.size();
        output.metrics.max_points_in_manifold = std::max(
            output.metrics.max_points_in_manifold,
            static_cast<std::uint32_t>(w.manifold->points.size()));
        output.manifolds.push_back(std::move(w.manifold.value()));
      }
    }
    output.metrics.manifolds_published = output.manifolds.size();
    impl_->peak_manifolds =
        std::max(impl_->peak_manifolds, output.metrics.manifolds_published);
    output.metrics.peak_manifolds = impl_->peak_manifolds;
    output.metrics.generate_ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() -
                                                  start)
            .count();
    return output;
  } catch (const std::bad_alloc&) {
    return outcome_error(NarrowphaseOutcome::AllocationFailed,
                         "allocation failure in narrowphase generation");
  }
}

}  // namespace wf::physics
