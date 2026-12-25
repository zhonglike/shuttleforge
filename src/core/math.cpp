#include "weftforge/core/math.h"

#include <cmath>

namespace wf {

Mat4 Mat4::translation(const Vec3& t) {
  Mat4 r;
  r.m[12] = t.x;
  r.m[13] = t.y;
  r.m[14] = t.z;
  return r;
}

Mat4 Mat4::scaling(const Vec3& s) {
  Mat4 r;
  r.m[0] = s.x;
  r.m[5] = s.y;
  r.m[10] = s.z;
  return r;
}

Mat4 Mat4::rotation_x(float a) {
  const float c = std::cos(a);
  const float s = std::sin(a);
  Mat4 r;
  r.m[5] = c;
  r.m[6] = s;
  r.m[9] = -s;
  r.m[10] = c;
  return r;
}

Mat4 Mat4::rotation_y(float a) {
  const float c = std::cos(a);
  const float s = std::sin(a);
  Mat4 r;
  r.m[0] = c;
  r.m[2] = -s;
  r.m[8] = s;
  r.m[10] = c;
  return r;
}

Mat4 Mat4::rotation_z(float a) {
  const float c = std::cos(a);
  const float s = std::sin(a);
  Mat4 r;
  r.m[0] = c;
  r.m[1] = s;
  r.m[4] = -s;
  r.m[5] = c;
  return r;
}

Mat4 Mat4::perspective(float fov_y, float aspect, float near_plane, float far_plane) {
  const float f = 1.0f / std::tan(fov_y * 0.5f);
  Mat4 r;
  for (float& v : r.m) {
    v = 0.0f;
  }
  r.m[0] = f / aspect;
  r.m[5] = -f;  // Vulkan NDC y points down
  r.m[10] = far_plane / (near_plane - far_plane);
  r.m[11] = -1.0f;
  r.m[14] = (near_plane * far_plane) / (near_plane - far_plane);
  return r;
}

Mat4 Mat4::orthographic(float left, float right, float bottom, float top, float near_plane,
                        float far_plane) {
  Mat4 r;
  for (float& v : r.m) {
    v = 0.0f;
  }
  r.m[0] = 2.0f / (right - left);
  r.m[5] = -2.0f / (top - bottom);  // Vulkan y flip
  r.m[10] = 1.0f / (near_plane - far_plane);
  r.m[12] = -(right + left) / (right - left);
  r.m[13] = (top + bottom) / (top - bottom);
  r.m[14] = near_plane / (near_plane - far_plane);
  r.m[15] = 1.0f;
  return r;
}

Mat4 Mat4::look_at(const Vec3& eye, const Vec3& target, const Vec3& up) {
  const Vec3 fwd = (target - eye).normalized();
  const Vec3 right = fwd.cross(up).normalized();
  const Vec3 true_up = right.cross(fwd);
  Mat4 r;
  r.m[0] = right.x;
  r.m[1] = true_up.x;
  r.m[2] = -fwd.x;
  r.m[4] = right.y;
  r.m[5] = true_up.y;
  r.m[6] = -fwd.y;
  r.m[8] = right.z;
  r.m[9] = true_up.z;
  r.m[10] = -fwd.z;
  r.m[12] = -right.dot(eye);
  r.m[13] = -true_up.dot(eye);
  r.m[14] = fwd.dot(eye);
  return r;
}

Mat4 Mat4::operator*(const Mat4& o) const {
  Mat4 r;
  for (int col = 0; col < 4; ++col) {
    for (int row = 0; row < 4; ++row) {
      float sum = 0.0f;
      for (int k = 0; k < 4; ++k) {
        sum += m[k * 4 + row] * o.m[col * 4 + k];
      }
      r.m[col * 4 + row] = sum;
    }
  }
  return r;
}

Vec4 Mat4::operator*(const Vec4& v) const {
  return {m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * v.w,
          m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * v.w,
          m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * v.w,
          m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15] * v.w};
}

Vec3 Mat4::transform_point(const Vec3& p) const {
  const Vec4 v = (*this) * Vec4{p.x, p.y, p.z, 1.0f};
  if (v.w != 0.0f && v.w != 1.0f) {
    return {v.x / v.w, v.y / v.w, v.z / v.w};
  }
  return {v.x, v.y, v.z};
}

Vec3 Mat4::transform_direction(const Vec3& d) const {
  const Vec4 v = (*this) * Vec4{d.x, d.y, d.z, 0.0f};
  return {v.x, v.y, v.z};
}

float Mat4::determinant3() const {
  const float a = m[0], b = m[4], c = m[8];
  const float d = m[1], e = m[5], f = m[9];
  const float g = m[2], h = m[6], i = m[10];
  return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
}

Mat4 Mat4::transposed() const {
  Mat4 r;
  for (int col = 0; col < 4; ++col) {
    for (int row = 0; row < 4; ++row) {
      r.m[col * 4 + row] = m[row * 4 + col];
    }
  }
  return r;
}

Mat4 Mat4::inverse() const {
  const float* a = m;
  float inv[16];
  inv[0] = a[5] * a[10] * a[15] - a[5] * a[11] * a[14] - a[9] * a[6] * a[15] +
           a[9] * a[7] * a[14] + a[13] * a[6] * a[11] - a[13] * a[7] * a[10];
  inv[4] = -a[4] * a[10] * a[15] + a[4] * a[11] * a[14] + a[8] * a[6] * a[15] -
           a[8] * a[7] * a[14] - a[12] * a[6] * a[11] + a[12] * a[7] * a[10];
  inv[8] = a[4] * a[9] * a[15] - a[4] * a[11] * a[13] - a[8] * a[5] * a[15] +
           a[8] * a[7] * a[13] + a[12] * a[5] * a[11] - a[12] * a[7] * a[9];
  inv[12] = -a[4] * a[9] * a[14] + a[4] * a[10] * a[13] + a[8] * a[5] * a[14] -
            a[8] * a[6] * a[13] - a[12] * a[5] * a[10] + a[12] * a[6] * a[9];
  inv[1] = -a[1] * a[10] * a[15] + a[1] * a[11] * a[14] + a[9] * a[2] * a[15] -
           a[9] * a[3] * a[14] - a[13] * a[2] * a[11] + a[13] * a[3] * a[10];
  inv[5] = a[0] * a[10] * a[15] - a[0] * a[11] * a[14] - a[8] * a[2] * a[15] +
           a[8] * a[3] * a[14] + a[12] * a[2] * a[11] - a[12] * a[3] * a[10];
  inv[9] = -a[0] * a[9] * a[15] + a[0] * a[11] * a[13] + a[8] * a[1] * a[15] -
           a[8] * a[3] * a[13] - a[12] * a[1] * a[11] + a[12] * a[3] * a[9];
  inv[13] = a[0] * a[9] * a[14] - a[0] * a[10] * a[13] - a[8] * a[1] * a[14] +
            a[8] * a[2] * a[13] + a[12] * a[1] * a[10] - a[12] * a[2] * a[9];
  inv[2] = a[1] * a[6] * a[15] - a[1] * a[7] * a[14] - a[5] * a[2] * a[15] +
           a[5] * a[3] * a[14] + a[13] * a[2] * a[7] - a[13] * a[3] * a[6];
  inv[6] = -a[0] * a[6] * a[15] + a[0] * a[7] * a[14] + a[4] * a[2] * a[15] -
           a[4] * a[3] * a[14] - a[12] * a[2] * a[7] + a[12] * a[3] * a[6];
  inv[10] = a[0] * a[5] * a[15] - a[0] * a[7] * a[13] - a[4] * a[1] * a[15] +
            a[4] * a[3] * a[13] + a[12] * a[1] * a[7] - a[12] * a[3] * a[5];
  inv[14] = -a[0] * a[5] * a[14] + a[0] * a[6] * a[13] + a[4] * a[1] * a[14] -
            a[4] * a[2] * a[13] - a[12] * a[1] * a[6] + a[12] * a[2] * a[5];
  inv[3] = -a[1] * a[6] * a[11] + a[1] * a[7] * a[10] + a[5] * a[2] * a[11] -
           a[5] * a[3] * a[10] - a[9] * a[2] * a[7] + a[9] * a[3] * a[6];
  inv[7] = a[0] * a[6] * a[11] - a[0] * a[7] * a[10] - a[4] * a[2] * a[11] +
           a[4] * a[3] * a[10] + a[8] * a[2] * a[7] - a[8] * a[3] * a[6];
  inv[11] = -a[0] * a[5] * a[11] + a[0] * a[7] * a[9] + a[4] * a[1] * a[11] -
            a[4] * a[3] * a[9] - a[8] * a[1] * a[7] + a[8] * a[3] * a[5];
  inv[15] = a[0] * a[5] * a[10] - a[0] * a[6] * a[9] - a[4] * a[1] * a[10] +
            a[4] * a[2] * a[9] + a[8] * a[1] * a[6] - a[8] * a[2] * a[5];
  const float det = a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12];
  if (det == 0.0f) {
    return Mat4::identity();
  }
  Mat4 r;
  const float inv_det = 1.0f / det;
  for (int i = 0; i < 16; ++i) {
    r.m[i] = inv[i] * inv_det;
  }
  return r;
}

Mat4 Mat4::normal_matrix() const {
  // Upper 3x3 inverse-transpose via cofactor matrix / determinant.
  const float a = m[0], b = m[4], c = m[8];
  const float d = m[1], e = m[5], f = m[9];
  const float g = m[2], h = m[6], i = m[10];
  const float det = determinant3();
  Mat4 r;
  if (det == 0.0f) {
    return r;
  }
  const float s = 1.0f / det;
  // Cofactors (this is already the inverse-transpose arrangement).
  r.m[0] = (e * i - f * h) * s;
  r.m[1] = (f * g - d * i) * s;
  r.m[2] = (d * h - e * g) * s;
  r.m[4] = (c * h - b * i) * s;
  r.m[5] = (a * i - c * g) * s;
  r.m[6] = (b * g - a * h) * s;
  r.m[8] = (b * f - c * e) * s;
  r.m[9] = (c * d - a * f) * s;
  r.m[10] = (a * e - b * d) * s;
  r.m[3] = r.m[7] = r.m[11] = r.m[12] = r.m[13] = r.m[14] = 0.0f;
  r.m[15] = 1.0f;
  return r;
}

Quat Quat::from_axis_angle(const Vec3& axis, float angle) {
  const Vec3 n = axis.normalized();
  const float half = angle * 0.5f;
  const float s = std::sin(half);
  return {n.x * s, n.y * s, n.z * s, std::cos(half)};
}

Quat Quat::operator*(const Quat& o) const {
  return {w * o.x + x * o.w + y * o.z - z * o.y,
          w * o.y - x * o.z + y * o.w + z * o.x,
          w * o.z + x * o.y - y * o.x + z * o.w,
          w * o.w - x * o.x - y * o.y - z * o.z};
}

Quat Quat::normalized() const {
  const float len = std::sqrt(x * x + y * y + z * z + w * w);
  if (len <= 0.0f) {
    return Quat::identity();
  }
  return {x / len, y / len, z / len, w / len};
}

Mat4 Quat::to_mat4() const {
  const Quat q = normalized();
  const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
  const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
  const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
  Mat4 r;
  r.m[0] = 1.0f - 2.0f * (yy + zz);
  r.m[1] = 2.0f * (xy + wz);
  r.m[2] = 2.0f * (xz - wy);
  r.m[4] = 2.0f * (xy - wz);
  r.m[5] = 1.0f - 2.0f * (xx + zz);
  r.m[6] = 2.0f * (yz + wx);
  r.m[8] = 2.0f * (xz + wy);
  r.m[9] = 2.0f * (yz - wx);
  r.m[10] = 1.0f - 2.0f * (xx + yy);
  return r;
}

Vec3 Quat::rotate(const Vec3& v) const {
  const Vec3 qv{x, y, z};
  const Vec3 t = qv.cross(v) * 2.0f;
  return v + t * w + qv.cross(t);
}

Mat4 Transform::to_mat4() const {
  return Mat4::translation(position) * rotation.to_mat4() * Mat4::scaling(scale);
}

}  // namespace wf
