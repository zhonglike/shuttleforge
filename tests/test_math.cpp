#include <cmath>

#include "catch_amalgamated.hpp"
#include "weftforge/core/math.h"

namespace {

bool near(float a, float b, float eps = 1e-4f) { return std::abs(a - b) <= eps; }
bool near_vec(const wf::Vec3& a, const wf::Vec3& b, float eps = 1e-4f) {
  return near(a.x, b.x, eps) && near(a.y, b.y, eps) && near(a.z, b.z, eps);
}

}  // namespace

TEST_CASE("matrix identity and translation", "[unit]") {
  const wf::Mat4 identity = wf::Mat4::identity();
  REQUIRE(near_vec(identity.transform_point({1, 2, 3}), {1, 2, 3}));
  const wf::Mat4 moved = wf::Mat4::translation({5, -2, 7});
  REQUIRE(near_vec(moved.transform_point({1, 2, 3}), {6, 0, 10}));
  REQUIRE(near_vec(moved.transform_direction({1, 0, 0}), {1, 0, 0}));
}

TEST_CASE("rotation matrices follow right-handed convention", "[unit]") {
  const float half_pi = 1.5707963f;
  REQUIRE(near_vec(wf::Mat4::rotation_y(half_pi).transform_point({1, 0, 0}), {0, 0, -1}));
  REQUIRE(near_vec(wf::Mat4::rotation_x(half_pi).transform_point({0, 1, 0}), {0, 0, 1}));
  REQUIRE(near_vec(wf::Mat4::rotation_z(half_pi).transform_point({1, 0, 0}), {0, 1, 0}));
}

TEST_CASE("matrix multiplication composes transforms", "[unit]") {
  const wf::Mat4 composed = wf::Mat4::translation({1, 0, 0}) * wf::Mat4::scaling({2, 2, 2});
  REQUIRE(near_vec(composed.transform_point({1, 1, 1}), {3, 2, 2}));
}

TEST_CASE("matrix inverse round-trips", "[unit]") {
  wf::Transform transform;
  transform.position = {3, -1, 2};
  transform.rotation = wf::Quat::from_axis_angle({0, 1, 0}, 0.7f);
  transform.scale = {2, 0.5f, 3};
  const wf::Mat4 m = transform.to_mat4();
  const wf::Mat4 product = m * m.inverse();
  const wf::Mat4 identity = wf::Mat4::identity();
  for (int i = 0; i < 16; ++i) {
    REQUIRE(near(product.m[i], identity.m[i], 1e-3f));
  }
}

TEST_CASE("perspective maps near to 0 and far to 1 in Vulkan NDC", "[unit]") {
  const wf::Mat4 proj = wf::Mat4::perspective(1.0f, 1.5f, 0.1f, 100.0f);
  const wf::Vec4 near_point = proj * wf::Vec4{0, 0, -0.1f, 1};
  REQUIRE(near(near_point.z / near_point.w, 0.0f, 1e-3f));
  const wf::Vec4 far_point = proj * wf::Vec4{0, 0, -100.0f, 1};
  REQUIRE(near(far_point.z / far_point.w, 1.0f, 1e-3f));
  // Vulkan y-flip: a point above center maps to negative NDC y.
  const wf::Vec4 up_point = proj * wf::Vec4{0, 1, -5, 1};
  REQUIRE(up_point.y / up_point.w < 0.0f);
}

TEST_CASE("look_at places target on negative view z", "[unit]") {
  const wf::Mat4 view = wf::Mat4::look_at({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
  REQUIRE(near_vec(view.transform_point({0, 0, 0}), {0, 0, -5}));
  REQUIRE(near_vec(view.transform_point({0, 0, 5}), {0, 0, 0}));
}

TEST_CASE("orthographic projection bounds", "[unit]") {
  const wf::Mat4 proj = wf::Mat4::orthographic(-2, 2, -1, 1, 0.1f, 10.0f);
  const wf::Vec4 corner = proj * wf::Vec4{2, 1, -0.1f, 1};
  REQUIRE(near(corner.x, 1.0f));
  REQUIRE(near(corner.y, -1.0f));  // y flipped
  REQUIRE(near(corner.z, 0.0f, 1e-3f));
}

TEST_CASE("quaternion rotation matches matrix rotation", "[unit]") {
  const wf::Quat q = wf::Quat::from_axis_angle({0, 1, 0}, 1.5707963f);
  REQUIRE(near_vec(q.rotate({1, 0, 0}), {0, 0, -1}));
  REQUIRE(near_vec(q.to_mat4().transform_point({1, 0, 0}), {0, 0, -1}));
  const wf::Quat composed = q * q;
  REQUIRE(near_vec(composed.rotate({1, 0, 0}), {-1, 0, 0}));
}

TEST_CASE("normal matrix handles non-uniform scale", "[unit]") {
  const wf::Mat4 model = wf::Mat4::scaling({2, 1, 1});
  const wf::Vec3 n = model.normal_matrix().transform_direction({0.7071f, 0.7071f, 0}).normalized();
  // Inverse-transpose scales x by 0.5: direction tilts toward y.
  REQUIRE(n.y > n.x);
  REQUIRE(near(n.length(), 1.0f));
}

TEST_CASE("transform composes T * R * S", "[unit]") {
  wf::Transform transform;
  transform.position = {10, 0, 0};
  transform.scale = {2, 2, 2};
  REQUIRE(near_vec(transform.to_mat4().transform_point({1, 0, 0}), {12, 0, 0}));
}
