#pragma once

#include <cmath>
#include <cstdint>

namespace wf {

struct Vec2 {
  float x = 0.0f;
  float y = 0.0f;
};

struct Vec3 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;

  Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
  Vec3 operator-() const { return {-x, -y, -z}; }
  float dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
  Vec3 cross(const Vec3& o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  float length() const { return std::sqrt(dot(*this)); }
  Vec3 normalized() const {
    const float len = length();
    if (len <= 0.0f) {
      return {0.0f, 0.0f, 0.0f};
    }
    return {x / len, y / len, z / len};
  }
};

struct Vec4 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 0.0f;
};

// Column-major 4x4 matrix (element m[col*4+row]), matching GLSL/SPIR-V
// layout so matrices upload to uniform buffers without transposition.
struct Mat4 {
  float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

  static Mat4 identity() { return Mat4{}; }
  static Mat4 translation(const Vec3& t);
  static Mat4 scaling(const Vec3& s);
  static Mat4 rotation_x(float radians);
  static Mat4 rotation_y(float radians);
  static Mat4 rotation_z(float radians);
  // Vulkan clip space: NDC z in [0,1], y flipped relative to OpenGL.
  static Mat4 perspective(float fov_y_radians, float aspect, float near_plane, float far_plane);
  static Mat4 orthographic(float left, float right, float bottom, float top, float near_plane,
                           float far_plane);
  static Mat4 look_at(const Vec3& eye, const Vec3& target, const Vec3& up);

  Mat4 operator*(const Mat4& o) const;
  Vec4 operator*(const Vec4& v) const;
  Vec3 transform_point(const Vec3& p) const;
  Vec3 transform_direction(const Vec3& d) const;
  float determinant3() const;
  Mat4 inverse() const;  // general 4x4 inverse (adjugate); singular -> identity
  Mat4 transposed() const;
  // Normal matrix = transpose(inverse(upper 3x3)); returned as Mat4.
  Mat4 normal_matrix() const;
};

struct Quat {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 1.0f;

  static Quat identity() { return Quat{}; }
  static Quat from_axis_angle(const Vec3& axis, float radians);
  Quat operator*(const Quat& o) const;
  Quat normalized() const;
  Mat4 to_mat4() const;
  Vec3 rotate(const Vec3& v) const;
};

struct Transform {
  Vec3 position{0.0f, 0.0f, 0.0f};
  Quat rotation{};
  Vec3 scale{1.0f, 1.0f, 1.0f};

  Mat4 to_mat4() const;  // T * R * S
};

inline float radians(float degrees) { return degrees * 3.14159265358979323846f / 180.0f; }

}  // namespace wf
