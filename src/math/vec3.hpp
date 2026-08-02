#pragma once
#include <cmath>

namespace bnrl {

// 3D vector used for control-rate physics (double precision).
// Coordinate conventions (physics.md §1): listener at origin facing +Z,
// +X = right, +Y = up, +Z = front. Units: meters.
struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }

    double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    double lengthSq() const { return dot(*this); }
    double length() const { return std::sqrt(lengthSq()); }
    Vec3 normalized() const {
        double l = length();
        return l > 0.0 ? *this * (1.0 / l) : Vec3{};
    }

    // Azimuth in radians: 0 = front (+Z), +90° = right (+X), ±180° = back.
    double azimuth() const { return std::atan2(x, z); }
    // Elevation in radians: +90° = up, −90° = down.
    double elevation() const { return std::atan2(y, std::sqrt(x * x + z * z)); }
};

}  // namespace bnrl
