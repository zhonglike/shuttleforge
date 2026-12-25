#include "weftforge/framework/physics2d.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <utility>

namespace wf::framework {
namespace {

bool finite(double v) { return std::isfinite(v); }

struct Vec {
  double x = 0, y = 0;
};
Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y}; }
Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y}; }
Vec operator*(Vec a, double s) { return {a.x * s, a.y * s}; }
double dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y; }
double cross(Vec a, Vec b) { return a.x * b.y - a.y * b.x; }
Vec cross_w(double w, Vec r) { return {-w * r.y, w * r.x}; }
Vec rotate(Vec v, double angle) {
  double c = std::cos(angle), s = std::sin(angle);
  return {v.x * c - v.y * s, v.x * s + v.y * c};
}

}  // namespace

Status Body2DDesc::validate() const {
  auto bad = [](const char* m) {
    return make_error(ErrorCode::InvalidArgument, m);
  };
  if (!finite(x) || !finite(y) || !finite(angle) || !finite(vx) ||
      !finite(vy) || !finite(angular_velocity))
    return bad("body2d state non-finite");
  if (shape == Shape2DKind::Circle && !(radius > 0 && finite(radius)))
    return bad("body2d circle radius must be > 0");
  if (shape == Shape2DKind::Box &&
      !(half_x > 0 && half_y > 0 && finite(half_x) && finite(half_y)))
    return bad("body2d box half extents must be > 0");
  if (!is_static && !(density > 0 && finite(density)))
    return bad("body2d density must be > 0");
  if (!(friction >= 0 && finite(friction)))
    return bad("body2d friction must be >= 0");
  if (!(restitution >= 0 && restitution <= 1))
    return bad("body2d restitution must be in [0,1]");
  return ok_status();
}

Status Physics2DConfig::validate() const {
  if (!finite(gravity_y) || velocity_iterations < 1 ||
      position_iterations < 0 || sleep_speed < 0 || sleep_steps < 1)
    return make_error(ErrorCode::InvalidArgument, "physics2d config invalid");
  return ok_status();
}

Result<std::size_t> Physics2DWorld::add_body(const Body2DDesc& desc) {
  if (Status s = desc.validate(); !s.ok()) return s.error();
  Body body;
  body.desc = desc;
  body.state = {desc.x, desc.y, desc.angle, desc.vx, desc.vy,
                desc.angular_velocity, false};
  if (!desc.is_static) {
    double mass, inertia;
    if (desc.shape == Shape2DKind::Circle) {
      mass = desc.density * 3.141592653589793 * desc.radius * desc.radius;
      inertia = 0.5 * mass * desc.radius * desc.radius;
    } else {
      double w = 2 * desc.half_x, h = 2 * desc.half_y;
      mass = desc.density * w * h;
      inertia = mass * (w * w + h * h) / 12.0;
    }
    body.inv_mass = 1.0 / mass;
    body.inv_inertia = 1.0 / inertia;
  }
  bodies_.push_back(body);
  return bodies_.size() - 1;
}

Result<Body2DState> Physics2DWorld::body_state(std::size_t index) const {
  if (index >= bodies_.size())
    return make_error(ErrorCode::NotFound, "body2d index unknown");
  return bodies_[index].state;
}

Status Physics2DWorld::set_velocity(std::size_t index, double vx, double vy) {
  if (index >= bodies_.size())
    return make_error(ErrorCode::NotFound, "body2d index unknown");
  if (!finite(vx) || !finite(vy))
    return make_error(ErrorCode::InvalidArgument, "velocity non-finite");
  bodies_[index].state.vx = vx;
  bodies_[index].state.vy = vy;
  bodies_[index].state.sleeping = false;
  bodies_[index].slow_steps = 0;
  return ok_status();
}

Status Physics2DWorld::set_body_state(std::size_t index,
                                      const Body2DState& state) {
  if (index >= bodies_.size())
    return make_error(ErrorCode::NotFound, "body2d index unknown");
  if (!finite(state.x) || !finite(state.y) || !finite(state.angle) ||
      !finite(state.vx) || !finite(state.vy) ||
      !finite(state.angular_velocity))
    return make_error(ErrorCode::InvalidArgument, "body2d state non-finite");
  bodies_[index].state = state;
  bodies_[index].slow_steps = 0;
  return ok_status();
}

Status Physics2DWorld::apply_impulse(std::size_t index, double jx, double jy) {
  if (index >= bodies_.size())
    return make_error(ErrorCode::NotFound, "body2d index unknown");
  Body& b = bodies_[index];
  if (b.inv_mass == 0)
    return make_error(ErrorCode::InvalidArgument,
                      "impulse on static body2d");
  b.state.vx += jx * b.inv_mass;
  b.state.vy += jy * b.inv_mass;
  b.state.sleeping = false;
  b.slow_steps = 0;
  return ok_status();
}

void Physics2DWorld::build_contacts(std::vector<Contact>& out) const {
  out.clear();
  const std::size_t n = bodies_.size();
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      const Body& A = bodies_[i];
      const Body& B = bodies_[j];
      if (A.inv_mass == 0 && B.inv_mass == 0) continue;
      Vec pa{A.state.x, A.state.y}, pb{B.state.x, B.state.y};
      Contact c;
      c.a = i;
      c.b = j;
      bool hit = false;
      auto circle_circle = [&](double ra, double rb) {
        Vec d = pb - pa;
        double dist = std::hypot(d.x, d.y);
        double rsum = ra + rb;
        if (dist >= rsum) return false;
        Vec nrm = dist > 1e-12 ? d * (1.0 / dist) : Vec{0, 1};
        c.nx = nrm.x;
        c.ny = nrm.y;
        c.penetration = rsum - dist;
        Vec p = pa + nrm * (ra - c.penetration * 0.5);
        c.px = p.x;
        c.py = p.y;
        return true;
      };
      auto circle_box = [&](const Body& circ, const Body& box, bool flip) {
        Vec pc{circ.state.x, circ.state.y};
        Vec pbox{box.state.x, box.state.y};
        Vec local = rotate(pc - pbox, -box.state.angle);
        Vec clamped{std::clamp(local.x, -box.desc.half_x, box.desc.half_x),
                    std::clamp(local.y, -box.desc.half_y, box.desc.half_y)};
        Vec delta = local - clamped;
        double dist2 = dot(delta, delta);
        double r = circ.desc.radius;
        Vec n_local;
        double pen;
        Vec point_local;
        if (dist2 > 1e-18) {
          double dist = std::sqrt(dist2);
          if (dist >= r) return false;
          n_local = delta * (1.0 / dist);
          pen = r - dist;
          point_local = clamped;
        } else {
          // Center inside box: push out along min axis.
          double dx = box.desc.half_x - std::abs(local.x);
          double dy = box.desc.half_y - std::abs(local.y);
          if (dx < dy) {
            n_local = {local.x >= 0 ? 1.0 : -1.0, 0};
            pen = dx + r;
            point_local = {n_local.x * box.desc.half_x, local.y};
          } else {
            n_local = {0, local.y >= 0 ? 1.0 : -1.0};
            pen = dy + r;
            point_local = {local.x, n_local.y * box.desc.half_y};
          }
        }
        Vec n_world = rotate(n_local, box.state.angle);
        Vec p_world = pbox + rotate(point_local, box.state.angle);
        // n_world points box -> circle; contact normal a -> b.
        double sign = flip ? 1.0 : -1.0;
        c.nx = sign * n_world.x;
        c.ny = sign * n_world.y;
        c.penetration = pen;
        c.px = p_world.x;
        c.py = p_world.y;
        return true;
      };
      std::vector<Contact> manifold;
      auto box_box = [&]() {
        // SAT on both boxes' axes; manifold = up to two
        // deepest vertices of B against A (face-face gives
        // two points, which is what stabilizes a stack;
        // a single corner point tips it).
        Vec axes[4] = {rotate({1, 0}, A.state.angle),
                       rotate({0, 1}, A.state.angle),
                       rotate({1, 0}, B.state.angle),
                       rotate({0, 1}, B.state.angle)};
        auto radius_on = [](const Body& b, Vec axis) {
          Vec ax = rotate({1, 0}, b.state.angle);
          Vec ay = rotate({0, 1}, b.state.angle);
          return b.desc.half_x * std::abs(dot(axis, ax)) +
                 b.desc.half_y * std::abs(dot(axis, ay));
        };
        Vec d = pb - pa;
        double best_overlap = 1e300;
        Vec best_axis{0, 1};
        for (Vec axis : axes) {
          double overlap =
              radius_on(A, axis) + radius_on(B, axis) - std::abs(dot(d, axis));
          if (overlap <= 0) return false;
          if (overlap < best_overlap) {
            best_overlap = overlap;
            best_axis = dot(d, axis) < 0 ? axis * -1.0 : axis;
          }
        }
        auto corners = [](const Body& b) {
          std::vector<Vec> out;
          for (int sx = -1; sx <= 1; sx += 2)
            for (int sy = -1; sy <= 1; sy += 2)
              out.push_back(Vec{b.state.x, b.state.y} +
                            rotate({sx * b.desc.half_x, sy * b.desc.half_y},
                                   b.state.angle));
          return out;
        };
        // Candidate points: B corners deepest along -normal
        // (within overlap of the deepest), plus A corners
        // deepest along +normal; keep at most two, preferring
        // tangent separation.
        Vec tangent{-best_axis.y, best_axis.x};
        auto tangent_span = [&](const Body& b) {
          double lo = 1e300, hi = -1e300;
          for (Vec v : corners(b)) {
            double t = dot(v, tangent);
            lo = std::min(lo, t);
            hi = std::max(hi, t);
          }
          return std::pair<double, double>{lo, hi};
        };
        auto span_a = tangent_span(A);
        auto span_b = tangent_span(B);
        std::vector<Vec> candidates;
        auto add_candidates = [&](const Body& body, Vec dir,
                                  std::pair<double, double> other_span) {
          auto cs = corners(body);
          double best_d = -1e300;
          for (Vec v : cs) best_d = std::max(best_d, dot(v, dir));
          for (Vec v : cs) {
            double t = dot(v, tangent);
            if (dot(v, dir) >= best_d - best_overlap - 1e-9 &&
                t >= other_span.first - 1e-9 &&
                t <= other_span.second + 1e-9)
              candidates.push_back(v);
          }
        };
        add_candidates(B, best_axis * -1.0, span_a);
        add_candidates(A, best_axis, span_b);
        std::sort(candidates.begin(), candidates.end(),
                  [&](Vec u, Vec v) { return dot(u, tangent) < dot(v, tangent); });
        std::vector<Vec> points;
        if (!candidates.empty()) points.push_back(candidates.front());
        if (candidates.size() > 1 &&
            std::abs(dot(candidates.back() - candidates.front(), tangent)) >
                0.05)
          points.push_back(candidates.back());
        for (Vec p : points) {
          Contact mc;
          mc.a = i;
          mc.b = j;
          mc.nx = best_axis.x;
          mc.ny = best_axis.y;
          mc.penetration = best_overlap;
          mc.px = p.x;
          mc.py = p.y;
          manifold.push_back(mc);
        }
        return !manifold.empty();
      };

      if (A.desc.shape == Shape2DKind::Circle &&
          B.desc.shape == Shape2DKind::Circle)
        hit = circle_circle(A.desc.radius, B.desc.radius);
      else if (A.desc.shape == Shape2DKind::Circle)
        hit = circle_box(A, B, false);
      else if (B.desc.shape == Shape2DKind::Circle)
        hit = circle_box(B, A, true);
      else
        hit = box_box();
      if (hit && !manifold.empty())
        out.insert(out.end(), manifold.begin(), manifold.end());
      else if (hit)
        out.push_back(c);
    }
  }
}

Status Physics2DWorld::step(double dt) {
  if (!(dt > 0 && dt <= 0.1 && finite(dt)))
    return make_error(ErrorCode::OutOfRange, "physics2d dt out of range");
  if (Status s = config_.validate(); !s.ok()) return s;

  // Integrate forces (gravity) for awake dynamic bodies.
  for (auto& b : bodies_) {
    if (b.inv_mass == 0 || b.state.sleeping) continue;
    b.state.vy += config_.gravity_y * dt;
  }

  std::vector<Contact> contacts;
  build_contacts(contacts);
  stats_.contacts_last_step = contacts.size();

  // Wake sleeping bodies touched by a moving body.
  for (const auto& c : contacts) {
    for (int side = 0; side < 2; ++side) {
      Body& self = bodies_[side ? c.b : c.a];
      const Body& other = bodies_[side ? c.a : c.b];
      if (self.state.sleeping && !other.state.sleeping &&
          std::hypot(other.state.vx, other.state.vy) > config_.sleep_speed) {
        self.state.sleeping = false;
        self.slow_steps = 0;
      }
    }
  }

  auto point_velocity = [](const Body& b, Vec r) {
    return Vec{b.state.vx, b.state.vy} +
           cross_w(b.state.angular_velocity, r);
  };
  auto apply_impulse_at = [](Body& b, Vec impulse, Vec r) {
    if (b.inv_mass == 0 || b.state.sleeping) return;
    b.state.vx += impulse.x * b.inv_mass;
    b.state.vy += impulse.y * b.inv_mass;
    b.state.angular_velocity += b.inv_inertia * cross(r, impulse);
  };
  auto effective_inv_mass = [](const Body& b) {
    return (b.inv_mass == 0 || b.state.sleeping) ? 0.0 : b.inv_mass;
  };
  auto effective_inv_inertia = [](const Body& b) {
    return (b.inv_mass == 0 || b.state.sleeping) ? 0.0 : b.inv_inertia;
  };

  // Restitution target captured pre-solve.
  std::vector<double> restitution_target(contacts.size(), 0.0);
  for (std::size_t k = 0; k < contacts.size(); ++k) {
    const Contact& c = contacts[k];
    const Body& A = bodies_[c.a];
    const Body& B = bodies_[c.b];
    Vec ra{c.px - A.state.x, c.py - A.state.y};
    Vec rb{c.px - B.state.x, c.py - B.state.y};
    Vec rv = point_velocity(B, rb) - point_velocity(A, ra);
    double vn = dot(rv, {c.nx, c.ny});
    double e = std::max(A.desc.restitution, B.desc.restitution);
    if (vn < -1.0) restitution_target[k] = -e * vn;
  }

  // Sequential-impulse velocity solve (normal + friction).
  for (int iter = 0; iter < config_.velocity_iterations; ++iter) {
    for (std::size_t k = 0; k < contacts.size(); ++k) {
      Contact& c = contacts[k];
      Body& A = bodies_[c.a];
      Body& B = bodies_[c.b];
      Vec n{c.nx, c.ny};
      Vec t{-n.y, n.x};
      Vec ra{c.px - A.state.x, c.py - A.state.y};
      Vec rb{c.px - B.state.x, c.py - B.state.y};
      auto denom = [&](Vec dir) {
        double ra_n = cross(ra, dir), rb_n = cross(rb, dir);
        return effective_inv_mass(A) + effective_inv_mass(B) +
               effective_inv_inertia(A) * ra_n * ra_n +
               effective_inv_inertia(B) * rb_n * rb_n;
      };
      double dn = denom(n);
      if (dn <= 0) continue;
      Vec rv = point_velocity(B, rb) - point_velocity(A, ra);
      double vn = dot(rv, n);
      double lambda = -(vn - restitution_target[k]) / dn;
      double new_impulse = std::max(0.0, c.normal_impulse + lambda);
      lambda = new_impulse - c.normal_impulse;
      c.normal_impulse = new_impulse;
      apply_impulse_at(A, n * -lambda, ra);
      apply_impulse_at(B, n * lambda, rb);

      double dtn = denom(t);
      if (dtn <= 0) continue;
      rv = point_velocity(B, rb) - point_velocity(A, ra);
      double vt = dot(rv, t);
      double mu = std::sqrt(A.desc.friction * B.desc.friction);
      double max_friction = mu * c.normal_impulse;
      double lambda_t = -vt / dtn;
      double new_t = std::clamp(c.tangent_impulse + lambda_t, -max_friction,
                                max_friction);
      lambda_t = new_t - c.tangent_impulse;
      c.tangent_impulse = new_t;
      apply_impulse_at(A, t * -lambda_t, ra);
      apply_impulse_at(B, t * lambda_t, rb);
    }
  }

  // Integrate positions.
  for (auto& b : bodies_) {
    if (b.inv_mass == 0 || b.state.sleeping) continue;
    b.state.x += b.state.vx * dt;
    b.state.y += b.state.vy * dt;
    b.state.angle += b.state.angular_velocity * dt;
  }

  // Split-impulse position correction (linear only; small
  // slop, capped correction per iteration).
  const double kSlop = 0.001;
  for (int iter = 0; iter < config_.position_iterations; ++iter) {
    std::vector<Contact> fresh;
    build_contacts(fresh);
    bool any = false;
    // One correction per body pair (max penetration):
    // applying per contact point double-corrects a
    // two-point manifold and separates resting bodies.
    std::map<std::pair<std::size_t, std::size_t>, Contact> by_pair;
    for (const auto& c : fresh) {
      auto key = std::make_pair(c.a, c.b);
      auto it = by_pair.find(key);
      if (it == by_pair.end() || c.penetration > it->second.penetration)
        by_pair[key] = c;
    }
    for (const auto& [key, c] : by_pair) {
      Body& A = bodies_[c.a];
      Body& B = bodies_[c.b];
      double ima = effective_inv_mass(A), imb = effective_inv_mass(B);
      double total = ima + imb;
      if (total <= 0) continue;
      double correction =
          std::max(0.0, c.penetration - kSlop) * 0.8;
      if (correction <= 0) continue;
      any = true;
      Vec n{c.nx, c.ny};
      A.state.x -= n.x * correction * (ima / total);
      A.state.y -= n.y * correction * (ima / total);
      B.state.x += n.x * correction * (imb / total);
      B.state.y += n.y * correction * (imb / total);
    }
    if (!any) break;
  }

  // Sleep bookkeeping.
  std::size_t sleeping = 0;
  for (auto& b : bodies_) {
    if (b.inv_mass == 0) continue;
    if (!b.state.sleeping) {
      double speed = std::hypot(b.state.vx, b.state.vy);
      if (speed < config_.sleep_speed &&
          std::abs(b.state.angular_velocity) < 0.1) {
        if (++b.slow_steps >= config_.sleep_steps) {
          b.state.sleeping = true;
          b.state.vx = b.state.vy = b.state.angular_velocity = 0;
        }
      } else {
        b.slow_steps = 0;
      }
    }
    if (b.state.sleeping) ++sleeping;
  }
  stats_.sleeping_bodies = sleeping;
  ++stats_.steps;
  return ok_status();
}

std::uint64_t Physics2DWorld::state_hash() const {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&](double v) {
    std::uint64_t bits;
    std::memcpy(&bits, &v, sizeof(bits));
    for (int i = 0; i < 8; ++i) {
      h ^= (bits >> (i * 8)) & 0xff;
      h *= 1099511628211ull;
    }
  };
  for (const auto& b : bodies_) {
    mix(b.state.x);
    mix(b.state.y);
    mix(b.state.angle);
    mix(b.state.vx);
    mix(b.state.vy);
    mix(b.state.angular_velocity);
  }
  return h;
}

}  // namespace wf::framework
