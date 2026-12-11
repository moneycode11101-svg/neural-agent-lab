#pragma once

// d4_geom3d.hpp — Agent-agnostic, zero-heap-allocation Binary64 C++17 3D geometry & physics core.
// Pure geometry, camera, homography, continuous diagonal-triangulated heightfield, exact first-hit DDA,
// swept-cylinder collision, occlusion-checked screen detections, and affine-accelerated floor mask.
// Zero RL/PPO/reward/policy dependencies.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>
#if defined(__aarch64__) || defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace d4::geom3d {
struct Exp014Contact { int kind=0,ix=-1,iy=-1,actor=-1,count=0;double x=0,y=0,z=0,nx=0,ny=0,t=0; };
inline thread_local Exp014Contact exp014_contact;
inline void exp014_record(int kind,int ix,int iy,int actor,double x,double y,double z,double nx,double ny,double t) noexcept {
 auto &c=exp014_contact;if (!c.count) c={kind,ix,iy,actor,1,x,y,z,nx,ny,t};else ++c.count;
}

using Real = double;

// ============================================================================
// Constants (bit-exact IEEE-754 Binary64 values matching frozen Swift oracle)
// ============================================================================

inline constexpr double kPi = 3.14159265358979323846264338327950288;
inline constexpr double kSqrt2 = 0x1.6a09e667f3bcdp+0;       // exact IEEE-754 std::sqrt(2.0)
inline constexpr double kInvSqrt2 = 1.0 / kSqrt2;            // exact IEEE-754 1.0 / std::sqrt(2.0) = 0x1.6a09e667f3bccp-1

inline constexpr double kObserverScale[3] = {
    0.8999999761581421,  // Exploration
    1.0,                 // Combat
    1.350000023841858    // Throne
};

inline constexpr double kFovRadians = 0.6108652353286743;

inline constexpr uint32_t kDefaultFloorMaskSide = 84u;
inline constexpr uint32_t kDefaultFloorMaskPixels = 84u * 84u;
inline constexpr uint32_t kDefaultFloorMaskBytes = (kDefaultFloorMaskPixels + 7u) / 8u;
static_assert(kDefaultFloorMaskBytes == 882u, "84x84 floor mask must pack into 882 bytes");

inline constexpr uint32_t kMaxTriangleCuts = 128u;
inline constexpr uint32_t kMaxClipPolygonVerts = 64u;

// ============================================================================
// Execution Mode
// ============================================================================

enum class PhysicsMode : uint32_t {
    SwiftCompat = 0,  // Bit-faithful / numerical parity with frozen Swift golden oracle
    Casc3D = 1        // Real CASC 3D terrain extensions (slope/cliff, step-height, late-Z, LOS/snap, overhang, cutaway)
};

// ============================================================================
// Core Vector / Matrix / Rect Primitives (Binary64)
// ============================================================================

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    constexpr Vec2() noexcept = default;
    constexpr Vec2(double x_, double y_) noexcept : x(x_), y(y_) {}

    static constexpr Vec2 zero() noexcept { return Vec2{0.0, 0.0}; }

    bool is_finite() const noexcept { return std::isfinite(x) && std::isfinite(y); }
    constexpr double length_squared() const noexcept { return x * x + y * y; }
    double length() const noexcept { return std::hypot(x, y); }
    constexpr double dot(const Vec2& b) const noexcept { return x * b.x + y * b.y; }
    constexpr double cross(const Vec2& b) const noexcept { return x * b.y - y * b.x; }

    Vec2 unit() const noexcept {
        const double n = length();
        return (n > 1e-12) ? Vec2{x / n, y / n} : zero();
    }

    constexpr Vec2 operator+(const Vec2& b) const noexcept { return Vec2{x + b.x, y + b.y}; }
    constexpr Vec2 operator-(const Vec2& b) const noexcept { return Vec2{x - b.x, y - b.y}; }
    constexpr Vec2 operator-() const noexcept { return Vec2{-x, -y}; }
    constexpr Vec2 operator*(double s) const noexcept { return Vec2{x * s, y * s}; }
    constexpr Vec2 operator/(double s) const noexcept { return Vec2{x / s, y / s}; }
};

inline constexpr Vec2 operator*(double s, const Vec2& v) noexcept { return Vec2{s * v.x, s * v.y}; }

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    constexpr Vec3() noexcept = default;
    constexpr Vec3(double x_, double y_, double z_) noexcept : x(x_), y(y_), z(z_) {}

    static constexpr Vec3 zero() noexcept { return Vec3{0.0, 0.0, 0.0}; }

    constexpr Vec2 xy() const noexcept { return Vec2{x, y}; }
    bool is_finite() const noexcept { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
    constexpr double length_squared() const noexcept { return x * x + y * y + z * z; }
    double length() const noexcept { return std::hypot(std::hypot(x, y), z); }
    constexpr double dot(const Vec3& b) const noexcept { return x * b.x + y * b.y + z * b.z; }
    constexpr Vec3 cross(const Vec3& b) const noexcept {
        return Vec3{
            y * b.z - z * b.y,
            z * b.x - x * b.z,
            x * b.y - y * b.x
        };
    }

    bool normalized(Vec3& out) const noexcept {
        const double n = length();
        if (!is_finite() || !std::isfinite(n) || !(n > 1e-12)) {
            return false;
        }
        out = *this / n;
        return true;
    }

    Vec3 unit() const noexcept {
        Vec3 out;
        return normalized(out) ? out : zero();
    }

    constexpr Vec3 operator+(const Vec3& b) const noexcept { return Vec3{x + b.x, y + b.y, z + b.z}; }
    constexpr Vec3 operator-(const Vec3& b) const noexcept { return Vec3{x - b.x, y - b.y, z - b.z}; }
    constexpr Vec3 operator-() const noexcept { return Vec3{-x, -y, -z}; }
    constexpr Vec3 operator*(double s) const noexcept { return Vec3{x * s, y * s, z * s}; }
    constexpr Vec3 operator/(double s) const noexcept { return Vec3{x / s, y / s, z / s}; }
};

inline constexpr Vec3 operator*(double s, const Vec3& v) noexcept { return Vec3{s * v.x, s * v.y, s * v.z}; }

inline constexpr Vec3 kCameraOffset{9.5600004196167, 9.5600004196167, 14.5};

inline constexpr Vec3 kLookAt[3] = {
    Vec3{0.25, 0.25, -0.20000000298023224},  // Exploration
    Vec3{0.25, 0.25, -0.20000000298023224},  // Combat
    Vec3{0.25, 0.25, 0.5}                    // Throne
};

inline constexpr Vec3 kEastWorld{-kInvSqrt2, kInvSqrt2, 0.0};
inline constexpr Vec3 kSouthWorld{kInvSqrt2, kInvSqrt2, 0.0};
inline constexpr Vec2 kEastWorld2D{-kInvSqrt2, kInvSqrt2};
inline constexpr Vec2 kSouthWorld2D{kInvSqrt2, kInvSqrt2};

struct Mat3 {
    Vec3 r0{};
    Vec3 r1{};
    Vec3 r2{};

    constexpr Mat3() noexcept = default;
    constexpr Mat3(const Vec3& r0_, const Vec3& r1_, const Vec3& r2_) noexcept : r0(r0_), r1(r1_), r2(r2_) {}

    constexpr Vec3 homogeneous(const Vec2& p) const noexcept {
        const Vec3 h{p.x, p.y, 1.0};
        return Vec3{r0.dot(h), r1.dot(h), r2.dot(h)};
    }

    bool project(const Vec2& p, Vec2& out) const noexcept {
        const Vec3 h = homogeneous(p);
        if (!h.is_finite() || !(std::abs(h.z) > 1e-12)) {
            return false;
        }
        const Vec2 q{h.x / h.z, h.y / h.z};
        if (!q.is_finite()) {
            return false;
        }
        out = q;
        return true;
    }

    bool inverted(Mat3& out) const noexcept {
        const double values[9] = {r0.x, r0.y, r0.z, r1.x, r1.y, r1.z, r2.x, r2.y, r2.z};
        double scale = 0.0;
        for (int i = 0; i < 9; ++i) {
            if (!std::isfinite(values[i])) {
                return false;
            }
            const double av = std::abs(values[i]);
            if (av > scale) {
                scale = av;
            }
        }
        if (!(scale > 0.0)) {
            return false;
        }
        const Vec3 a = r0 / scale;
        const Vec3 b = r1 / scale;
        const Vec3 c = r2 / scale;
        const Vec3 c0 = b.cross(c);
        const Vec3 c1 = c.cross(a);
        const Vec3 c2 = a.cross(b);
        const double det = a.dot(c0);
        if (!std::isfinite(det) || !(std::abs(det) > 1e-14)) {
            return false;
        }
        const double d = det * scale;
        const Mat3 res{
            Vec3{c0.x, c1.x, c2.x} / d,
            Vec3{c0.y, c1.y, c2.y} / d,
            Vec3{c0.z, c1.z, c2.z} / d
        };
        if (!res.r0.is_finite() || !res.r1.is_finite() || !res.r2.is_finite()) {
            return false;
        }
        out = res;
        return true;
    }
};

struct Rect2 {
    double min_u = 0.0;
    double min_v = 0.0;
    double max_u = 0.0;
    double max_v = 0.0;

    constexpr Rect2() noexcept = default;
    constexpr Rect2(double min_u_, double min_v_, double max_u_, double max_v_) noexcept
        : min_u(min_u_), min_v(min_v_), max_u(max_u_), max_v(max_v_) {}

    static bool make(double min_u_, double min_v_, double max_u_, double max_v_, Rect2& out) noexcept {
        if (!std::isfinite(min_u_) || !std::isfinite(min_v_) ||
            !std::isfinite(max_u_) || !std::isfinite(max_v_) ||
            !(max_u_ > min_u_) || !(max_v_ > min_v_)) {
            return false;
        }
        out = Rect2{min_u_, min_v_, max_u_, max_v_};
        return true;
    }

    static bool from_xywh(double x, double y, double w, double h, Rect2& out) noexcept {
        return make(x, y, x + w, y + h, out);
    }

    static constexpr Rect2 unit() noexcept { return Rect2{0.0, 0.0, 1.0, 1.0}; }

    constexpr double width() const noexcept { return max_u - min_u; }
    constexpr double height() const noexcept { return max_v - min_v; }
    constexpr double mid_u() const noexcept { return min_u + 0.5 * (max_u - min_u); }
    constexpr double mid_v() const noexcept { return min_v + 0.5 * (max_v - min_v); }

    bool contains(const Vec2& p) const noexcept {
        return p.is_finite() && p.x >= min_u && p.x <= max_u && p.y >= min_v && p.y <= max_v;
    }

    bool intersection(const Rect2& r, Rect2& out) const noexcept {
        return make(std::max(min_u, r.min_u), std::max(min_v, r.min_v),
                    std::min(max_u, r.max_u), std::min(max_v, r.max_v), out);
    }

    Vec2 clamped(const Vec2& p) const noexcept {
        return Vec2{
            std::max(min_u, std::min(max_u, p.x)),
            std::max(min_v, std::min(max_v, p.y))
        };
    }

    constexpr Vec2 point_at(const Vec2& fraction) const noexcept {
        return Vec2{min_u + width() * fraction.x, min_v + height() * fraction.y};
    }

    void corners(Vec2 out[4]) const noexcept {
        out[0] = Vec2{min_u, min_v};
        out[1] = Vec2{max_u, min_v};
        out[2] = Vec2{max_u, max_v};
        out[3] = Vec2{min_u, max_v};
    }
};

// ============================================================================
// Ray & AABB
// ============================================================================

struct Ray {
    Vec3 origin{};
    Vec3 direction{};

    constexpr Ray() noexcept = default;
    constexpr Ray(const Vec3& origin_, const Vec3& direction_) noexcept
        : origin(origin_), direction(direction_) {}

    constexpr Vec3 point(double t) const noexcept { return origin + direction * t; }
};

struct ClippedRay {
    Ray ray{};
    double max_t = 0.0;
};

struct RayHit {
    double t = 0.0;
    Vec3 point{};
    Vec3 normal{};
};

struct SweepHit {
    double t = 0.0;
    Vec2 normal_xy{};
};

struct AABB {
    Vec3 min{};
    Vec3 max{};

    constexpr AABB() noexcept = default;
    constexpr AABB(const Vec3& min_, const Vec3& max_) noexcept : min(min_), max(max_) {}

    static bool make(const Vec3& min_, const Vec3& max_, AABB& out) noexcept {
        if (!min_.is_finite() || !max_.is_finite() ||
            !(min_.x <= max_.x) || !(min_.y <= max_.y) || !(min_.z <= max_.z)) {
            return false;
        }
        out = AABB{min_, max_};
        return true;
    }

    constexpr Vec3 center() const noexcept { return (min + max) * 0.5; }
    constexpr Vec3 size() const noexcept { return max - min; }

    bool contains_point(const Vec3& p, double eps = 0.0) const noexcept {
        return p.is_finite() &&
               p.x >= min.x - eps && p.x <= max.x + eps &&
               p.y >= min.y - eps && p.y <= max.y + eps &&
               p.z >= min.z - eps && p.z <= max.z + eps;
    }

    double distance(const Vec3& p) const noexcept {
        const double dx = std::max(0.0, std::max(min.x - p.x, p.x - max.x));
        const double dy = std::max(0.0, std::max(min.y - p.y, p.y - max.y));
        const double dz = std::max(0.0, std::max(min.z - p.z, p.z - max.z));
        return std::hypot(std::hypot(dx, dy), dz);
    }

    double horizontal_distance(const Vec2& p) const noexcept {
        const double dx = std::max(0.0, std::max(min.x - p.x, p.x - max.x));
        const double dy = std::max(0.0, std::max(min.y - p.y, p.y - max.y));
        return std::hypot(dx, dy);
    }

    // Zero-allocation scalar unrolled slab intersection matching Swift L200-244 exact axis order & epsilons.
    bool intersect(const Ray& ray, double max_t, RayHit& out) const noexcept {
        if (!std::isfinite(max_t) || max_t < 0.0 ||
            !ray.origin.is_finite() || !ray.direction.is_finite()) {
            return false;
        }

        double t_min = 0.0;
        double t_max = max_t;
        Vec3 hit_normal{0.0, 0.0, 1.0};

        const auto slab = [&](double o, double d, double lo, double hi,
                              const Vec3& n_lo, const Vec3& n_hi) noexcept -> bool {
            if (std::abs(d) <= 1e-14) {
                return !(o < lo - 1e-12 || o > hi + 1e-12);
            }
            const double inv = 1.0 / d;
            double t1 = (lo - o) * inv;
            double t2 = (hi - o) * inv;
            Vec3 n = n_lo;
            if (t1 > t2) {
                const double tmp = t1;
                t1 = t2;
                t2 = tmp;
                n = n_hi;
            }
            if (t1 > t_min) {
                t_min = t1;
                hit_normal = n;
            }
            t_max = (t2 < t_max) ? t2 : t_max;
            return !(t_min > t_max + 1e-12);
        };

        if (!slab(ray.origin.x, ray.direction.x, min.x, max.x, Vec3{-1.0, 0.0, 0.0}, Vec3{1.0, 0.0, 0.0})) {
            return false;
        }
        if (!slab(ray.origin.y, ray.direction.y, min.y, max.y, Vec3{0.0, -1.0, 0.0}, Vec3{0.0, 1.0, 0.0})) {
            return false;
        }
        if (!slab(ray.origin.z, ray.direction.z, min.z, max.z, Vec3{0.0, 0.0, -1.0}, Vec3{0.0, 0.0, 1.0})) {
            return false;
        }

        const double t_hit = std::max(0.0, std::min(t_min, t_max));
        if (!(t_hit <= max_t + 1e-12)) {
            return false;
        }
        out = RayHit{t_hit, ray.point(t_hit), hit_normal};
        return true;
    }

    // Exact 6-face vertex layout matching Swift D4SimAABB.sixFaces (L186-198).
    void six_faces(Vec3 faces[6][4]) const noexcept {
        const double x0 = min.x, x1 = max.x;
        const double y0 = min.y, y1 = max.y;
        const double z0 = min.z, z1 = max.z;
        faces[0][0] = Vec3{x0, y0, z0}; faces[0][1] = Vec3{x0, y1, z0}; faces[0][2] = Vec3{x0, y1, z1}; faces[0][3] = Vec3{x0, y0, z1};
        faces[1][0] = Vec3{x1, y0, z0}; faces[1][1] = Vec3{x1, y0, z1}; faces[1][2] = Vec3{x1, y1, z1}; faces[1][3] = Vec3{x1, y1, z0};
        faces[2][0] = Vec3{x0, y0, z0}; faces[2][1] = Vec3{x1, y0, z0}; faces[2][2] = Vec3{x1, y0, z1}; faces[2][3] = Vec3{x0, y0, z1};
        faces[3][0] = Vec3{x0, y1, z0}; faces[3][1] = Vec3{x0, y1, z1}; faces[3][2] = Vec3{x1, y1, z1}; faces[3][3] = Vec3{x1, y1, z0};
        faces[4][0] = Vec3{x0, y0, z0}; faces[4][1] = Vec3{x0, y1, z0}; faces[4][2] = Vec3{x1, y1, z0}; faces[4][3] = Vec3{x1, y0, z0};
        faces[5][0] = Vec3{x0, y0, z1}; faces[5][1] = Vec3{x1, y0, z1}; faces[5][2] = Vec3{x1, y1, z1}; faces[5][3] = Vec3{x0, y1, z1};
    }
};

// ============================================================================
// Viewport, MinimapROI, Observer, Conventions, GroundPlane, CameraHomography
// ============================================================================

enum class FovConvention : uint32_t {
    Vertical = 0,
    Horizontal = 1,
    HorizontalAtReferenceAspect = 2
};

enum class PoseConvention : uint32_t {
    EyeOffsetFromPlayer = 0,
    EyeOffsetFromLookAt = 1
};

enum class Observer : uint32_t {
    Exploration = 0,
    Combat = 1,
    Throne = 2
};

inline constexpr double observer_scalar(Observer obs) noexcept {
    return kObserverScale[static_cast<uint32_t>(obs) <= 2u ? static_cast<uint32_t>(obs) : 0u];
}

inline constexpr Vec3 observer_look_at(Observer obs) noexcept {
    return kLookAt[static_cast<uint32_t>(obs) <= 2u ? static_cast<uint32_t>(obs) : 0u];
}

struct Viewport {
    double width = 1280.0;
    double frame_height = 754.0;
    double title_bar_pixels = 0.0;

    static bool make(double width_, double frame_height_, double title_bar_pixels_, Viewport& out) noexcept {
        if (!std::isfinite(width_) || !std::isfinite(frame_height_) || !std::isfinite(title_bar_pixels_) ||
            !(width_ > 0.0) || !(frame_height_ > 0.0) || !(title_bar_pixels_ >= 0.0) ||
            !(title_bar_pixels_ < frame_height_)) {
            return false;
        }
        out.width = width_;
        out.frame_height = frame_height_;
        out.title_bar_pixels = title_bar_pixels_;
        return true;
    }

    constexpr double content_height() const noexcept { return frame_height - title_bar_pixels; }
    constexpr double aspect() const noexcept { return width / content_height(); }

    bool frame_to_content(const Vec2& p, Vec2& out) const noexcept {
        if (!p.is_finite()) {
            return false;
        }
        const Vec2 q{p.x, (p.y * frame_height - title_bar_pixels) / content_height()};
        if (!q.is_finite()) {
            return false;
        }
        out = q;
        return true;
    }

    bool content_to_frame(const Vec2& p, Vec2& out) const noexcept {
        if (!p.is_finite()) {
            return false;
        }
        const Vec2 q{p.x, (p.y * content_height() + title_bar_pixels) / frame_height};
        if (!q.is_finite()) {
            return false;
        }
        out = q;
        return true;
    }

    bool content_to_capture_pixels(const Vec2& p, Vec2& out) const noexcept {
        if (!p.is_finite()) {
            return false;
        }
        const Vec2 q{p.x * width, title_bar_pixels + p.y * content_height()};
        if (!q.is_finite()) {
            return false;
        }
        out = q;
        return true;
    }

    bool frame_rect_to_content(const Rect2& r, Rect2& out) const noexcept {
        Vec2 lo, hi;
        if (!frame_to_content(Vec2{r.min_u, r.min_v}, lo) ||
            !frame_to_content(Vec2{r.max_u, r.max_v}, hi)) {
            return false;
        }
        return Rect2::make(lo.x, lo.y, hi.x, hi.y, out);
    }

    bool content_rect_to_frame(const Rect2& r, Rect2& out) const noexcept {
        Vec2 tl, br;
        if (!content_to_frame(Vec2{r.min_u, r.min_v}, tl) ||
            !content_to_frame(Vec2{r.max_u, r.max_v}, br)) {
            return false;
        }
        return Rect2::make(tl.x, tl.y, br.x, br.y, out);
    }
};

struct MinimapROI {
    double capture_width = 0.0;
    double capture_height = 0.0;
    double reference_short_side = 135.0;

    static bool make(const Rect2& frame_normalized_roi, const Viewport& vp,
                     double reference_short_side_, MinimapROI& out) noexcept {
        if (!std::isfinite(reference_short_side_) || !(reference_short_side_ > 0.0) ||
            !(frame_normalized_roi.min_u >= 0.0) || !(frame_normalized_roi.min_v >= 0.0) ||
            !(frame_normalized_roi.max_u <= 1.0) || !(frame_normalized_roi.max_v <= 1.0) ||
            !(frame_normalized_roi.max_u > frame_normalized_roi.min_u) ||
            !(frame_normalized_roi.max_v > frame_normalized_roi.min_v)) {
            return false;
        }
        const double cw = frame_normalized_roi.width() * vp.width;
        const double ch = frame_normalized_roi.height() * vp.frame_height;
        if (!std::isfinite(cw) || !std::isfinite(ch) || !(cw > 0.0) || !(ch > 0.0)) {
            return false;
        }
        out.capture_width = cw;
        out.capture_height = ch;
        out.reference_short_side = reference_short_side_;
        return true;
    }

    double capture_short_side() const noexcept { return std::min(capture_width, capture_height); }
    double reference_per_capture_pixel() const noexcept { return reference_short_side / capture_short_side(); }
    Vec2 capture_to_reference(const Vec2& p) const noexcept { return p * reference_per_capture_pixel(); }
    Vec2 reference_to_capture(const Vec2& p) const noexcept { return p / reference_per_capture_pixel(); }

    Vec2 goal_offset_to_reference(const Vec2& p) const noexcept {
        return capture_to_reference(Vec2{p.x * capture_width / 2.0, p.y * capture_height / 2.0});
    }

    Vec2 reference_to_goal_offset(const Vec2& p) const noexcept {
        const Vec2 c = reference_to_capture(p);
        return Vec2{2.0 * c.x / capture_width, 2.0 * c.y / capture_height};
    }

    bool patch_odom_to_reference(const Vec2& p, int patch_side, Vec2& out) const noexcept {
        if (patch_side <= 0 || !p.is_finite()) {
            return false;
        }
        out = p * (reference_short_side / static_cast<double>(patch_side));
        return out.is_finite();
    }

    double reference_scale_to_capture(double reference_pixels_per_world) const noexcept {
        return reference_pixels_per_world / reference_per_capture_pixel();
    }
};

struct GroundPlane {
    double offset_z = 0.0;
    double slope_east = 0.0;
    double slope_south = 0.0;

    static constexpr GroundPlane flat() noexcept { return GroundPlane{0.0, 0.0, 0.0}; }
    bool is_finite() const noexcept {
        return std::isfinite(offset_z) && std::isfinite(slope_east) && std::isfinite(slope_south);
    }
};

struct TeleportRange {
    double min_world = 0.0;
    double max_world = 1.0;

    static bool make(double min_w, double max_w, TeleportRange& out) noexcept {
        if (!std::isfinite(min_w) || !std::isfinite(max_w) ||
            !(min_w >= 0.0) || !(max_w >= min_w) || !(max_w > 0.0)) {
            return false;
        }
        out.min_world = min_w;
        out.max_world = max_w;
        return true;
    }
};

enum class RangePolicy : uint32_t {
    TargetOnly = 0,
    RequireLandingInRange = 1
};

struct ClickSolution {
    Vec2 content{};
    Vec2 map{};
    Vec2 requested{};
    Vec2 clamped_target{};
    double squared_error = 0.0;
};

struct CameraHomography {
    Viewport viewport{};
    Observer observer = Observer::Exploration;
    FovConvention fov_convention = FovConvention::Vertical;
    double reference_aspect = 16.0 / 9.0;
    PoseConvention pose_convention = PoseConvention::EyeOffsetFromPlayer;
    double map_scale = 1.0;
    double zoom_scalar = 1.0;
    GroundPlane plane{};
    Vec2 principal_point{0.5, 0.5};

    Vec3 eye{};
    Vec3 forward{};
    Vec3 right{};
    Vec3 up{};
    double focal_x = 0.0;
    double focal_y = 0.0;
    Mat3 map_to_content_matrix{};
    Mat3 content_to_map_matrix{};

    bool build(const Viewport& vp,
               Observer obs,
               FovConvention fov_conv,
               double ref_aspect,
               PoseConvention pose_conv,
               double map_scale_,
               bool has_zoom_scalar,
               double zoom_scalar_,
               const GroundPlane& plane_ = GroundPlane::flat(),
               const Vec2& principal_pt = Vec2{0.5, 0.5},
               double fov_rad = kFovRadians) noexcept {
        const double scalar = has_zoom_scalar ? zoom_scalar_ : observer_scalar(obs);
        if (!std::isfinite(scalar) || !(scalar > 0.0) ||
            !std::isfinite(map_scale_) || !(map_scale_ > 0.0) ||
            !std::isfinite(fov_rad) || !(fov_rad > 0.0) || !(fov_rad < kPi) ||
            !plane_.is_finite() || !principal_pt.is_finite()) {
            return false;
        }

        const double t = std::tan(fov_rad / 2.0);
        double tv = 0.0;
        switch (fov_conv) {
            case FovConvention::Vertical:
                tv = t;
                break;
            case FovConvention::Horizontal:
                tv = t / vp.aspect();
                break;
            case FovConvention::HorizontalAtReferenceAspect:
                if (!std::isfinite(ref_aspect) || !(ref_aspect > 0.0)) {
                    return false;
                }
                tv = t / ref_aspect;
                break;
        }
        const double th = tv * vp.aspect();
        if (!std::isfinite(th) || !std::isfinite(tv) || !(th > 0.0) || !(tv > 0.0)) {
            return false;
        }
        const double fx = 1.0 / (2.0 * th);
        const double fy = 1.0 / (2.0 * tv);
        const Vec3 tgt = observer_look_at(obs);
        const Vec3 c = (pose_conv == PoseConvention::EyeOffsetFromPlayer)
                           ? (kCameraOffset * scalar)
                           : (tgt + kCameraOffset * scalar);
        Vec3 f, r, u;
        if (!(tgt - c).normalized(f) ||
            !f.cross(Vec3{0.0, 0.0, 1.0}).normalized(r) ||
            !r.cross(f).normalized(u)) {
            return false;
        }
        const Vec3 nu = r * fx + f * principal_pt.x;
        const Vec3 nv = u * (-fy) + f * principal_pt.y;
        const Vec3 b0 = (kEastWorld + Vec3{0.0, 0.0, plane_.slope_east}) / map_scale_;
        const Vec3 b1 = (kSouthWorld + Vec3{0.0, 0.0, plane_.slope_south}) / map_scale_;
        const Vec3 origin_minus_eye = Vec3{0.0, 0.0, plane_.offset_z} - c;
        const Mat3 h{
            Vec3{nu.dot(b0), nu.dot(b1), nu.dot(origin_minus_eye)},
            Vec3{nv.dot(b0), nv.dot(b1), nv.dot(origin_minus_eye)},
            Vec3{f.dot(b0), f.dot(b1), f.dot(origin_minus_eye)}
        };
        Mat3 inv;
        if (!h.inverted(inv)) {
            return false;
        }

        viewport = vp;
        observer = obs;
        fov_convention = fov_conv;
        reference_aspect = ref_aspect;
        pose_convention = pose_conv;
        map_scale = map_scale_;
        zoom_scalar = scalar;
        plane = plane_;
        principal_point = principal_pt;
        eye = c;
        forward = f;
        right = r;
        up = u;
        focal_x = fx;
        focal_y = fy;
        map_to_content_matrix = h;
        content_to_map_matrix = inv;
        return true;
    }

    bool world_to_map(const Vec3& world, Vec2& out) const noexcept {
        if (!world.is_finite()) {
            return false;
        }
        const Vec2 p = Vec2{world.dot(kEastWorld), world.dot(kSouthWorld)} * map_scale;
        if (!p.is_finite()) {
            return false;
        }
        out = p;
        return true;
    }

    bool map_to_world(const Vec2& map, Vec3& out) const noexcept {
        if (!map.is_finite()) {
            return false;
        }
        const double e = map.x / map_scale;
        const double s = map.y / map_scale;
        const Vec3 w = kEastWorld * e + kSouthWorld * s +
                       Vec3{0.0, 0.0, plane.offset_z + plane.slope_east * e + plane.slope_south * s};
        if (!w.is_finite()) {
            return false;
        }
        out = w;
        return true;
    }

    bool world_to_content(const Vec3& world, Vec2& out) const noexcept {
        if (!world.is_finite()) {
            return false;
        }
        const Vec3 v = world - eye;
        const double depth = forward.dot(v);
        if (!std::isfinite(depth) || !(depth > 1e-9)) {
            return false;
        }
        const Vec2 p{
            principal_point.x + focal_x * right.dot(v) / depth,
            principal_point.y - focal_y * up.dot(v) / depth
        };
        if (!p.is_finite()) {
            return false;
        }
        out = p;
        return true;
    }

    bool player_foot_content(Vec2& out) const noexcept {
        return world_to_content(Vec3::zero(), out);
    }

    bool map_to_content(const Vec2& map, Vec2& out) const noexcept {
        if (!map.is_finite()) {
            return false;
        }
        const Vec3 p = map_to_content_matrix.homogeneous(map);
        if (!p.is_finite() || !(p.z > 1e-9)) {
            return false;
        }
        const Vec2 uv{p.x / p.z, p.y / p.z};
        if (!uv.is_finite()) {
            return false;
        }
        out = uv;
        return true;
    }

    bool content_to_map(const Vec2& content, Vec2& out) const noexcept {
        Vec2 m, check;
        if (!content.is_finite() || !content_to_map_matrix.project(content, m) || !map_to_content(m, check)) {
            return false;
        }
        out = m;
        return true;
    }

    bool content_to_world(const Vec2& content, Vec3& out) const noexcept {
        Vec2 m;
        if (!content_to_map(content, m)) {
            return false;
        }
        return map_to_world(m, out);
    }

    bool closest_click(const Vec2& target,
                       const Rect2* rects,
                       uint32_t rect_count,
                       const Rect2* bounds,
                       Vec2& out) const noexcept {
        if (!target.is_finite()) {
            return false;
        }
        bool has_best = false;
        Vec2 best{};
        double best_cost = std::numeric_limits<double>::infinity();
        for (uint32_t i = 0; i < rect_count; ++i) {
            Rect2 r = rects[i];
            if (bounds != nullptr) {
                if (!r.intersection(*bounds, r)) {
                    continue;
                }
            }
            const Vec2 p = r.clamped(target);
            const Vec2 delta = p - target;
            const double dx = delta.x * viewport.width;
            const double dy = delta.y * viewport.content_height();
            const double cost = dx * dx + dy * dy;
            if (std::isfinite(cost) && cost < best_cost) {
                best = p;
                best_cost = cost;
                has_best = true;
            }
        }
        if (has_best) {
            out = best;
        }
        return has_best;
    }

    static bool build_click_region(const Rect2& safe,
                                   const Rect2* blockers,
                                   uint32_t blocker_count,
                                   double clearance_pixels,
                                   const Viewport& vp,
                                   Rect2* out_rects,
                                   uint32_t max_out_rects,
                                   uint32_t& out_count) noexcept {
        if (!std::isfinite(clearance_pixels) || !(clearance_pixels > 0.0) ||
            out_rects == nullptr || max_out_rects == 0u) {
            return false;
        }
        constexpr uint32_t kCap = 128u;
        Rect2 buf[2][kCap];
        uint32_t cur = 0u;
        uint32_t cur_n = 0u;
        Rect2 init_piece;
        if (safe.intersection(Rect2::unit(), init_piece)) {
            buf[0][0] = init_piece;
            cur_n = 1u;
        }
        const double dx = clearance_pixels / vp.width;
        const double dy = clearance_pixels / vp.content_height();

        for (uint32_t b = 0; b < blocker_count; ++b) {
            Rect2 padded;
            if (!Rect2::make(blockers[b].min_u - dx, blockers[b].min_v - dy,
                             blockers[b].max_u + dx, blockers[b].max_v + dy, padded)) {
                return false;
            }
            const uint32_t nxt = cur ^ 1u;
            uint32_t nxt_n = 0u;
            for (uint32_t i = 0; i < cur_n; ++i) {
                const Rect2& p = buf[cur][i];
                Rect2 cut;
                if (!p.intersection(padded, cut)) {
                    if (nxt_n >= kCap) return false;
                    buf[nxt][nxt_n++] = p;
                    continue;
                }
                Rect2 cand;
                if (Rect2::make(p.min_u, p.min_v, cut.min_u, p.max_v, cand)) {
                    if (nxt_n >= kCap) return false;
                    buf[nxt][nxt_n++] = cand;
                }
                if (Rect2::make(cut.max_u, p.min_v, p.max_u, p.max_v, cand)) {
                    if (nxt_n >= kCap) return false;
                    buf[nxt][nxt_n++] = cand;
                }
                if (Rect2::make(cut.min_u, p.min_v, cut.max_u, cut.min_v, cand)) {
                    if (nxt_n >= kCap) return false;
                    buf[nxt][nxt_n++] = cand;
                }
                if (Rect2::make(cut.min_u, cut.max_v, cut.max_u, p.max_v, cand)) {
                    if (nxt_n >= kCap) return false;
                    buf[nxt][nxt_n++] = cand;
                }
            }
            cur = nxt;
            cur_n = nxt_n;
        }
        if (cur_n > max_out_rects) {
            return false;
        }
        for (uint32_t i = 0; i < cur_n; ++i) {
            out_rects[i] = buf[cur][i];
        }
        out_count = cur_n;
        return true;
    }

    // Zero-allocation exact constrained teleport click solver (exact port of Swift L419-607).
    bool solve_teleport(const Vec2& desired_map,
                        const TeleportRange& range,
                        const Rect2* rects,
                        uint32_t rect_count,
                        bool has_zero_direction,
                        const Vec2& zero_direction,
                        RangePolicy policy,
                        ClickSolution& out_sol) const noexcept {
        if (!desired_map.is_finite() ||
            !std::isfinite(map_scale) || !(map_scale > 0.0) ||
            !std::isfinite(range.min_world) || !std::isfinite(range.max_world) ||
            !(range.min_world >= 0.0) || !(range.max_world >= range.min_world)) {
            return false;
        }
        const double minimum = range.min_world * map_scale;
        const double maximum = range.max_world * map_scale;
        const double desired_length = desired_map.length();
        if (!std::isfinite(minimum) || !std::isfinite(maximum) || !std::isfinite(desired_length)) {
            return false;
        }

        Vec2 clamped_target{};
        if (desired_length > 0.0) {
            const double radius = std::min(std::max(desired_length, minimum), maximum);
            clamped_target = desired_map * (radius / desired_length);
        } else if (minimum > 0.0) {
            if (!has_zero_direction || !zero_direction.is_finite()) {
                return false;
            }
            const double dir_len = zero_direction.length();
            if (!std::isfinite(dir_len) || !(dir_len > 0.0)) {
                return false;
            }
            clamped_target = zero_direction * (minimum / dir_len);
        } else {
            clamped_target = desired_map;
        }

        const bool enforce_range = (policy == RangePolicy::RequireLandingInRange);
        const Vec2 objective = enforce_range ? desired_map : clamped_target;

        bool has_best = false;
        ClickSolution best{};
        double best_tie_distance = std::numeric_limits<double>::infinity();

        for (uint32_t ri = 0; ri < rect_count; ++ri) {
            Rect2 rect;
            if (!rects[ri].intersection(Rect2::unit(), rect)) {
                continue;
            }
            Vec2 image_corners[4];
            rect.corners(image_corners);

            Vec2 polygon[4];
            double denom_sign = 0.0;
            for (int c = 0; c < 4; ++c) {
                const Vec3 h = content_to_map_matrix.homogeneous(image_corners[c]);
                Vec2 pt;
                if (!std::isfinite(h.z) || !(std::abs(h.z) > 1e-12) ||
                    !content_to_map(image_corners[c], pt) || !pt.is_finite()) {
                    return false;
                }
                const double sign = (h.z > 0.0) ? 1.0 : -1.0;
                if (denom_sign != 0.0 && sign != denom_sign) {
                    return false;
                }
                denom_sign = sign;
                polygon[c] = pt;
            }

            double span = 1.0;
            for (int c = 0; c < 4; ++c) {
                const double l = polygon[c].length();
                if (!std::isfinite(l)) return false;
                if (l > span) span = l;
            }
            const double tolerance = 1e-9 * std::max(1.0, span);
            const double range_tolerance = 1e-9 * std::max(1.0, maximum);
            double signed_double_area = 0.0;
            for (int c = 0; c < 4; ++c) {
                signed_double_area += polygon[c].cross(polygon[(c + 1) & 3]);
            }
            if (!std::isfinite(signed_double_area) || !(std::abs(signed_double_area) > tolerance * tolerance)) {
                return false;
            }

            const auto in_range = [&](const Vec2& pt) noexcept -> bool {
                if (!enforce_range) return true;
                const double rad = pt.length();
                return std::isfinite(rad) && rad >= minimum - range_tolerance && rad <= maximum + range_tolerance;
            };

            const auto consider = [&](const Vec2& pt) noexcept {
                if (!pt.is_finite() || !in_range(pt) ||
                    !solver_polygon_contains(pt, polygon, tolerance)) {
                    return;
                }
                Vec2 projected;
                if (!map_to_content(pt, projected) || !projected.is_finite()) {
                    return;
                }
                const Vec2 content{
                    std::min(std::max(projected.x, rect.min_u), rect.max_u),
                    std::min(std::max(projected.y, rect.min_v), rect.max_v)
                };
                if (!((content - projected).length() <= 1e-9) || !rect.contains(content)) {
                    return;
                }
                Vec2 actual;
                if (!content_to_map(content, actual) || !actual.is_finite() ||
                    !in_range(actual) || !solver_polygon_contains(actual, polygon, tolerance)) {
                    return;
                }
                const double error = (actual - objective).length_squared();
                const double tie_dist = (actual - clamped_target).length_squared();
                if (!std::isfinite(error) || !std::isfinite(tie_dist)) {
                    return;
                }
                if (has_best) {
                    const double err_tol = 1e-12 * std::max(1.0, std::max(error, best.squared_error));
                    const bool better = (error < best.squared_error - err_tol) ||
                                        (std::abs(error - best.squared_error) <= err_tol && tie_dist < best_tie_distance);
                    if (!better) {
                        return;
                    }
                }
                best = ClickSolution{content, actual, desired_map, clamped_target, error};
                best_tie_distance = tie_dist;
                has_best = true;
            };

            consider(objective);
            consider(clamped_target);
            for (int c = 0; c < 4; ++c) {
                consider(polygon[c]);
            }
            for (int idx = 0; idx < 4; ++idx) {
                const Vec2 a = polygon[idx];
                const Vec2 b = polygon[(idx + 1) & 3];
                const Vec2 edge = b - a;
                const double denom = edge.length_squared();
                if (!std::isfinite(denom) || !(denom > 0.0)) {
                    continue;
                }
                const double frac = std::min(std::max((objective - a).dot(edge) / denom, 0.0), 1.0);
                consider(a + edge * frac);
                if (enforce_range) {
                    const double radii[2] = {minimum, maximum};
                    for (int k = 0; k < 2; ++k) {
                        Vec2 hits[2];
                        const uint32_t n_hits = solver_circle_intersections(a, b, radii[k], tolerance, hits);
                        for (uint32_t h = 0; h < n_hits; ++h) {
                            consider(hits[h]);
                        }
                    }
                }
            }
            if (enforce_range) {
                Vec2 circle_dir{1.0, 0.0};
                const double obj_len = objective.length();
                if (obj_len > 0.0) {
                    circle_dir = objective / obj_len;
                } else {
                    const double clamp_len = clamped_target.length();
                    if (clamp_len > 0.0) {
                        circle_dir = clamped_target / clamp_len;
                    }
                }
                consider(circle_dir * minimum);
                consider(circle_dir * maximum);
            }
        }

        if (has_best) {
            out_sol = best;
        }
        return has_best;
    }

private:
    static bool solver_polygon_contains(const Vec2& pt, const Vec2 polygon[4], double tolerance) noexcept {
        if (!pt.is_finite()) {
            return false;
        }
        bool has_pos = false;
        bool has_neg = false;
        for (int i = 0; i < 4; ++i) {
            const Vec2 a = polygon[i];
            const Vec2 edge = polygon[(i + 1) & 3] - a;
            const double cross = edge.cross(pt - a);
            const double threshold = tolerance * std::max(1.0, edge.length());
            if (!std::isfinite(cross)) {
                return false;
            }
            if (cross > threshold) has_pos = true;
            if (cross < -threshold) has_neg = true;
            if (has_pos && has_neg) return false;
        }
        return true;
    }

    static uint32_t solver_circle_intersections(const Vec2& a, const Vec2& b,
                                                double radius, double tolerance,
                                                Vec2 out_pts[2]) noexcept {
        if (!std::isfinite(radius) || !(radius >= 0.0)) {
            return 0u;
        }
        const Vec2 dir = b - a;
        const double aa = dir.length_squared();
        if (!std::isfinite(aa) || !(aa > 0.0)) {
            return 0u;
        }
        const double center_param = -a.dot(dir) / aa;
        const Vec2 closest = a + dir * center_param;
        const double delta = radius * radius - closest.length_squared();
        const double disc_tol = tolerance * std::max(1.0, radius * 2.0);
        if (!std::isfinite(delta) || !(delta >= -disc_tol)) {
            return 0u;
        }
        const double offset = std::sqrt(std::max(0.0, delta) / aa);
        const double params[2] = {center_param - offset, center_param + offset};
        uint32_t count = 0u;
        for (int i = 0; i < 2; ++i) {
            const double param = params[i];
            if (!std::isfinite(param) || param < -1e-10 || param > 1.0 + 1e-10) {
                continue;
            }
            const double bounded = std::min(std::max(param, 0.0), 1.0);
            const Vec2 pt = a + dir * bounded;
            if (pt.is_finite() && std::abs(pt.length() - radius) <= tolerance * 4.0) {
                out_pts[count++] = pt;
            }
        }
        return count;
    }
};

// ============================================================================
// CASC 3D Pinhole Perspective Camera (D4SimCamera)
// ============================================================================

struct BoxProjection {
    Rect2 bbox{};
    Vec2 samples[7]{};
    uint32_t sample_count = 0u;
};

struct CameraParams {
    Vec3 camera_offset = kCameraOffset;
    Vec3 look_offset = kLookAt[0];
    bool use_custom_offsets = false;

    double zoom_scalar = 0.0;        // <= 0 means use observer default scalar
    double fov_radians = kFovRadians;
    double reference_aspect = 16.0 / 9.0;
    double aspect = 1280.0 / 754.0;

    double principal_u = 0.5;
    double principal_v = 0.5;

    double near_depth = 0.05;
    double far_depth = 500.0;

    FovConvention fov_convention = FovConvention::Vertical;
    PoseConvention pose_convention = PoseConvention::EyeOffsetFromPlayer;
    Observer observer = Observer::Exploration;

    static CameraParams make_default(Observer obs = Observer::Exploration,
                                     double aspect_ = 1280.0 / 754.0,
                                     FovConvention fov_conv = FovConvention::Vertical,
                                     double ref_aspect = 16.0 / 9.0,
                                     PoseConvention pose_conv = PoseConvention::EyeOffsetFromPlayer,
                                     double fov_rad = kFovRadians,
                                     double zoom_override = 0.0,
                                     double near_d = 0.05,
                                     double far_d = 500.0) noexcept {
        CameraParams p;
        p.camera_offset = kCameraOffset;
        p.look_offset = observer_look_at(obs);
        p.use_custom_offsets = false;
        p.zoom_scalar = zoom_override;
        p.fov_radians = fov_rad;
        p.reference_aspect = ref_aspect;
        p.aspect = aspect_;
        p.principal_u = 0.5;
        p.principal_v = 0.5;
        p.near_depth = near_d;
        p.far_depth = far_d;
        p.fov_convention = fov_conv;
        p.pose_convention = pose_conv;
        p.observer = obs;
        return p;
    }
};

struct Camera {
    Vec3 player_position{};
    Vec3 position{};
    Vec3 target{};
    Vec3 forward{};
    Vec3 right{};
    Vec3 up{};

    double aspect = 1280.0 / 754.0;
    double tan_half_x = 0.0;
    double tan_half_y = 0.0;
    double near_depth = 0.05;
    double far_depth = 500.0;
    double zoom_scalar = 1.0;

    CameraParams params{};

    bool build(const Vec3& player, const CameraParams& cfg) noexcept {
        const double scalar = (cfg.zoom_scalar > 0.0) ? cfg.zoom_scalar : observer_scalar(cfg.observer);
        if (!player.is_finite() ||
            !std::isfinite(cfg.aspect) || !(cfg.aspect > 0.0) ||
            !std::isfinite(cfg.fov_radians) || !(cfg.fov_radians > 0.0) || !(cfg.fov_radians < kPi) ||
            !std::isfinite(scalar) || !(scalar > 0.0) ||
            !std::isfinite(cfg.near_depth) || !(cfg.near_depth > 1e-6) ||
            !std::isfinite(cfg.far_depth) || !(cfg.far_depth > cfg.near_depth) ||
            !std::isfinite(cfg.principal_u) || !std::isfinite(cfg.principal_v)) {
            return false;
        }

        const double t_half = std::tan(0.5 * cfg.fov_radians);
        double ty = 0.0;
        switch (cfg.fov_convention) {
            case FovConvention::Vertical:
                ty = t_half;
                break;
            case FovConvention::Horizontal:
                ty = t_half / cfg.aspect;
                break;
            case FovConvention::HorizontalAtReferenceAspect:
                if (!std::isfinite(cfg.reference_aspect) || !(cfg.reference_aspect > 0.0)) {
                    return false;
                }
                ty = t_half / cfg.reference_aspect;
                break;
        }
        const double tx = ty * cfg.aspect;
        if (!std::isfinite(tx) || !std::isfinite(ty) || !(tx > 0.0) || !(ty > 0.0)) {
            return false;
        }

        const Vec3 look_off = cfg.use_custom_offsets ? cfg.look_offset : observer_look_at(cfg.observer);
        const Vec3 cam_off = cfg.use_custom_offsets ? cfg.camera_offset : kCameraOffset;
        if (!look_off.is_finite() || !cam_off.is_finite()) {
            return false;
        }
        const Vec3 look_target = player + look_off;
        const Vec3 eye_pos = (cfg.pose_convention == PoseConvention::EyeOffsetFromPlayer)
                                 ? (player + cam_off * scalar)
                                 : (look_target + cam_off * scalar);

        Vec3 f, r, q;
        if (!(look_target - eye_pos).normalized(f) ||
            !f.cross(Vec3{0.0, 0.0, 1.0}).normalized(r) ||
            !r.cross(f).normalized(q)) {
            return false;
        }

        player_position = player;
        position = eye_pos;
        target = look_target;
        forward = f;
        right = r;
        up = q;
        aspect = cfg.aspect;
        tan_half_x = tx;
        tan_half_y = ty;
        near_depth = cfg.near_depth;
        far_depth = cfg.far_depth;
        zoom_scalar = scalar;
        params = cfg;
        params.zoom_scalar = scalar;
        return true;
    }

    bool moved_to(const Vec3& new_player, Camera& out, PhysicsMode mode = PhysicsMode::Casc3D) const noexcept {
        CameraParams next = params;
        if (mode == PhysicsMode::SwiftCompat) {
            next.fov_radians = kFovRadians;
        }
        return out.build(new_player, next);
    }

    bool ray(double u, double v, Ray& out) const noexcept {
        if (!std::isfinite(u) || !std::isfinite(v) ||
            u < 0.0 || u > 1.0 || v < 0.0 || v > 1.0) {
            return false;
        }
        const double sx = (params.principal_u == 0.5)
                              ? ((2.0 * u - 1.0) * tan_half_x)
                              : ((u - params.principal_u) * 2.0 * tan_half_x);
        const double sy = (params.principal_v == 0.5)
                              ? ((1.0 - 2.0 * v) * tan_half_y)
                              : ((params.principal_v - v) * 2.0 * tan_half_y);
        const Vec3 d = forward + right * sx + up * sy;
        out = Ray{position, d.unit()};
        return true;
    }

    bool clipped_ray(double u, double v, ClippedRay& out) const noexcept {
        Ray base;
        if (!ray(u, v, base)) {
            return false;
        }
        const double cos_theta = base.direction.dot(forward);
        if (!std::isfinite(cos_theta) || !(cos_theta > 1e-9)) {
            return false;
        }
        const double near_t = near_depth / cos_theta;
        const double far_t = far_depth / cos_theta;
        if (!(far_t > near_t)) {
            return false;
        }
        out.ray = Ray{position + base.direction * near_t, base.direction};
        out.max_t = far_t - near_t;
        return true;
    }

    bool project(const Vec3& world_point, Vec2& out) const noexcept {
        if (!world_point.is_finite()) {
            return false;
        }
        const Vec3 rel = world_point - position;
        const double depth = forward.dot(rel);
        if (!std::isfinite(depth) || !(depth > 1e-9)) {
            return false;
        }
        const double a = right.dot(rel);
        const double b = up.dot(rel);
        const double u = params.principal_u + a / (2.0 * depth * tan_half_x);
        const double v = params.principal_v - b / (2.0 * depth * tan_half_y);
        if (!std::isfinite(u) || !std::isfinite(v)) {
            return false;
        }
        out = Vec2{u, v};
        return true;
    }

    Vec3 to_camera_space(const Vec3& world_point) const noexcept {
        const Vec3 rel = world_point - position;
        return Vec3{right.dot(rel), up.dot(rel), forward.dot(rel)};
    }

    Vec3 from_camera_space(const Vec3& cam_point) const noexcept {
        return position + right * cam_point.x + up * cam_point.y + forward * cam_point.z;
    }

    bool project_clipped_box(const AABB& box,
                             BoxProjection& out,
                             PhysicsMode mode = PhysicsMode::SwiftCompat) const noexcept {
        const double near_z = near_depth;
        const double far_z = far_depth;
        const double tx = tan_half_x;
        const double ty = tan_half_y;

        const auto eval_plane = [near_z, far_z, tx, ty](int p, const Vec3& v) noexcept -> double {
            switch (p) {
                case 0: return v.z - near_z;
                case 1: return far_z - v.z;
                case 2: return v.x + v.z * tx;
                case 3: return v.z * tx - v.x;
                case 4: return v.z * ty - v.y;
                default: return v.y + v.z * ty;
            }
        };

        double min_u = std::numeric_limits<double>::infinity();
        double min_v = std::numeric_limits<double>::infinity();
        double max_u = -std::numeric_limits<double>::infinity();
        double max_v = -std::numeric_limits<double>::infinity();

        Vec3 face_centroids_cam[6];
        uint32_t centroid_count = 0u;
        Vec3 all_clipped_sum = Vec3::zero();
        uint32_t all_clipped_count = 0u;

        Vec3 faces[6][4];
        box.six_faces(faces);

        Vec3 poly[2][kMaxClipPolygonVerts];

        for (int fi = 0; fi < 6; ++fi) {
            uint32_t cur = 0u;
            uint32_t count = 4u;
            for (int vi = 0; vi < 4; ++vi) {
                poly[0][vi] = to_camera_space(faces[fi][vi]);
            }

            for (int pl = 0; pl < 6; ++pl) {
                if (count == 0u) break;
                const uint32_t nxt = cur ^ 1u;
                uint32_t out_n = 0u;

                Vec3 prev = poly[cur][count - 1u];
                double prev_val = eval_plane(pl, prev);
                for (uint32_t vi = 0; vi < count; ++vi) {
                    const Vec3 curr = poly[cur][vi];
                    const double curr_val = eval_plane(pl, curr);
                    const bool prev_in = (prev_val >= -1e-12);
                    const bool curr_in = (curr_val >= -1e-12);

                    if (curr_in) {
                        if (!prev_in) {
                            const double denom = prev_val - curr_val;
                            const double t = (std::abs(denom) > 1e-15)
                                                 ? std::min(1.0, std::max(0.0, prev_val / denom))
                                                 : 0.0;
                            if (out_n < kMaxClipPolygonVerts) {
                                poly[nxt][out_n++] = prev + (curr - prev) * t;
                            }
                        }
                        if (out_n < kMaxClipPolygonVerts) {
                            poly[nxt][out_n++] = curr;
                        }
                    } else if (prev_in) {
                        const double denom = prev_val - curr_val;
                        const double t = (std::abs(denom) > 1e-15)
                                             ? std::min(1.0, std::max(0.0, prev_val / denom))
                                             : 0.0;
                        if (out_n < kMaxClipPolygonVerts) {
                            poly[nxt][out_n++] = prev + (curr - prev) * t;
                        }
                    }
                    prev = curr;
                    prev_val = curr_val;
                }
                cur = nxt;
                count = out_n;
            }

            if (count == 0u) {
                continue;
            }

            Vec3 face_sum = Vec3::zero();
            for (uint32_t vi = 0; vi < count; ++vi) {
                const Vec3& v = poly[cur][vi];
                const double z = std::max(near_z, v.z);
                const double u = std::min(1.0, std::max(0.0, params.principal_u + v.x / (2.0 * z * tx)));
                const double sv = std::min(1.0, std::max(0.0, params.principal_v - v.y / (2.0 * z * ty)));
                min_u = std::min(min_u, u);
                max_u = std::max(max_u, u);
                min_v = std::min(min_v, sv);
                max_v = std::max(max_v, sv);
                face_sum = face_sum + v;
                all_clipped_sum = all_clipped_sum + v;
                ++all_clipped_count;
            }
            face_centroids_cam[centroid_count++] = face_sum / static_cast<double>(count);
        }

        if (all_clipped_count == 0u && mode == PhysicsMode::Casc3D) {
            const double zs[2] = {near_z, far_z};
            bool any_inside = false;
            bool all_inside = true;
            for (int iz = 0; iz < 2; ++iz) {
                const double z = zs[iz];
                const double hx = z * tx;
                const double hy = z * ty;
                for (int sx = -1; sx <= 1; sx += 2) {
                    for (int sy = -1; sy <= 1; sy += 2) {
                        const Vec3 wpt = from_camera_space(Vec3{sx * hx, sy * hy, z});
                        if (box.contains_point(wpt, 1e-9)) {
                            any_inside = true;
                        } else {
                            all_inside = false;
                        }
                    }
                }
            }
            if (all_inside || any_inside) {
                out.bbox = Rect2{0.0, 0.0, 1.0, 1.0};
                static constexpr double kFracs[7][2] = {
                    {0.5, 0.5}, {0.25, 0.25}, {0.75, 0.25},
                    {0.25, 0.75}, {0.75, 0.75}, {0.5, 0.2}, {0.5, 0.8}
                };
                for (uint32_t i = 0; i < 7u; ++i) {
                    out.samples[i] = Vec2{kFracs[i][0], kFracs[i][1]};
                }
                out.sample_count = 7u;
                return true;
            }
        }

        if (all_clipped_count == 0u ||
            !std::isfinite(min_u) || !std::isfinite(max_u) ||
            !std::isfinite(min_v) || !std::isfinite(max_v) ||
            !(max_u - min_u > 1e-6) || !(max_v - min_v > 1e-6)) {
            return false;
        }

        uint32_t sample_count = 0u;
        const auto append_camera_sample = [&](const Vec3& cam_pt) noexcept {
            if (sample_count >= 7u) return;
            const double z = std::max(near_z, cam_pt.z);
            const double u = std::min(1.0, std::max(0.0, params.principal_u + cam_pt.x / (2.0 * z * tx)));
            const double v = std::min(1.0, std::max(0.0, params.principal_v - cam_pt.y / (2.0 * z * ty)));
            const Vec2 uv{u, v};
            for (uint32_t i = 0; i < sample_count; ++i) {
                if ((out.samples[i] - uv).length_squared() <= 1e-12) {
                    return;
                }
            }
            out.samples[sample_count++] = uv;
        };

        const Vec3 box_center_cam = to_camera_space(box.center());
        bool center_inside = true;
        for (int pl = 0; pl < 6; ++pl) {
            if (!(eval_plane(pl, box_center_cam) >= 0.0)) {
                center_inside = false;
                break;
            }
        }
        if (center_inside) {
            append_camera_sample(box_center_cam);
        } else {
            append_camera_sample(all_clipped_sum / static_cast<double>(all_clipped_count));
        }

        for (uint32_t i = 0; i < centroid_count && sample_count < 7u; ++i) {
            append_camera_sample(face_centroids_cam[i]);
        }

        static constexpr double kFracs[7][2] = {
            {0.5, 0.5}, {0.25, 0.25}, {0.75, 0.25},
            {0.25, 0.75}, {0.75, 0.75}, {0.5, 0.2}, {0.5, 0.8}
        };
        while (sample_count < 7u) {
            const uint32_t idx = sample_count;
            const double fu = kFracs[idx % 7u][0];
            const double fv = kFracs[idx % 7u][1];
            out.samples[sample_count++] = Vec2{
                min_u + (max_u - min_u) * fu,
                min_v + (max_v - min_v) * fv
            };
        }

        out.bbox = Rect2{min_u, min_v, max_u, max_v};
        out.sample_count = 7u;
        return true;
    }
};

// ============================================================================
// Sparse Multi-Layer Overhang Structures & CellFlags (Casc3D)
// ============================================================================

enum SurfaceFlags : uint32_t {
    SURFACE_WALKABLE = 1u << 0,
    SURFACE_OPAQUE = 1u << 1,
    SURFACE_TP_BLOCKING = 1u << 2
};

enum CellFlags : uint8_t {
    CELL_VOID       = 0u,
    CELL_WALKABLE   = 1u << 0,
    CELL_SOLID_WALL = 1u << 1,
    CELL_MULTILAYER = 1u << 2
};

struct VerticalInterval {
    double z_min = 0.0;
    double z_max = 0.0;
    uint32_t flags = 0u;
    uint32_t surface_id = 0u;
};

struct SparseColumn {
    uint32_t first_interval = 0u;
    uint16_t interval_count = 0u;
    uint16_t flags = 0u;
};

struct OverhangView {
    const uint8_t* overhang_mask = nullptr;
    const SparseColumn* columns = nullptr;
    const VerticalInterval* intervals = nullptr;
    const uint32_t* cell_to_sparse_column = nullptr;
    uint32_t sparse_column_count = 0u;
    uint32_t interval_count = 0u;
};

// ============================================================================
// Continuous Diagonal-Triangulated HeightfieldView & Exact First-Hit DDA
// ============================================================================

struct HeightfieldView {
    const double* vertex_heights = nullptr;
    const float* vertex_heights_f32 = nullptr;
    const uint8_t* walkable = nullptr;
    const uint8_t* cell_flags = nullptr;
    const uint8_t* overhang_mask = nullptr;
    const OverhangView* overhang_view = nullptr;

    int32_t cols = 0;
    int32_t rows = 0;
    Vec2 origin{0.0, 0.0};
    double cell_size = 1.0;

    bool is_valid() const noexcept {
        return cols > 0 && rows > 0 &&
               origin.is_finite() && std::isfinite(cell_size) && cell_size > 0.0 &&
               (vertex_heights != nullptr || vertex_heights_f32 != nullptr) &&
               walkable != nullptr;
    }

    constexpr int32_t vertex_stride() const noexcept { return cols + 1; }
    constexpr double max_x() const noexcept { return origin.x + static_cast<double>(cols) * cell_size; }
    constexpr double max_y() const noexcept { return origin.y + static_cast<double>(rows) * cell_size; }

    inline double vertex_z_raw(int32_t vx, int32_t vy) const noexcept {
        const size_t idx = static_cast<size_t>(vy) * static_cast<size_t>(cols + 1) + static_cast<size_t>(vx);
        if (__builtin_expect(vertex_heights != nullptr, 1)) {
            return vertex_heights[idx];
        }
        return static_cast<double>(vertex_heights_f32[idx]);
    }

    inline bool is_walkable_cell(int32_t ix, int32_t iy) const noexcept {
        return ix >= 0 && iy >= 0 && ix < cols && iy < rows &&
               walkable[static_cast<size_t>(iy) * static_cast<size_t>(cols) + static_cast<size_t>(ix)] != 0u;
    }

    inline bool is_solid_wall_cell(int32_t ix, int32_t iy, PhysicsMode mode = PhysicsMode::SwiftCompat) const noexcept {
        if (ix < 0 || iy < 0 || ix >= cols || iy >= rows) {
            return false;
        }
        if (mode == PhysicsMode::Casc3D && cell_flags != nullptr) {
            return (cell_flags[static_cast<size_t>(iy) * static_cast<size_t>(cols) + static_cast<size_t>(ix)] & CELL_SOLID_WALL) != 0u;
        }
        return walkable[static_cast<size_t>(iy) * static_cast<size_t>(cols) + static_cast<size_t>(ix)] == 0u;
    }

    inline bool is_overhang_cell(int32_t ix, int32_t iy) const noexcept {
        if (ix < 0 || iy < 0 || ix >= cols || iy >= rows) {
            return false;
        }
        const uint8_t* mask = (overhang_view != nullptr && overhang_view->overhang_mask != nullptr)
                                  ? overhang_view->overhang_mask
                                  : overhang_mask;
        if (mask == nullptr) {
            return false;
        }
        return mask[static_cast<size_t>(iy) * static_cast<size_t>(cols) + static_cast<size_t>(ix)] != 0u;
    }

    bool is_walkable_world(const Vec2& point) const noexcept {
        if (!is_valid() || !point.is_finite()) {
            return false;
        }
        const double gx = (point.x - origin.x) / cell_size;
        const double gy = (point.y - origin.y) / cell_size;
        if (!(gx >= 0.0 && gy >= 0.0 && gx < static_cast<double>(cols) && gy < static_cast<double>(rows))) {
            return false;
        }
        return is_walkable_cell(static_cast<int32_t>(std::floor(gx)),
                                static_cast<int32_t>(std::floor(gy)));
    }

    inline Vec3 vertex(int32_t ix, int32_t iy) const noexcept {
        const int32_t cx = std::min(cols, std::max(0, ix));
        const int32_t cy = std::min(rows, std::max(0, iy));
        return Vec3{
            origin.x + static_cast<double>(cx) * cell_size,
            origin.y + static_cast<double>(cy) * cell_size,
            vertex_z_raw(cx, cy)
        };
    }

    double height(double x, double y) const noexcept {
        const double gx = std::min(static_cast<double>(cols), std::max(0.0, (x - origin.x) / cell_size));
        const double gy = std::min(static_cast<double>(rows), std::max(0.0, (y - origin.y) / cell_size));
        const int32_t ix = std::min(cols - 1, std::max(0, static_cast<int32_t>(std::floor(gx))));
        const int32_t iy = std::min(rows - 1, std::max(0, static_cast<int32_t>(std::floor(gy))));
        const double a = gx - static_cast<double>(ix);
        const double b = gy - static_cast<double>(iy);

        const double z00 = vertex_z_raw(ix, iy);
        const double z10 = vertex_z_raw(ix + 1, iy);
        const double z11 = vertex_z_raw(ix + 1, iy + 1);
        const double z01 = vertex_z_raw(ix, iy + 1);

        if (b <= a) {
            return z00 + a * (z10 - z00) + b * (z11 - z10);
        }
        return z00 + a * (z11 - z01) + b * (z01 - z00);
    }

    double height(const Vec2& p) const noexcept { return height(p.x, p.y); }

    Vec2 triangle_gradient(double x, double y) const noexcept {
        const double gx = std::min(static_cast<double>(cols), std::max(0.0, (x - origin.x) / cell_size));
        const double gy = std::min(static_cast<double>(rows), std::max(0.0, (y - origin.y) / cell_size));
        const int32_t ix = std::min(cols - 1, std::max(0, static_cast<int32_t>(std::floor(gx))));
        const int32_t iy = std::min(rows - 1, std::max(0, static_cast<int32_t>(std::floor(gy))));
        const double a = gx - static_cast<double>(ix);
        const double b = gy - static_cast<double>(iy);

        const double z00 = vertex_z_raw(ix, iy);
        const double z10 = vertex_z_raw(ix + 1, iy);
        const double z11 = vertex_z_raw(ix + 1, iy + 1);
        const double z01 = vertex_z_raw(ix, iy + 1);

        if (b <= a) {
            return Vec2{(z10 - z00) / cell_size, (z11 - z10) / cell_size};
        }
        return Vec2{(z11 - z01) / cell_size, (z01 - z00) / cell_size};
    }

    bool resolve_overhang_support(int32_t ix, int32_t iy,
                                  uint32_t desired_surface_id,
                                  double current_z,
                                  double max_step_up,
                                  double max_step_down,
                                  double player_height,
                                  double headroom_clearance,
                                  double& out_z,
                                  uint32_t& out_surface_id) const noexcept {
        if (overhang_view == nullptr || overhang_view->cell_to_sparse_column == nullptr ||
            overhang_view->columns == nullptr || overhang_view->intervals == nullptr) {
            return false;
        }
        if (ix < 0 || iy < 0 || ix >= cols || iy >= rows) {
            return false;
        }
        const size_t cell_idx = static_cast<size_t>(iy) * static_cast<size_t>(cols) + static_cast<size_t>(ix);
        const uint32_t col_idx = overhang_view->cell_to_sparse_column[cell_idx];
        if (col_idx >= overhang_view->sparse_column_count) {
            return false;
        }
        const SparseColumn& col = overhang_view->columns[col_idx];
        if (col.first_interval + col.interval_count > overhang_view->interval_count) {
            return false;
        }

        const auto has_headroom = [&](uint32_t self_idx, double support_z) noexcept -> bool {
            const double needed_top = support_z + player_height + headroom_clearance;
            for (uint16_t k = 0; k < col.interval_count; ++k) {
                const uint32_t idx = col.first_interval + k;
                if (idx == self_idx) continue;
                const VerticalInterval& other = overhang_view->intervals[idx];
                if (other.z_max > support_z + 1e-9 && other.z_min < needed_top - 1e-9) {
                    return false;
                }
            }
            return true;
        };

        for (uint16_t k = 0; k < col.interval_count; ++k) {
            const uint32_t idx = col.first_interval + k;
            const VerticalInterval& iv = overhang_view->intervals[idx];
            if ((iv.flags & SURFACE_WALKABLE) == 0u) continue;
            if (iv.surface_id == desired_surface_id) {
                const double dz = iv.z_max - current_z;
                if (dz <= max_step_up + 1e-9 && dz >= -max_step_down - 1e-9 &&
                    has_headroom(idx, iv.z_max)) {
                    out_z = iv.z_max;
                    out_surface_id = iv.surface_id;
                    return true;
                }
            }
        }
        bool found = false;
        double best_abs_dz = std::numeric_limits<double>::infinity();
        for (uint16_t k = 0; k < col.interval_count; ++k) {
            const uint32_t idx = col.first_interval + k;
            const VerticalInterval& iv = overhang_view->intervals[idx];
            if ((iv.flags & SURFACE_WALKABLE) == 0u) continue;
            const double dz = iv.z_max - current_z;
            if (dz <= max_step_up + 1e-9 && dz >= -max_step_down - 1e-9 &&
                has_headroom(idx, iv.z_max)) {
                const double adz = std::abs(dz);
                if (adz < best_abs_dz) {
                    best_abs_dz = adz;
                    out_z = iv.z_max;
                    out_surface_id = iv.surface_id;
                    found = true;
                }
            }
        }
        return found;
    }

    AABB wall_aabb(int32_t ix, int32_t iy, double wall_height) const noexcept {
        const double z00 = vertex_z_raw(ix, iy);
        const double z10 = vertex_z_raw(ix + 1, iy);
        const double z11 = vertex_z_raw(ix + 1, iy + 1);
        const double z01 = vertex_z_raw(ix, iy + 1);
        const double lo_z = std::min(std::min(z00, z10), std::min(z11, z01)) - 0.5;
        const double hi_z = std::max(std::max(z00, z10), std::max(z11, z01)) + std::max(0.1, wall_height);
        const double x0 = origin.x + static_cast<double>(ix) * cell_size;
        const double y0 = origin.y + static_cast<double>(iy) * cell_size;
        return AABB{Vec3{x0, y0, lo_z}, Vec3{x0 + cell_size, y0 + cell_size, hi_z}};
    }

    static bool triangle_hit(const Ray& ray,
                             const Vec3& v0,
                             const Vec3& v1,
                             const Vec3& v2,
                             double min_t,
                             double max_t,
                             RayHit& out) noexcept {
        const Vec3 e1 = v1 - v0;
        const Vec3 e2 = v2 - v0;
        const Vec3 n = e1.cross(e2);
        const double nn = n.length_squared();
        if (!(nn > 1e-24)) {
            return false;
        }
        const double denom = n.dot(ray.direction);
        if (!(std::abs(denom) > 1e-14)) {
            return false;
        }
        const double t = n.dot(v0 - ray.origin) / denom;
        if (!std::isfinite(t) || t < std::max(0.0, min_t - 1e-7) || t > max_t + 1e-7) {
            return false;
        }
        const Vec3 hit_point = ray.point(t);
        const Vec3 w = hit_point - v0;
        const double u_bary = w.cross(e2).dot(n) / nn;
        const double v_bary = e1.cross(w).dot(n) / nn;
        const double w_bary = 1.0 - u_bary - v_bary;
        constexpr double tol = 1e-8;
        if (u_bary < -tol || v_bary < -tol || w_bary < -tol) {
            return false;
        }
        Vec3 normal = n / std::sqrt(nn);
        if (normal.z < 0.0) {
            normal = -normal;
        }
        out = RayHit{std::max(0.0, t), hit_point, normal};
        return true;
    }

    // Exact corner- and grid-line-tight 2D XY DDA visiting cells in ray order (Swift L701-876).
    template <class Visitor>
    bool first_cell_hit(const Ray& ray, double max_t, Visitor&& visitor, RayHit& out) const noexcept {
        if (!is_valid() || !std::isfinite(max_t) || max_t < 0.0 ||
            !ray.origin.is_finite() || !ray.direction.is_finite()) {
            return false;
        }

        const double min_bound_x = origin.x;
        const double max_bound_x = max_x();
        const double min_bound_y = origin.y;
        const double max_bound_y = max_y();

        double tx0 = -std::numeric_limits<double>::infinity();
        double tx1 = std::numeric_limits<double>::infinity();
        if (std::abs(ray.direction.x) <= 1e-14) {
            if (ray.origin.x < min_bound_x - 1e-12 || ray.origin.x > max_bound_x + 1e-12) {
                return false;
            }
        } else {
            const double inv_x = 1.0 / ray.direction.x;
            const double a = (min_bound_x - ray.origin.x) * inv_x;
            const double b = (max_bound_x - ray.origin.x) * inv_x;
            tx0 = std::min(a, b);
            tx1 = std::max(a, b);
        }

        double ty0 = -std::numeric_limits<double>::infinity();
        double ty1 = std::numeric_limits<double>::infinity();
        if (std::abs(ray.direction.y) <= 1e-14) {
            if (ray.origin.y < min_bound_y - 1e-12 || ray.origin.y > max_bound_y + 1e-12) {
                return false;
            }
        } else {
            const double inv_y = 1.0 / ray.direction.y;
            const double a = (min_bound_y - ray.origin.y) * inv_y;
            const double b = (max_bound_y - ray.origin.y) * inv_y;
            ty0 = std::min(a, b);
            ty1 = std::max(a, b);
        }

        const double t_enter = std::max(0.0, std::max(tx0, ty0));
        const double t_exit = std::min(max_t, std::min(tx1, ty1));
        if (!std::isfinite(t_enter) || !std::isfinite(t_exit) || !(t_enter <= t_exit + 1e-12)) {
            return false;
        }

        const double start_t = std::min(t_enter, t_exit);
        const double gx = std::min(static_cast<double>(cols),
                                   std::max(0.0, (ray.origin.x + ray.direction.x * start_t - min_bound_x) / cell_size));
        const double gy = std::min(static_cast<double>(rows),
                                   std::max(0.0, (ray.origin.y + ray.direction.y * start_t - min_bound_y) / cell_size));

        if (std::abs(ray.direction.x) <= 1e-14 && std::abs(ray.direction.y) <= 1e-14) {
            const int32_t cx = std::min(cols - 1, std::max(0, static_cast<int32_t>(std::floor(gx))));
            const int32_t cy = std::min(rows - 1, std::max(0, static_cast<int32_t>(std::floor(gy))));
            int32_t x_cands[2];
            int32_t x_count = 0;
            const double rx = std::round(gx);
            if (std::abs(gx - rx) <= 1e-9) {
                const int32_t ri = static_cast<int32_t>(rx);
                x_cands[0] = std::max(0, ri - 1);
                x_cands[1] = std::min(cols - 1, ri);
                x_count = 2;
            } else {
                x_cands[0] = cx;
                x_count = 1;
            }

            int32_t y_cands[2];
            int32_t y_count = 0;
            const double ry = std::round(gy);
            if (std::abs(gy - ry) <= 1e-9) {
                const int32_t ri = static_cast<int32_t>(ry);
                y_cands[0] = std::max(0, ri - 1);
                y_cands[1] = std::min(rows - 1, ri);
                y_count = 2;
            } else {
                y_cands[0] = cy;
                y_count = 1;
            }

            bool has_best = false;
            RayHit best{};
            for (int32_t yi = 0; yi < y_count; ++yi) {
                for (int32_t xi = 0; xi < x_count; ++xi) {
                    RayHit h;
                    if (visitor(x_cands[xi], y_cands[yi], start_t, t_exit, h)) {
                        if (!has_best || h.t < best.t) {
                            best = h;
                            has_best = true;
                        }
                    }
                }
            }
            if (has_best) {
                out = best;
            }
            return has_best;
        }

        const int32_t step_x = (ray.direction.x > 1e-14) ? 1 : ((ray.direction.x < -1e-14) ? -1 : 0);
        const int32_t step_y = (ray.direction.y > 1e-14) ? 1 : ((ray.direction.y < -1e-14) ? -1 : 0);

        int32_t ix = 0;
        const double rx = std::round(gx);
        if (step_x < 0 && std::abs(gx - rx) <= 1e-12) {
            ix = std::min(cols - 1, std::max(0, static_cast<int32_t>(rx) - 1));
        } else {
            ix = std::min(cols - 1, std::max(0, static_cast<int32_t>(std::floor(gx))));
        }

        int32_t iy = 0;
        const double ry = std::round(gy);
        if (step_y < 0 && std::abs(gy - ry) <= 1e-12) {
            iy = std::min(rows - 1, std::max(0, static_cast<int32_t>(ry) - 1));
        } else {
            iy = std::min(rows - 1, std::max(0, static_cast<int32_t>(std::floor(gy))));
        }

        int32_t straddle_x = -1;
        if (step_x == 0 && std::abs(gx - rx) <= 1e-9) {
            const int32_t line = static_cast<int32_t>(rx);
            if (line > 0 && line < cols) {
                straddle_x = (ix == line) ? (line - 1) : line;
            }
        }
        int32_t straddle_y = -1;
        if (step_y == 0 && std::abs(gy - ry) <= 1e-9) {
            const int32_t line = static_cast<int32_t>(ry);
            if (line > 0 && line < rows) {
                straddle_y = (iy == line) ? (line - 1) : line;
            }
        }

        const double t_delta_x = (step_x != 0) ? (cell_size / std::abs(ray.direction.x))
                                               : std::numeric_limits<double>::infinity();
        const double t_delta_y = (step_y != 0) ? (cell_size / std::abs(ray.direction.y))
                                               : std::numeric_limits<double>::infinity();

        double t_max_x = std::numeric_limits<double>::infinity();
        if (step_x > 0) {
            const double next_x = min_bound_x + static_cast<double>(ix + 1) * cell_size;
            t_max_x = std::max(start_t, (next_x - ray.origin.x) / ray.direction.x);
        } else if (step_x < 0) {
            const double next_x = min_bound_x + static_cast<double>(ix) * cell_size;
            t_max_x = std::max(start_t, (next_x - ray.origin.x) / ray.direction.x);
        }

        double t_max_y = std::numeric_limits<double>::infinity();
        if (step_y > 0) {
            const double next_y = min_bound_y + static_cast<double>(iy + 1) * cell_size;
            t_max_y = std::max(start_t, (next_y - ray.origin.y) / ray.direction.y);
        } else if (step_y < 0) {
            const double next_y = min_bound_y + static_cast<double>(iy) * cell_size;
            t_max_y = std::max(start_t, (next_y - ray.origin.y) / ray.direction.y);
        }

        double cur_t = start_t;
        const int32_t max_iterations = 2 * (cols + rows) + 8;
        int32_t iter = 0;

        while (iter < max_iterations && ix >= 0 && ix < cols && iy >= 0 && iy < rows) {
            ++iter;
            const double next_cross = std::min(t_max_x, t_max_y);
            const double seg_end = std::min(t_exit, next_cross);
            const bool corner_tie = (step_x != 0 && step_y != 0 &&
                                     std::abs(t_max_x - t_max_y) <= 1e-9 * std::max(1.0, next_cross) &&
                                     next_cross <= t_exit + 1e-9);

            bool has_best = false;
            RayHit best{};
            const auto consider = [&](int32_t cx, int32_t cy, double b_t, double e_t) noexcept {
                if (cx < 0 || cx >= cols || cy < 0 || cy >= rows) {
                    return;
                }
                RayHit hit;
                if (visitor(cx, cy, b_t, e_t, hit)) {
                    if (!has_best || hit.t < best.t) {
                        best = hit;
                        has_best = true;
                    }
                }
            };

            consider(ix, iy, cur_t, seg_end);
            if (straddle_x >= 0) consider(straddle_x, iy, cur_t, seg_end);
            if (straddle_y >= 0) consider(ix, straddle_y, cur_t, seg_end);

            if (corner_tie) {
                const double flank_b = std::max(0.0, seg_end - 1e-7);
                const double flank_e = std::min(t_exit, seg_end + 1e-7);
                consider(ix + step_x, iy, flank_b, flank_e);
                consider(ix, iy + step_y, flank_b, flank_e);
            }

            if (has_best && best.t <= seg_end + 1e-6) {
                out = best;
                return true;
            }
            if (next_cross > t_exit + 1e-12) {
                break;
            }

            cur_t = seg_end;
            if (corner_tie) {
                ix += step_x;
                iy += step_y;
                t_max_x += t_delta_x;
                t_max_y += t_delta_y;
            } else if (t_max_x < t_max_y) {
                ix += step_x;
                t_max_x += t_delta_x;
            } else {
                iy += step_y;
                t_max_y += t_delta_y;
            }
        }
        return false;
    }

    bool intersect(const Ray& ray, double max_t, RayHit& out) const noexcept {
        return first_cell_hit(
            ray, max_t,
            [this, &ray](int32_t ix, int32_t iy, double begin, double end, RayHit& hit) noexcept -> bool {
                const double x0 = origin.x + static_cast<double>(ix) * cell_size;
                const double x1 = origin.x + static_cast<double>(ix + 1) * cell_size;
                const double y0 = origin.y + static_cast<double>(iy) * cell_size;
                const double y1 = origin.y + static_cast<double>(iy + 1) * cell_size;
                const Vec3 a{x0, y0, vertex_z_raw(ix, iy)};
                const Vec3 b{x1, y0, vertex_z_raw(ix + 1, iy)};
                const Vec3 c{x1, y1, vertex_z_raw(ix + 1, iy + 1)};
                const Vec3 d{x0, y1, vertex_z_raw(ix, iy + 1)};
                RayHit h0, h1;
                const bool ok0 = triangle_hit(ray, a, b, c, begin, end, h0);
                const bool ok1 = triangle_hit(ray, a, c, d, begin, end, h1);
                if (ok0 && ok1) {
                    hit = (h0.t <= h1.t) ? h0 : h1;
                    return true;
                }
                if (ok0) {
                    hit = h0;
                    return true;
                }
                if (ok1) {
                    hit = h1;
                    return true;
                }
                return false;
            },
            out);
    }

    bool intersect_walls(const Ray& ray, double wall_height, double max_t, RayHit& out,
                         PhysicsMode mode = PhysicsMode::SwiftCompat) const noexcept {
        return first_cell_hit(
            ray, max_t,
            [this, &ray, wall_height, max_t, mode](int32_t ix, int32_t iy, double begin, double end, RayHit& hit) noexcept -> bool {
                if (!is_solid_wall_cell(ix, iy, mode)) {
                    return false;
                }
                const AABB box = wall_aabb(ix, iy, wall_height);
                RayHit h;
                if (!box.intersect(ray, std::min(max_t, end + 1e-6), h)) {
                    return false;
                }
                if (h.t < std::max(0.0, begin - 1e-6)) {
                    return false;
                }
                hit = h;
                return true;
            },
            out);
    }

    bool intersect_overhangs(const Ray& ray, uint32_t required_flag, double max_t, RayHit& out) const noexcept {
        if (overhang_view == nullptr || overhang_view->cell_to_sparse_column == nullptr ||
            overhang_view->columns == nullptr || overhang_view->intervals == nullptr) {
            return false;
        }
        return first_cell_hit(
            ray, max_t,
            [this, &ray, required_flag, max_t](int32_t ix, int32_t iy, double begin, double end, RayHit& hit) noexcept -> bool {
                if (!is_overhang_cell(ix, iy)) {
                    return false;
                }
                const size_t cell_idx = static_cast<size_t>(iy) * static_cast<size_t>(cols) + static_cast<size_t>(ix);
                const uint32_t col_idx = overhang_view->cell_to_sparse_column[cell_idx];
                if (col_idx >= overhang_view->sparse_column_count) {
                    return false;
                }
                const SparseColumn& col = overhang_view->columns[col_idx];
                if (col.first_interval + col.interval_count > overhang_view->interval_count) {
                    return false;
                }
                const double x0 = origin.x + static_cast<double>(ix) * cell_size;
                const double y0 = origin.y + static_cast<double>(iy) * cell_size;
                bool has_best = false;
                RayHit best{};
                for (uint16_t k = 0; k < col.interval_count; ++k) {
                    const VerticalInterval& iv = overhang_view->intervals[col.first_interval + k];
                    if ((iv.flags & required_flag) == 0u) continue;
                    const AABB box{Vec3{x0, y0, iv.z_min}, Vec3{x0 + cell_size, y0 + cell_size, iv.z_max}};
                    RayHit h;
                    if (box.intersect(ray, std::min(max_t, end + 1e-6), h) &&
                        h.t >= std::max(0.0, begin - 1e-6)) {
                        if (!has_best || h.t < best.t) {
                            best = h;
                            has_best = true;
                        }
                    }
                }
                if (has_best) {
                    hit = best;
                }
                return has_best;
            },
            out);
    }

    static void fill_planar_heights(int32_t cols_,
                                    int32_t rows_,
                                    const Vec2& origin_,
                                    double cell_size_,
                                    const GroundPlane& plane,
                                    double* out_heights) noexcept {
        for (int32_t vy = 0; vy <= rows_; ++vy) {
            const double y = origin_.y + static_cast<double>(vy) * cell_size_;
            for (int32_t vx = 0; vx <= cols_; ++vx) {
                const double x = origin_.x + static_cast<double>(vx) * cell_size_;
                const Vec3 p{x, y, 0.0};
                const double e = p.dot(kEastWorld);
                const double s = p.dot(kSouthWorld);
                out_heights[static_cast<size_t>(vy) * static_cast<size_t>(cols_ + 1) + static_cast<size_t>(vx)] =
                    plane.offset_z + plane.slope_east * e + plane.slope_south * s;
            }
        }
    }
};

// ============================================================================
// Actors, Rules, Outcomes, Detections
// ============================================================================

enum class ActorKind : uint32_t {
    ClosedDoor = 0,
    BreakableObstacle = 1,
    Pillar = 2,
    Gate = 3,
    Altar = 4,
    RedPortal = 5
};

enum class DetectionKind : uint32_t {
    Gate = 0,
    Altar = 1,
    RedPortal = 2,
    InteractPrompt = 3,
    Obstacle = 4
};

inline constexpr DetectionKind detection_kind_for_actor(ActorKind k) noexcept {
    switch (k) {
        case ActorKind::ClosedDoor:
        case ActorKind::BreakableObstacle:
        case ActorKind::Pillar:
            return DetectionKind::Obstacle;
        case ActorKind::Gate:
            return DetectionKind::Gate;
        case ActorKind::Altar:
            return DetectionKind::Altar;
        case ActorKind::RedPortal:
            return DetectionKind::RedPortal;
    }
    return DetectionKind::Obstacle;
}

struct Actor {
    int32_t id = 0;
    ActorKind kind = ActorKind::ClosedDoor;
    AABB box{};
    bool opened = false;
    bool blocks_when_active = true;
    bool opaque_when_active = true;

    static Actor make(int32_t id_,
                      ActorKind kind_,
                      const AABB& box_,
                      bool opened_ = false,
                      int blocks_override = -1,
                      bool opaque_ = true) noexcept {
        Actor a;
        a.id = id_;
        a.kind = kind_;
        a.box = box_;
        a.opened = opened_;
        if (blocks_override >= 0) {
            a.blocks_when_active = (blocks_override != 0);
        } else {
            a.blocks_when_active = (kind_ == ActorKind::ClosedDoor ||
                                    kind_ == ActorKind::BreakableObstacle ||
                                    kind_ == ActorKind::Pillar);
        }
        a.opaque_when_active = opaque_;
        return a;
    }

    constexpr bool is_blocking() const noexcept { return !opened && blocks_when_active; }

    constexpr bool is_visible_target() const noexcept {
        return (kind == ActorKind::ClosedDoor || kind == ActorKind::BreakableObstacle) ? !opened : true;
    }
};

struct SimRules {
    double interact_distance = 2.4;
    double prompt_distance = 3.0;
    double terrain_wall_height = 4.0;
    double player_radius = 0.45;
    double player_height = 1.8;
    double walk_speed_world_per_sec = 3.5;
    double teleport_min_world = 1.2;
    double teleport_max_world = 6.5;
    bool teleport_allows_wall_jump = true;
    double teleport_snap_world = 0.5;

    // Casc3D extensions (ignored in SwiftCompat mode)
    double max_slope_radians = kPi * 0.25;
    double max_step_up = 1.0;
    double max_step_down = 2.0;
    double max_tp_height_delta = 6.0;
    double headroom_clearance = 0.05;
    bool allow_cliff_drop = false;
    bool enforce_overhang_no_walk = true;
    bool enable_slope_speed_attenuation = true;
    bool enable_foreground_cutaway = true;
    double cutaway_height_above_player = 2.0;
    double cutaway_depth_margin = 0.5;
    double max_walk_substep_cells = 0.0;

    void clamp_defaults() noexcept {
        interact_distance = std::max(0.1, interact_distance);
        prompt_distance = std::max(0.1, prompt_distance);
        terrain_wall_height = std::max(0.2, terrain_wall_height);
        player_radius = std::max(0.05, player_radius);
        player_height = std::max(0.1, player_height);
        walk_speed_world_per_sec = std::max(0.1, walk_speed_world_per_sec);
        teleport_min_world = std::max(0.0, teleport_min_world);
        teleport_max_world = std::max(teleport_min_world + 0.1, teleport_max_world);
        teleport_snap_world = std::max(0.0, teleport_snap_world);
    }
};

enum class ClickOutcomeKind : uint32_t {
    NoHit = 0,
    Approaching = 1,
    Opened = 2,
    PermanentObstacle = 3,
    Activated = 4,
    WalkTarget = 5
};

struct ClickOutcome {
    ClickOutcomeKind kind = ClickOutcomeKind::NoHit;
    int32_t actor_id = -1;
    Vec3 point{};
};

enum class TeleportOutcomeKind : uint32_t {
    NoGroundHit = 0,
    Blocked = 1,
    Landed = 2
};

struct TeleportOutcome {
    TeleportOutcomeKind kind = TeleportOutcomeKind::NoGroundHit;
    Vec3 point{};
    bool snapped = false;
};

struct Detection {
    DetectionKind kind = DetectionKind::Obstacle;
    Rect2 rect{};
    double confidence = 1.0;
};

struct TriangleCuts {
    double values[kMaxTriangleCuts]{};
    uint32_t count = 0u;
    bool overflowed = false;
};

// ============================================================================
// Swept-Cylinder & O(1) 3-Way Monotonic Triangle Splitting Free Functions
// ============================================================================

inline bool intersect_segment_2d_with_rect(const Vec2& p0,
                                           const Vec2& dp,
                                           double min_x,
                                           double max_x,
                                           double min_y,
                                           double max_y,
                                           double& out_t0,
                                           double& out_t1,
                                           Vec2& out_normal) noexcept {
    double t_min = 0.0;
    double t_max = 1.0;
    Vec2 n_enter = Vec2::zero();

    if (std::abs(dp.x) <= 1e-14) {
        if (p0.x < min_x || p0.x > max_x) return false;
    } else {
        const double inv = 1.0 / dp.x;
        double t1 = (min_x - p0.x) * inv;
        double t2 = (max_x - p0.x) * inv;
        Vec2 n{-1.0, 0.0};
        if (t1 > t2) {
            std::swap(t1, t2);
            n = Vec2{1.0, 0.0};
        }
        if (t1 > t_min) {
            t_min = t1;
            n_enter = n;
        }
        t_max = std::min(t_max, t2);
        if (t_min > t_max) return false;
    }

    if (std::abs(dp.y) <= 1e-14) {
        if (p0.y < min_y || p0.y > max_y) return false;
    } else {
        const double inv = 1.0 / dp.y;
        double t1 = (min_y - p0.y) * inv;
        double t2 = (max_y - p0.y) * inv;
        Vec2 n{0.0, -1.0};
        if (t1 > t2) {
            std::swap(t1, t2);
            n = Vec2{0.0, 1.0};
        }
        if (t1 > t_min) {
            t_min = t1;
            n_enter = n;
        }
        t_max = std::min(t_max, t2);
        if (t_min > t_max) return false;
    }

    out_t0 = t_min;
    out_t1 = t_max;
    out_normal = n_enter;
    return true;
}

inline bool intersect_segment_2d_with_disc(const Vec2& p0,
                                           const Vec2& dp,
                                           const Vec2& center,
                                           double radius,
                                           double& out_t0,
                                           double& out_t1,
                                           Vec2& out_normal) noexcept {
    const Vec2 rel = p0 - center;
    const double aa = dp.length_squared();
    if (aa <= 1e-18) {
        if (!(rel.length_squared() <= radius * radius)) {
            return false;
        }
        out_t0 = 0.0;
        out_t1 = 1.0;
        out_normal = rel.unit();
        return true;
    }
    const double proj = -rel.dot(dp) / aa;
    const Vec2 closest = rel + dp * proj;
    const double delta = radius * radius - closest.length_squared();
    if (!(delta >= 0.0)) {
        return false;
    }
    const double half_span = std::sqrt(delta / aa);
    const double t0 = std::max(0.0, proj - half_span);
    const double t1 = std::min(1.0, proj + half_span);
    if (!(t0 <= t1)) {
        return false;
    }
    const Vec2 hit_rel = rel + dp * t0;
    out_t0 = t0;
    out_t1 = t1;
    out_normal = hit_rel.unit();
    return true;
}

inline Vec2 outward_normal_on_rounded_rect(const Vec2& point, const AABB& box) noexcept {
    const double cx = std::min(box.max.x, std::max(box.min.x, point.x));
    const double cy = std::min(box.max.y, std::max(box.min.y, point.y));
    const Vec2 diff = point - Vec2{cx, cy};
    const double len = diff.length();
    if (len > 1e-12) {
        return diff / len;
    }
    const double d_left = std::abs(point.x - box.min.x);
    const double d_right = std::abs(box.max.x - point.x);
    const double d_top = std::abs(point.y - box.min.y);
    const double d_bottom = std::abs(box.max.y - point.y);
    const double m = std::min(std::min(d_left, d_right), std::min(d_top, d_bottom));
    if (m == d_left) return Vec2{-1.0, 0.0};
    if (m == d_right) return Vec2{1.0, 0.0};
    if (m == d_top) return Vec2{0.0, -1.0};
    return Vec2{0.0, 1.0};
}

inline bool sweep_linear_cylinder_against_aabb(const Vec3& start,
                                               const Vec3& end,
                                               double radius,
                                               double height,
                                               const AABB& box,
                                               SweepHit& out,
                                               PhysicsMode mode = PhysicsMode::SwiftCompat) noexcept {
    const Vec3 dp = end - start;
    const Vec2 dp_xy = dp.xy();
    if (!(dp_xy.length_squared() > 1e-18)) {
        return false;
    }

    const double z_lo = box.min.z - height;
    const double z_hi = box.max.z;
    double sz0 = 0.0;
    double sz1 = 1.0;
    if (std::abs(dp.z) <= 1e-14) {
        if (start.z < z_lo + 1e-12 || start.z > z_hi - 1e-12) {
            return false;
        }
    } else {
        const double inv_z = 1.0 / dp.z;
        const double t1 = (z_lo - start.z) * inv_z;
        const double t2 = (z_hi - start.z) * inv_z;
        sz0 = std::max(0.0, std::min(t1, t2));
        sz1 = std::min(1.0, std::max(t1, t2));
        if (sz0 > sz1) {
            return false;
        }
    }

    double sxy0 = std::numeric_limits<double>::infinity();
    double sxy1 = -std::numeric_limits<double>::infinity();
    Vec2 best_normal = Vec2::zero();

    double t0, t1;
    Vec2 n;
    if (intersect_segment_2d_with_rect(start.xy(), dp_xy,
                                       box.min.x - radius, box.max.x + radius,
                                       box.min.y, box.max.y,
                                       t0, t1, n)) {
        if (t0 < sxy0) {
            sxy0 = t0;
            best_normal = n;
        }
        sxy1 = std::max(sxy1, t1);
    }
    if (intersect_segment_2d_with_rect(start.xy(), dp_xy,
                                       box.min.x, box.max.x,
                                       box.min.y - radius, box.max.y + radius,
                                       t0, t1, n)) {
        if (t0 < sxy0) {
            sxy0 = t0;
            best_normal = n;
        }
        sxy1 = std::max(sxy1, t1);
    }
    const Vec2 corners[4] = {
        Vec2{box.min.x, box.min.y},
        Vec2{box.max.x, box.min.y},
        Vec2{box.min.x, box.max.y},
        Vec2{box.max.x, box.max.y}
    };
    for (int i = 0; i < 4; ++i) {
        if (intersect_segment_2d_with_disc(start.xy(), dp_xy, corners[i], radius, t0, t1, n)) {
            if (t0 < sxy0) {
                sxy0 = t0;
                best_normal = n;
            }
            sxy1 = std::max(sxy1, t1);
        }
    }

    if (!(sxy0 <= sxy1)) {
        return false;
    }
    const double t_enter = std::max(sz0, sxy0);
    const double t_exit = std::min(sz1, sxy1);
    if (!(t_enter <= t_exit)) {
        return false;
    }

    const Vec2 hit_point_xy = start.xy() + dp_xy * t_enter;
    Vec2 normal = (best_normal.length_squared() > 0.25)
                      ? best_normal
                      : outward_normal_on_rounded_rect(hit_point_xy, box);

    if (mode == PhysicsMode::SwiftCompat) {
        if (dp_xy.dot(normal) >= -1e-12) {
            return false;
        }
        out = SweepHit{t_enter, normal};
        return true;
    }

    const bool initial_3d_contact = (sz0 <= 1e-12 && sxy0 <= 1e-12);
    if (initial_3d_contact) {
        if (dp_xy.dot(normal) >= -1e-12) {
            return false;
        }
        out = SweepHit{t_enter, normal};
        return true;
    }

    if (sz0 > sxy0 + 1e-12) {
        normal = outward_normal_on_rounded_rect(hit_point_xy, box);
        if (dp_xy.dot(normal) >= -1e-12) {
            normal = -dp_xy.unit();
        }
        out = SweepHit{t_enter, normal};
        return true;
    }

    if (dp_xy.dot(normal) >= -1e-12) {
        return false;
    }
    out = SweepHit{t_enter, normal};
    return true;
}

template <class Fn>
inline void for_each_triangle_linear_segment(const HeightfieldView& terrain,
                                             const Vec2& p0,
                                             const Vec2& p1,
                                             Fn&& fn) noexcept {
    const Vec2 dp = p1 - p0;
    const double cs = terrain.cell_size;
    const double ox = terrain.origin.x;
    const double oy = terrain.origin.y;

    struct Stream {
        int32_t cur = 0;
        int32_t end_excl = 0;
        int32_t step = 1;
        double origin_coord = 0.0;
        double p0_coord = 0.0;
        double scale = 0.0;
        double denom = 1.0;
        bool is_diag = false;
        double head_t = std::numeric_limits<double>::infinity();
        bool active = false;

        void advance() noexcept {
            active = false;
            while (cur != end_excl) {
                const double t = is_diag
                                     ? ((static_cast<double>(cur) - p0_coord) / denom)
                                     : ((origin_coord + static_cast<double>(cur) * scale - p0_coord) / denom);
                cur += step;
                if (t > 1e-9 && t < 1.0 - 1e-9) {
                    head_t = t;
                    active = true;
                    return;
                }
            }
            head_t = std::numeric_limits<double>::infinity();
        }
    };

    Stream sx, sy, sd;

    if (std::abs(dp.x) > 1e-12) {
        const double g0 = (p0.x - ox) / cs;
        const double g1 = (p1.x - ox) / cs;
        const int32_t lo = std::max(0, static_cast<int32_t>(std::ceil(std::min(g0, g1))));
        const int32_t hi = std::min(terrain.cols, static_cast<int32_t>(std::floor(std::max(g0, g1))));
        if (lo <= hi) {
            sx.origin_coord = ox;
            sx.p0_coord = p0.x;
            sx.scale = cs;
            sx.denom = dp.x;
            sx.is_diag = false;
            if (dp.x > 0.0) {
                sx.cur = lo;
                sx.end_excl = hi + 1;
                sx.step = 1;
            } else {
                sx.cur = hi;
                sx.end_excl = lo - 1;
                sx.step = -1;
            }
            sx.advance();
        }
    }

    if (std::abs(dp.y) > 1e-12) {
        const double g0 = (p0.y - oy) / cs;
        const double g1 = (p1.y - oy) / cs;
        const int32_t lo = std::max(0, static_cast<int32_t>(std::ceil(std::min(g0, g1))));
        const int32_t hi = std::min(terrain.rows, static_cast<int32_t>(std::floor(std::max(g0, g1))));
        if (lo <= hi) {
            sy.origin_coord = oy;
            sy.p0_coord = p0.y;
            sy.scale = cs;
            sy.denom = dp.y;
            sy.is_diag = false;
            if (dp.y > 0.0) {
                sy.cur = lo;
                sy.end_excl = hi + 1;
                sy.step = 1;
            } else {
                sy.cur = hi;
                sy.end_excl = lo - 1;
                sy.step = -1;
            }
            sy.advance();
        }
    }

    const double diff_delta = (dp.y - dp.x) / cs;
    if (std::abs(diff_delta) > 1e-12) {
        const double d0 = ((p0.y - oy) - (p0.x - ox)) / cs;
        const double d1 = ((p1.y - oy) - (p1.x - ox)) / cs;
        const int32_t lo = static_cast<int32_t>(std::ceil(std::min(d0, d1)));
        const int32_t hi = static_cast<int32_t>(std::floor(std::max(d0, d1)));
        if (lo <= hi) {
            sd.p0_coord = d0;
            sd.denom = diff_delta;
            sd.is_diag = true;
            if (diff_delta > 0.0) {
                sd.cur = lo;
                sd.end_excl = hi + 1;
                sd.step = 1;
            } else {
                sd.cur = hi;
                sd.end_excl = lo - 1;
                sd.step = -1;
            }
            sd.advance();
        }
    }

    double prev = 0.0;
    while (sx.active || sy.active || sd.active) {
        double next_t = std::numeric_limits<double>::infinity();
        int pick = -1;
        if (sx.active && sx.head_t < next_t) { next_t = sx.head_t; pick = 0; }
        if (sy.active && sy.head_t < next_t) { next_t = sy.head_t; pick = 1; }
        if (sd.active && sd.head_t < next_t) { next_t = sd.head_t; pick = 2; }
        if (pick == 0) sx.advance();
        else if (pick == 1) sy.advance();
        else sd.advance();

        if (next_t - prev > 1e-9) {
            if (fn(prev, next_t)) {
                return;
            }
            prev = next_t;
        }
    }

    if (prev < 1.0) {
        (void)fn(prev, 1.0);
    }
}

inline bool split_triangle_linear_parameters(const HeightfieldView& terrain,
                                             const Vec2& p0,
                                             const Vec2& p1,
                                             TriangleCuts& out) noexcept {
    out.count = 0u;
    out.overflowed = false;
    out.values[out.count++] = 0.0;
    for_each_triangle_linear_segment(terrain, p0, p1, [&](double /*s0*/, double s1) noexcept -> bool {
        if (out.count < kMaxTriangleCuts) {
            out.values[out.count++] = s1;
        } else {
            out.values[out.count - 1u] = 1.0;
            out.overflowed = true;
            return true;
        }
        return false;
    });
    return !out.overflowed;
}

// ============================================================================
// Floor Mask Pixel Evaluator & Analytic Row-Clipped Affine Scanner
// ============================================================================

inline bool eval_floor_mask_pixel_swift(const HeightfieldView& terrain,
                                        const Vec2& player_xy,
                                        int32_t mx,
                                        int32_t my,
                                        double half,
                                        double native_per_mask_px,
                                        double map_scale) noexcept {
    const double map_y = (static_cast<double>(my) + 0.5 - half) * native_per_mask_px;
    const double map_x = (static_cast<double>(mx) + 0.5 - half) * native_per_mask_px;
    const double e = map_x / map_scale;
    const double s = map_y / map_scale;
    const Vec2 world_delta{
        (-kInvSqrt2) * e + kInvSqrt2 * s,
        kInvSqrt2 * e + kInvSqrt2 * s
    };
    return terrain.is_walkable_world(Vec2{player_xy.x + world_delta.x, player_xy.y + world_delta.y});
}

inline void compute_floor_row_spans(double gx0,
                                    double gy0,
                                    double inv_k,
                                    double eps,
                                    double cols_minus_eps,
                                    double rows_minus_eps,
                                    double cols_plus_eps,
                                    double rows_plus_eps,
                                    int32_t side,
                                    int32_t& outer_lo,
                                    int32_t& inner_lo,
                                    int32_t& inner_hi,
                                    int32_t& outer_hi) noexcept {
    const double d_side = static_cast<double>(side);
    const auto clamp_i = [side, d_side](double v) noexcept -> int32_t {
        if (v <= 0.0) return 0;
        if (v >= d_side) return side;
        return static_cast<int32_t>(v);
    };

    const double olo_f = std::max((gx0 - cols_plus_eps) * inv_k, (-eps - gy0) * inv_k);
    const double ohi_f = std::min((gx0 + eps) * inv_k, (rows_plus_eps - gy0) * inv_k);
    outer_lo = clamp_i(std::floor(std::max(-2.0, std::min(d_side + 2.0, olo_f))));
    outer_hi = clamp_i(std::ceil(std::max(-2.0, std::min(d_side + 2.0, ohi_f))) + 1.0);
    if (outer_lo >= outer_hi) {
        outer_lo = outer_hi = inner_lo = inner_hi = 0;
        return;
    }

    const double ilo_f = std::max((gx0 - cols_minus_eps) * inv_k, (eps - gy0) * inv_k);
    const double ihi_f = std::min((gx0 - eps) * inv_k, (rows_minus_eps - gy0) * inv_k);
    inner_lo = std::max(outer_lo, clamp_i(std::floor(std::max(-2.0, std::min(d_side + 2.0, ilo_f))) + 1.0));
    inner_hi = std::min(outer_hi, clamp_i(std::ceil(std::max(-2.0, std::min(d_side + 2.0, ihi_f))) - 1.0));
    if (inner_lo > inner_hi) {
        inner_lo = inner_hi = outer_lo;
    }
}

inline bool render_floor_mask_bytes(const HeightfieldView& terrain,
                                    const Vec2& player_xy,
                                    int32_t side,
                                    double native_span_px,
                                    double map_scale,
                                    uint8_t* out_bytes) noexcept {
    if (!terrain.is_valid() || !player_xy.is_finite() ||
        side <= 0 || !std::isfinite(native_span_px) || !(native_span_px > 0.0) ||
        !std::isfinite(map_scale) || !(map_scale > 0.0) || out_bytes == nullptr) {
        return false;
    }

    const double half = 0.5 * static_cast<double>(side);
    const double native_per_mask_px = native_span_px / static_cast<double>(side);
    const double world_step = (native_per_mask_px / map_scale) * kInvSqrt2;
    const double k = world_step / terrain.cell_size;
    const double inv_cs = 1.0 / terrain.cell_size;
    const double d_cols = static_cast<double>(terrain.cols);
    const double d_rows = static_cast<double>(terrain.rows);
    const size_t ucols = static_cast<size_t>(terrain.cols);
    const uint8_t* __restrict walkable = terrain.walkable;

    constexpr double kQ32 = 4294967296.0;
    const double max_coord = std::max(
        std::max(std::abs(player_xy.x) + std::abs(terrain.origin.x),
                 std::abs(player_xy.y) + std::abs(terrain.origin.y)),
        (half * native_per_mask_px / map_scale) * 2.0
    );
    const double eps_fp = 1e-10 * std::max(1.0, max_coord * inv_cs + static_cast<double>(side) * std::abs(k));
    const double eps = eps_fp + (0.5 * static_cast<double>(side + 4)) / kQ32;
    const bool use_fast = std::isfinite(eps) && eps < 0.05 &&
                          std::isfinite(k) && k > 1e-15 && (k * kQ32) < 1e15 &&
                          d_cols < 1e8 && d_rows < 1e8;

    if (!use_fast) {
        for (int32_t my = 0; my < side; ++my) {
            uint8_t* row_out = out_bytes + static_cast<size_t>(my) * static_cast<size_t>(side);
            for (int32_t mx = 0; mx < side; ++mx) {
                row_out[mx] = eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
            }
        }
        return true;
    }

    std::memset(out_bytes, 0, static_cast<size_t>(side) * static_cast<size_t>(side));

    const double inv_k = 1.0 / k;
    const double cols_minus_eps = d_cols - eps;
    const double rows_minus_eps = d_rows - eps;
    const double cols_plus_eps = d_cols + eps;
    const double rows_plus_eps = d_rows + eps;
    const double map_x0 = (0.5 - half) * native_per_mask_px;
    const double e0 = map_x0 / map_scale;

    const int64_t fix_k = static_cast<int64_t>(k * kQ32 + 0.5);
#if !defined(__aarch64__)
    const int64_t fix_k4 = fix_k * 4;
#endif
    const uint32_t fix_eps = static_cast<uint32_t>(std::ceil(eps * kQ32)) + 2u;
    const uint32_t band = 2u * fix_eps;
#if defined(__aarch64__)
    const int64x2_t vk8 = vdupq_n_s64(fix_k * 8);
    const uint32x4_t vcols = vdupq_n_u32(static_cast<uint32_t>(terrain.cols));
    const uint32x4_t vfe = vdupq_n_u32(fix_eps);
    const uint32x4_t vband = vdupq_n_u32(band);
    const int64_t off_x01[2] = {0, -fix_k};
    const int64_t off_x23[2] = {-2 * fix_k, -3 * fix_k};
    const int64_t off_x45[2] = {-4 * fix_k, -5 * fix_k};
    const int64_t off_x67[2] = {-6 * fix_k, -7 * fix_k};
    const int64_t off_y01[2] = {0, fix_k};
    const int64_t off_y23[2] = {2 * fix_k, 3 * fix_k};
    const int64_t off_y45[2] = {4 * fix_k, 5 * fix_k};
    const int64_t off_y67[2] = {6 * fix_k, 7 * fix_k};
    const int64x2_t vox01 = vld1q_s64(off_x01), vox23 = vld1q_s64(off_x23);
    const int64x2_t vox45 = vld1q_s64(off_x45), vox67 = vld1q_s64(off_x67);
    const int64x2_t voy01 = vld1q_s64(off_y01), voy23 = vld1q_s64(off_y23);
    const int64x2_t voy45 = vld1q_s64(off_y45), voy67 = vld1q_s64(off_y67);
#endif

    for (int32_t my = 0; my < side; ++my) {
        const double map_y = (static_cast<double>(my) + 0.5 - half) * native_per_mask_px;
        const double s = map_y / map_scale;
        const double gx0 = (player_xy.x + ((-kInvSqrt2) * e0 + kInvSqrt2 * s) - terrain.origin.x) * inv_cs;
        const double gy0 = (player_xy.y + (kInvSqrt2 * e0 + kInvSqrt2 * s) - terrain.origin.y) * inv_cs;

        int32_t outer_lo, inner_lo, inner_hi, outer_hi;
        compute_floor_row_spans(gx0, gy0, inv_k, eps,
                                cols_minus_eps, rows_minus_eps, cols_plus_eps, rows_plus_eps,
                                side, outer_lo, inner_lo, inner_hi, outer_hi);
        if (outer_lo >= outer_hi) {
            continue;
        }

        uint8_t* __restrict row_out = out_bytes + static_cast<size_t>(my) * static_cast<size_t>(side);

        for (int32_t mx = outer_lo; mx < inner_lo; ++mx) {
            row_out[mx] = eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
        }

        if (inner_lo < inner_hi) {
            int32_t mx = inner_lo;
            int64_t fx0 = static_cast<int64_t>((gx0 - static_cast<double>(mx) * k) * kQ32 + 0.5);
            int64_t fy0 = static_cast<int64_t>((gy0 + static_cast<double>(mx) * k) * kQ32 + 0.5);

#if defined(__aarch64__)
            if (mx + 8 <= inner_hi) {
                const int64x2_t vfx_base = vdupq_n_s64(fx0);
                const int64x2_t vfy_base = vdupq_n_s64(fy0);
                int64x2_t vx01 = vaddq_s64(vfx_base, vox01), vx23 = vaddq_s64(vfx_base, vox23);
                int64x2_t vx45 = vaddq_s64(vfx_base, vox45), vx67 = vaddq_s64(vfx_base, vox67);
                int64x2_t vy01 = vaddq_s64(vfy_base, voy01), vy23 = vaddq_s64(vfy_base, voy23);
                int64x2_t vy45 = vaddq_s64(vfy_base, voy45), vy67 = vaddq_s64(vfy_base, voy67);

                for (; mx + 8 <= inner_hi; mx += 8) {
                    const uint32x4_t fx_lo = vuzp1q_u32(vreinterpretq_u32_s64(vx01), vreinterpretq_u32_s64(vx23));
                    const uint32x4_t ix_lo = vuzp2q_u32(vreinterpretq_u32_s64(vx01), vreinterpretq_u32_s64(vx23));
                    const uint32x4_t fy_lo = vuzp1q_u32(vreinterpretq_u32_s64(vy01), vreinterpretq_u32_s64(vy23));
                    const uint32x4_t iy_lo = vuzp2q_u32(vreinterpretq_u32_s64(vy01), vreinterpretq_u32_s64(vy23));

                    const uint32x4_t fx_hi = vuzp1q_u32(vreinterpretq_u32_s64(vx45), vreinterpretq_u32_s64(vx67));
                    const uint32x4_t ix_hi = vuzp2q_u32(vreinterpretq_u32_s64(vx45), vreinterpretq_u32_s64(vx67));
                    const uint32x4_t fy_hi = vuzp1q_u32(vreinterpretq_u32_s64(vy45), vreinterpretq_u32_s64(vy67));
                    const uint32x4_t iy_hi = vuzp2q_u32(vreinterpretq_u32_s64(vy45), vreinterpretq_u32_s64(vy67));

                    const uint32x4_t bad0 = vorrq_u32(vcltq_u32(vaddq_u32(fx_lo, vfe), vband),
                                                      vcltq_u32(vaddq_u32(fy_lo, vfe), vband));
                    const uint32x4_t bad1 = vorrq_u32(vcltq_u32(vaddq_u32(fx_hi, vfe), vband),
                                                      vcltq_u32(vaddq_u32(fy_hi, vfe), vband));

                    if (__builtin_expect(vmaxvq_u32(vorrq_u32(bad0, bad1)) == 0u, 1)) {
                        const uint32x4_t idx_lo = vmlaq_u32(ix_lo, iy_lo, vcols);
                        const uint32x4_t idx_hi = vmlaq_u32(ix_hi, iy_hi, vcols);
                        const uint64_t p01 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_lo), 0);
                        const uint64_t p23 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_lo), 1);
                        const uint64_t p45 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_hi), 0);
                        const uint64_t p67 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_hi), 1);
                        const uint64_t r8 =
                            (walkable[static_cast<uint32_t>(p01)] != 0u ? 1ull : 0ull) |
                            (walkable[static_cast<uint32_t>(p01 >> 32)] != 0u ? (1ull << 8u) : 0ull) |
                            (walkable[static_cast<uint32_t>(p23)] != 0u ? (1ull << 16u) : 0ull) |
                            (walkable[static_cast<uint32_t>(p23 >> 32)] != 0u ? (1ull << 24u) : 0ull) |
                            (walkable[static_cast<uint32_t>(p45)] != 0u ? (1ull << 32u) : 0ull) |
                            (walkable[static_cast<uint32_t>(p45 >> 32)] != 0u ? (1ull << 40u) : 0ull) |
                            (walkable[static_cast<uint32_t>(p67)] != 0u ? (1ull << 48u) : 0ull) |
                            (walkable[static_cast<uint32_t>(p67 >> 32)] != 0u ? (1ull << 56u) : 0ull);
                        std::memcpy(row_out + mx, &r8, 8);
                    } else {
                        for (int32_t d = 0; d < 8; ++d) {
                            row_out[mx + d] = eval_floor_mask_pixel_swift(terrain, player_xy, mx + d, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                        }
                    }
                    vx01 = vsubq_s64(vx01, vk8); vy01 = vaddq_s64(vy01, vk8);
                    vx23 = vsubq_s64(vx23, vk8); vy23 = vaddq_s64(vy23, vk8);
                    vx45 = vsubq_s64(vx45, vk8); vy45 = vaddq_s64(vy45, vk8);
                    vx67 = vsubq_s64(vx67, vk8); vy67 = vaddq_s64(vy67, vk8);
                }
                fx0 = vgetq_lane_s64(vx01, 0);
                fy0 = vgetq_lane_s64(vy01, 0);
            }
#else
            int64_t fx1 = fx0 - fix_k, fy1 = fy0 + fix_k;
            int64_t fx2 = fx0 - 2 * fix_k, fy2 = fy0 + 2 * fix_k;
            int64_t fx3 = fx0 - 3 * fix_k, fy3 = fy0 + 3 * fix_k;
            for (; mx + 4 <= inner_hi; mx += 4) {
                const uint32_t near_edge =
                    static_cast<uint32_t>(static_cast<uint32_t>(fx0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fx1) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy1) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fx2) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy2) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fx3) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy3) + fix_eps < band);

                if (__builtin_expect(near_edge == 0u, 1)) {
                    row_out[mx + 0] = walkable[static_cast<size_t>(fy0 >> 32) * ucols + static_cast<size_t>(fx0 >> 32)] != 0u ? 1u : 0u;
                    row_out[mx + 1] = walkable[static_cast<size_t>(fy1 >> 32) * ucols + static_cast<size_t>(fx1 >> 32)] != 0u ? 1u : 0u;
                    row_out[mx + 2] = walkable[static_cast<size_t>(fy2 >> 32) * ucols + static_cast<size_t>(fx2 >> 32)] != 0u ? 1u : 0u;
                    row_out[mx + 3] = walkable[static_cast<size_t>(fy3 >> 32) * ucols + static_cast<size_t>(fx3 >> 32)] != 0u ? 1u : 0u;
                } else {
                    row_out[mx + 0] = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 0, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                    row_out[mx + 1] = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 1, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                    row_out[mx + 2] = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 2, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                    row_out[mx + 3] = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 3, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                }
                fx0 -= fix_k4; fy0 += fix_k4;
                fx1 -= fix_k4; fy1 += fix_k4;
                fx2 -= fix_k4; fy2 += fix_k4;
                fx3 -= fix_k4; fy3 += fix_k4;
            }
#endif
            for (; mx < inner_hi; ++mx) {
                const uint32_t near_edge =
                    static_cast<uint32_t>(static_cast<uint32_t>(fx0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy0) + fix_eps < band);
                if (__builtin_expect(near_edge == 0u, 1)) {
                    row_out[mx] = walkable[static_cast<size_t>(fy0 >> 32) * ucols + static_cast<size_t>(fx0 >> 32)] != 0u ? 1u : 0u;
                } else {
                    row_out[mx] = eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                }
                fx0 -= fix_k;
                fy0 += fix_k;
            }
        }

        for (int32_t mx = inner_hi; mx < outer_hi; ++mx) {
            row_out[mx] = eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
        }
    }
    return true;
}

inline bool render_floor_mask_bits(const HeightfieldView& terrain,
                                   const Vec2& player_xy,
                                   int32_t side,
                                   double native_span_px,
                                   double map_scale,
                                   uint8_t* out_bits) noexcept {
    if (!terrain.is_valid() || !player_xy.is_finite() ||
        side <= 0 || !std::isfinite(native_span_px) || !(native_span_px > 0.0) ||
        !std::isfinite(map_scale) || !(map_scale > 0.0) || out_bits == nullptr) {
        return false;
    }

    const size_t total_pixels = static_cast<size_t>(side) * static_cast<size_t>(side);
    const size_t total_bytes = (total_pixels + 7u) >> 3u;
    std::memset(out_bits, 0, total_bytes);

    const double half = 0.5 * static_cast<double>(side);
    const double native_per_mask_px = native_span_px / static_cast<double>(side);
    const double world_step = (native_per_mask_px / map_scale) * kInvSqrt2;
    const double k = world_step / terrain.cell_size;
    const double inv_cs = 1.0 / terrain.cell_size;
    const double d_cols = static_cast<double>(terrain.cols);
    const double d_rows = static_cast<double>(terrain.rows);
    const size_t ucols = static_cast<size_t>(terrain.cols);
    const uint8_t* __restrict walkable = terrain.walkable;

    constexpr double kQ32 = 4294967296.0;
    const double max_coord = std::max(
        std::max(std::abs(player_xy.x) + std::abs(terrain.origin.x),
                 std::abs(player_xy.y) + std::abs(terrain.origin.y)),
        (half * native_per_mask_px / map_scale) * 2.0
    );
    const double eps_fp = 1e-10 * std::max(1.0, max_coord * inv_cs + static_cast<double>(side) * std::abs(k));
    const double eps = eps_fp + (0.5 * static_cast<double>(side + 4)) / kQ32;
    const bool use_fast = std::isfinite(eps) && eps < 0.05 &&
                          std::isfinite(k) && k > 1e-15 && (k * kQ32) < 1e15 &&
                          d_cols < 1e8 && d_rows < 1e8;

    if (!use_fast) {
        for (int32_t my = 0; my < side; ++my) {
            const size_t row_bit = static_cast<size_t>(my) * static_cast<size_t>(side);
            for (int32_t mx = 0; mx < side; ++mx) {
                if (eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale)) {
                    const size_t b = row_bit + static_cast<size_t>(mx);
                    out_bits[b >> 3u] |= static_cast<uint8_t>(1u << (b & 7u));
                }
            }
        }
        return true;
    }

    const double inv_k = 1.0 / k;
    const double cols_minus_eps = d_cols - eps;
    const double rows_minus_eps = d_rows - eps;
    const double cols_plus_eps = d_cols + eps;
    const double rows_plus_eps = d_rows + eps;
    const double map_x0 = (0.5 - half) * native_per_mask_px;
    const double e0 = map_x0 / map_scale;

    const int64_t fix_k = static_cast<int64_t>(k * kQ32 + 0.5);
#if !defined(__aarch64__)
    const int64_t fix_k4 = fix_k * 4;
#endif
    const uint32_t fix_eps = static_cast<uint32_t>(std::ceil(eps * kQ32)) + 2u;
    const uint32_t band = 2u * fix_eps;
#if defined(__aarch64__)
    const int64x2_t vk8 = vdupq_n_s64(fix_k * 8);
    const uint32x4_t vcols = vdupq_n_u32(static_cast<uint32_t>(terrain.cols));
    const uint32x4_t vfe = vdupq_n_u32(fix_eps);
    const uint32x4_t vband = vdupq_n_u32(band);
    const int64_t off_x01[2] = {0, -fix_k};
    const int64_t off_x23[2] = {-2 * fix_k, -3 * fix_k};
    const int64_t off_x45[2] = {-4 * fix_k, -5 * fix_k};
    const int64_t off_x67[2] = {-6 * fix_k, -7 * fix_k};
    const int64_t off_y01[2] = {0, fix_k};
    const int64_t off_y23[2] = {2 * fix_k, 3 * fix_k};
    const int64_t off_y45[2] = {4 * fix_k, 5 * fix_k};
    const int64_t off_y67[2] = {6 * fix_k, 7 * fix_k};
    const int64x2_t vox01 = vld1q_s64(off_x01), vox23 = vld1q_s64(off_x23);
    const int64x2_t vox45 = vld1q_s64(off_x45), vox67 = vld1q_s64(off_x67);
    const int64x2_t voy01 = vld1q_s64(off_y01), voy23 = vld1q_s64(off_y23);
    const int64x2_t voy45 = vld1q_s64(off_y45), voy67 = vld1q_s64(off_y67);
#endif

    for (int32_t my = 0; my < side; ++my) {
        const double map_y = (static_cast<double>(my) + 0.5 - half) * native_per_mask_px;
        const double s = map_y / map_scale;
        const double gx0 = (player_xy.x + ((-kInvSqrt2) * e0 + kInvSqrt2 * s) - terrain.origin.x) * inv_cs;
        const double gy0 = (player_xy.y + (kInvSqrt2 * e0 + kInvSqrt2 * s) - terrain.origin.y) * inv_cs;

        int32_t outer_lo, inner_lo, inner_hi, outer_hi;
        compute_floor_row_spans(gx0, gy0, inv_k, eps,
                                cols_minus_eps, rows_minus_eps, cols_plus_eps, rows_plus_eps,
                                side, outer_lo, inner_lo, inner_hi, outer_hi);
        if (outer_lo >= outer_hi) {
            continue;
        }

        const size_t row_bit = static_cast<size_t>(my) * static_cast<size_t>(side);

        for (int32_t mx = outer_lo; mx < inner_lo; ++mx) {
            if (eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale)) {
                const size_t b = row_bit + static_cast<size_t>(mx);
                out_bits[b >> 3u] |= static_cast<uint8_t>(1u << (b & 7u));
            }
        }

        if (inner_lo < inner_hi) {
            int32_t mx = inner_lo;
            int64_t fx0 = static_cast<int64_t>((gx0 - static_cast<double>(mx) * k) * kQ32 + 0.5);
            int64_t fy0 = static_cast<int64_t>((gy0 + static_cast<double>(mx) * k) * kQ32 + 0.5);

#if defined(__aarch64__)
            while (mx < inner_hi && ((row_bit + static_cast<size_t>(mx)) & 7u) != 0u) {
                const uint32_t near_edge =
                    static_cast<uint32_t>(static_cast<uint32_t>(fx0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy0) + fix_eps < band);
                const bool v = (__builtin_expect(near_edge == 0u, 1))
                                   ? (walkable[static_cast<size_t>(fy0 >> 32) * ucols + static_cast<size_t>(fx0 >> 32)] != 0u)
                                   : eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale);
                if (v) {
                    const size_t b = row_bit + static_cast<size_t>(mx);
                    out_bits[b >> 3u] |= static_cast<uint8_t>(1u << (b & 7u));
                }
                fx0 -= fix_k;
                fy0 += fix_k;
                ++mx;
            }

            if (mx + 8 <= inner_hi) {
                const int64x2_t vfx_base = vdupq_n_s64(fx0);
                const int64x2_t vfy_base = vdupq_n_s64(fy0);
                int64x2_t vx01 = vaddq_s64(vfx_base, vox01), vx23 = vaddq_s64(vfx_base, vox23);
                int64x2_t vx45 = vaddq_s64(vfx_base, vox45), vx67 = vaddq_s64(vfx_base, vox67);
                int64x2_t vy01 = vaddq_s64(vfy_base, voy01), vy23 = vaddq_s64(vfy_base, voy23);
                int64x2_t vy45 = vaddq_s64(vfy_base, voy45), vy67 = vaddq_s64(vfy_base, voy67);

                size_t byte_idx = (row_bit + static_cast<size_t>(mx)) >> 3u;
                for (; mx + 8 <= inner_hi; mx += 8, ++byte_idx) {
                    const uint32x4_t fx_lo = vuzp1q_u32(vreinterpretq_u32_s64(vx01), vreinterpretq_u32_s64(vx23));
                    const uint32x4_t ix_lo = vuzp2q_u32(vreinterpretq_u32_s64(vx01), vreinterpretq_u32_s64(vx23));
                    const uint32x4_t fy_lo = vuzp1q_u32(vreinterpretq_u32_s64(vy01), vreinterpretq_u32_s64(vy23));
                    const uint32x4_t iy_lo = vuzp2q_u32(vreinterpretq_u32_s64(vy01), vreinterpretq_u32_s64(vy23));

                    const uint32x4_t fx_hi = vuzp1q_u32(vreinterpretq_u32_s64(vx45), vreinterpretq_u32_s64(vx67));
                    const uint32x4_t ix_hi = vuzp2q_u32(vreinterpretq_u32_s64(vx45), vreinterpretq_u32_s64(vx67));
                    const uint32x4_t fy_hi = vuzp1q_u32(vreinterpretq_u32_s64(vy45), vreinterpretq_u32_s64(vy67));
                    const uint32x4_t iy_hi = vuzp2q_u32(vreinterpretq_u32_s64(vy45), vreinterpretq_u32_s64(vy67));

                    const uint32x4_t bad0 = vorrq_u32(vcltq_u32(vaddq_u32(fx_lo, vfe), vband),
                                                      vcltq_u32(vaddq_u32(fy_lo, vfe), vband));
                    const uint32x4_t bad1 = vorrq_u32(vcltq_u32(vaddq_u32(fx_hi, vfe), vband),
                                                      vcltq_u32(vaddq_u32(fy_hi, vfe), vband));

                    if (__builtin_expect(vmaxvq_u32(vorrq_u32(bad0, bad1)) == 0u, 1)) {
                        const uint32x4_t idx_lo = vmlaq_u32(ix_lo, iy_lo, vcols);
                        const uint32x4_t idx_hi = vmlaq_u32(ix_hi, iy_hi, vcols);
                        const uint64_t p01 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_lo), 0);
                        const uint64_t p23 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_lo), 1);
                        const uint64_t p45 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_hi), 0);
                        const uint64_t p67 = vgetq_lane_u64(vreinterpretq_u64_u32(idx_hi), 1);
                        const uint8_t packed = static_cast<uint8_t>(
                            (walkable[static_cast<uint32_t>(p01)] != 0u ? 1u : 0u) |
                            (walkable[static_cast<uint32_t>(p01 >> 32)] != 0u ? 2u : 0u) |
                            (walkable[static_cast<uint32_t>(p23)] != 0u ? 4u : 0u) |
                            (walkable[static_cast<uint32_t>(p23 >> 32)] != 0u ? 8u : 0u) |
                            (walkable[static_cast<uint32_t>(p45)] != 0u ? 16u : 0u) |
                            (walkable[static_cast<uint32_t>(p45 >> 32)] != 0u ? 32u : 0u) |
                            (walkable[static_cast<uint32_t>(p67)] != 0u ? 64u : 0u) |
                            (walkable[static_cast<uint32_t>(p67 >> 32)] != 0u ? 128u : 0u));
                        out_bits[byte_idx] = packed;
                    } else {
                        uint8_t packed = 0u;
                        for (int32_t d = 0; d < 8; ++d) {
                            if (eval_floor_mask_pixel_swift(terrain, player_xy, mx + d, my, half, native_per_mask_px, map_scale)) {
                                packed |= static_cast<uint8_t>(1u << d);
                            }
                        }
                        out_bits[byte_idx] = packed;
                    }
                    vx01 = vsubq_s64(vx01, vk8); vy01 = vaddq_s64(vy01, vk8);
                    vx23 = vsubq_s64(vx23, vk8); vy23 = vaddq_s64(vy23, vk8);
                    vx45 = vsubq_s64(vx45, vk8); vy45 = vaddq_s64(vy45, vk8);
                    vx67 = vsubq_s64(vx67, vk8); vy67 = vaddq_s64(vy67, vk8);
                }
                fx0 = vgetq_lane_s64(vx01, 0);
                fy0 = vgetq_lane_s64(vy01, 0);
            }
#else
            while (mx < inner_hi && ((row_bit + static_cast<size_t>(mx)) & 3u) != 0u) {
                const uint32_t near_edge =
                    static_cast<uint32_t>(static_cast<uint32_t>(fx0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy0) + fix_eps < band);
                const bool v = (__builtin_expect(near_edge == 0u, 1))
                                   ? (walkable[static_cast<size_t>(fy0 >> 32) * ucols + static_cast<size_t>(fx0 >> 32)] != 0u)
                                   : eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale);
                if (v) {
                    const size_t b = row_bit + static_cast<size_t>(mx);
                    out_bits[b >> 3u] |= static_cast<uint8_t>(1u << (b & 7u));
                }
                fx0 -= fix_k;
                fy0 += fix_k;
                ++mx;
            }

            int64_t fx1 = fx0 - fix_k, fy1 = fy0 + fix_k;
            int64_t fx2 = fx0 - 2 * fix_k, fy2 = fy0 + 2 * fix_k;
            int64_t fx3 = fx0 - 3 * fix_k, fy3 = fy0 + 3 * fix_k;

            for (; mx + 4 <= inner_hi; mx += 4) {
                const uint32_t near_edge =
                    static_cast<uint32_t>(static_cast<uint32_t>(fx0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fx1) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy1) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fx2) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy2) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fx3) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy3) + fix_eps < band);

                uint8_t nib = 0u;
                if (__builtin_expect(near_edge == 0u, 1)) {
                    const uint8_t v0 = walkable[static_cast<size_t>(fy0 >> 32) * ucols + static_cast<size_t>(fx0 >> 32)] != 0u ? 1u : 0u;
                    const uint8_t v1 = walkable[static_cast<size_t>(fy1 >> 32) * ucols + static_cast<size_t>(fx1 >> 32)] != 0u ? 2u : 0u;
                    const uint8_t v2 = walkable[static_cast<size_t>(fy2 >> 32) * ucols + static_cast<size_t>(fx2 >> 32)] != 0u ? 4u : 0u;
                    const uint8_t v3 = walkable[static_cast<size_t>(fy3 >> 32) * ucols + static_cast<size_t>(fx3 >> 32)] != 0u ? 8u : 0u;
                    nib = static_cast<uint8_t>(v0 | v1 | v2 | v3);
                } else {
                    const uint8_t v0 = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 0, my, half, native_per_mask_px, map_scale) ? 1u : 0u;
                    const uint8_t v1 = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 1, my, half, native_per_mask_px, map_scale) ? 2u : 0u;
                    const uint8_t v2 = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 2, my, half, native_per_mask_px, map_scale) ? 4u : 0u;
                    const uint8_t v3 = eval_floor_mask_pixel_swift(terrain, player_xy, mx + 3, my, half, native_per_mask_px, map_scale) ? 8u : 0u;
                    nib = static_cast<uint8_t>(v0 | v1 | v2 | v3);
                }
                const size_t b = row_bit + static_cast<size_t>(mx);
                out_bits[b >> 3u] |= static_cast<uint8_t>(nib << (b & 4u));
                fx0 -= fix_k4; fy0 += fix_k4;
                fx1 -= fix_k4; fy1 += fix_k4;
                fx2 -= fix_k4; fy2 += fix_k4;
                fx3 -= fix_k4; fy3 += fix_k4;
            }
#endif

            for (; mx < inner_hi; ++mx) {
                const uint32_t near_edge =
                    static_cast<uint32_t>(static_cast<uint32_t>(fx0) + fix_eps < band) |
                    static_cast<uint32_t>(static_cast<uint32_t>(fy0) + fix_eps < band);
                const bool v = (__builtin_expect(near_edge == 0u, 1))
                                   ? (walkable[static_cast<size_t>(fy0 >> 32) * ucols + static_cast<size_t>(fx0 >> 32)] != 0u)
                                   : eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale);
                if (v) {
                    const size_t b = row_bit + static_cast<size_t>(mx);
                    out_bits[b >> 3u] |= static_cast<uint8_t>(1u << (b & 7u));
                }
                fx0 -= fix_k;
                fy0 += fix_k;
            }
        }

        for (int32_t mx = inner_hi; mx < outer_hi; ++mx) {
            if (eval_floor_mask_pixel_swift(terrain, player_xy, mx, my, half, native_per_mask_px, map_scale)) {
                const size_t b = row_bit + static_cast<size_t>(mx);
                out_bits[b >> 3u] |= static_cast<uint8_t>(1u << (b & 7u));
            }
        }
    }
    return true;
}

// ============================================================================
// GeometrySim — Zero-Heap-Allocation 3D Physics & Sensor Engine
// ============================================================================

struct GeometrySim {
    HeightfieldView terrain{};
    Actor* actors = nullptr;
    uint32_t actor_count = 0u;
    SimRules rules{};
    PhysicsMode mode = PhysicsMode::SwiftCompat;

    Vec3 player{};
    bool has_walk_target = false;
    Vec2 walk_target{};
    uint32_t active_surface_id = 0u;

    void init(const HeightfieldView& terrain_,
              Actor* actors_,
              uint32_t actor_count_,
              const SimRules& rules_,
              const Vec2& start_xy,
              PhysicsMode mode_ = PhysicsMode::SwiftCompat,
              uint32_t initial_surface_id = 0u) noexcept {
        terrain = terrain_;
        actors = actors_;
        actor_count = actor_count_;
        rules = rules_;
        rules.clamp_defaults();
        mode = mode_;
        has_walk_target = false;
        walk_target = Vec2::zero();
        active_surface_id = initial_surface_id;

        double z = terrain.is_valid() ? terrain.height(start_xy.x, start_xy.y) : 0.0;
        if (mode == PhysicsMode::Casc3D && terrain.is_valid()) {
            const int32_t ix = std::min(terrain.cols - 1, std::max(0, static_cast<int32_t>(std::floor((start_xy.x - terrain.origin.x) / terrain.cell_size))));
            const int32_t iy = std::min(terrain.rows - 1, std::max(0, static_cast<int32_t>(std::floor((start_xy.y - terrain.origin.y) / terrain.cell_size))));
            if (terrain.is_overhang_cell(ix, iy) && terrain.overhang_view != nullptr) {
                double ov_z = z;
                uint32_t sid = active_surface_id;
                if (terrain.resolve_overhang_support(ix, iy, active_surface_id, z,
                                                     1e9, 1e9,
                                                     rules.player_height, rules.headroom_clearance,
                                                     ov_z, sid)) {
                    z = ov_z;
                    active_surface_id = sid;
                }
            }
        }
        player = Vec3{start_xy.x, start_xy.y, z};
    }

    bool first_actor(const Ray& ray,
                     double max_t,
                     bool opaque_only,
                     bool has_exclude_id,
                     int32_t exclude_actor_id,
                     uint32_t& out_index,
                     RayHit& out_hit) const noexcept {
        bool has_best = false;
        uint32_t best_idx = 0u;
        RayHit best_hit{};

        for (uint32_t idx = 0u; idx < actor_count; ++idx) {
            const Actor& a = actors[idx];
            if (has_exclude_id && a.id == exclude_actor_id) continue;
            if (!a.is_visible_target()) continue;
            if (opaque_only && (a.opened || !a.opaque_when_active)) continue;
            RayHit hit;
            if (!a.box.intersect(ray, max_t, hit)) continue;
            if (!has_best || hit.t < best_hit.t) {
                best_idx = idx;
                best_hit = hit;
                has_best = true;
            }
        }
        if (has_best) {
            out_index = best_idx;
            out_hit = best_hit;
        }
        return has_best;
    }

    bool first_blocking_actor(const Ray& ray,
                              double max_t,
                              uint32_t& out_index,
                              RayHit& out_hit) const noexcept {
        bool has_best = false;
        uint32_t best_idx = 0u;
        RayHit best_hit{};
        for (uint32_t idx = 0u; idx < actor_count; ++idx) {
            const Actor& a = actors[idx];
            if (!a.is_blocking()) continue;
            RayHit hit;
            if (!a.box.intersect(ray, max_t, hit)) continue;
            if (!has_best || hit.t < best_hit.t) {
                best_idx = idx;
                best_hit = hit;
                has_best = true;
            }
        }
        if (has_best) {
            out_index = best_idx;
            out_hit = best_hit;
        }
        return has_best;
    }

    void raycast_ground_and_walls(const ClippedRay& clipped,
                                  const Camera& camera,
                                  bool& out_has_ground,
                                  RayHit& out_ground,
                                  bool& out_has_wall,
                                  RayHit& out_wall) const noexcept {
        if (mode != PhysicsMode::Casc3D || !rules.enable_foreground_cutaway) {
            out_has_ground = terrain.intersect(clipped.ray, clipped.max_t, out_ground);
            out_has_wall = terrain.intersect_walls(clipped.ray, rules.terrain_wall_height, clipped.max_t, out_wall, mode);
            return;
        }

        // Analytic O(1) foreground cutaway depth gate:
        // Any point along ray P(t) = O + t*D with BOTH:
        //   (1) camera forward depth < player_depth - cutaway_depth_margin  (between camera & player)
        //   (2) elevation z > player.z + cutaway_height_above_player        (elevated foreground occluder)
        // lies in [0, t_cut) where t_cut = min(t_depth, t_z). Starting the raycast at t_cut
        // skips elevated foreground walls/ridges in O(1) without affecting normal foreground ground
        // (z <= z_cut) or elevated background plateaus (depth >= depth_cut).
        const double player_depth = camera.forward.dot(player - camera.position);
        const double depth_cut = player_depth - rules.cutaway_depth_margin;
        const double z_cut = player.z + rules.cutaway_height_above_player;

        const double origin_depth = camera.forward.dot(clipped.ray.origin - camera.position);
        const double cos_theta = clipped.ray.direction.dot(camera.forward);
        double t_cut = 0.0;

        if (cos_theta > 1e-9 && origin_depth < depth_cut && clipped.ray.origin.z > z_cut) {
            const double t_depth = (depth_cut - origin_depth) / cos_theta;
            double t_z = clipped.max_t;
            if (clipped.ray.direction.z < -1e-12) {
                t_z = (z_cut - clipped.ray.origin.z) / clipped.ray.direction.z;
            }
            t_cut = std::max(0.0, std::min(clipped.max_t, std::min(t_depth, t_z)));
        }

        if (t_cut >= clipped.max_t - 1e-12) {
            out_has_ground = false;
            out_has_wall = false;
            return;
        }

        const Ray cut_ray{clipped.ray.point(t_cut), clipped.ray.direction};
        const double cut_max_t = clipped.max_t - t_cut;

        out_has_ground = terrain.intersect(cut_ray, cut_max_t, out_ground);
        if (out_has_ground) out_ground.t += t_cut;
        out_has_wall = terrain.intersect_walls(cut_ray, rules.terrain_wall_height, cut_max_t, out_wall, mode);
        if (out_has_wall) out_wall.t += t_cut;
    }

    ClickOutcome click(double u, double v, const Camera& camera) noexcept {
        ClippedRay clipped;
        if (!camera.clipped_ray(u, v, clipped)) {
            return ClickOutcome{ClickOutcomeKind::NoHit, -1, Vec3::zero()};
        }
        const Ray& ray = clipped.ray;

        RayHit ground_hit{};
        bool has_ground = false;
        RayHit wall_hit{};
        bool has_wall = false;
        raycast_ground_and_walls(clipped, camera, has_ground, ground_hit, has_wall, wall_hit);

        const double ground_t = has_ground ? ground_hit.t : clipped.max_t;
        const double wall_t = has_wall ? wall_hit.t : clipped.max_t;
        const double ground_or_wall = std::min(ground_t, wall_t);

        uint32_t actor_idx = 0u;
        RayHit actor_hit{};
        if (first_actor(ray, ground_or_wall, false, false, 0, actor_idx, actor_hit)) {
            Actor& a = actors[actor_idx];
            if (!(a.box.distance(player) <= rules.interact_distance)) {
                has_walk_target = true;
                walk_target = a.box.center().xy();
                return ClickOutcome{ClickOutcomeKind::Approaching, a.id, Vec3::zero()};
            }
            switch (a.kind) {
                case ActorKind::ClosedDoor:
                case ActorKind::BreakableObstacle:
                    a.opened = true;
                    has_walk_target = false;
                    return ClickOutcome{ClickOutcomeKind::Opened, a.id, Vec3::zero()};
                case ActorKind::Pillar:
                    has_walk_target = false;
                    return ClickOutcome{ClickOutcomeKind::PermanentObstacle, a.id, Vec3::zero()};
                case ActorKind::Gate:
                case ActorKind::Altar:
                case ActorKind::RedPortal:
                    has_walk_target = false;
                    return ClickOutcome{ClickOutcomeKind::Activated, a.id, Vec3::zero()};
            }
        }

        if (has_wall && wall_hit.t < ground_t) {
            has_walk_target = true;
            walk_target = wall_hit.point.xy();
            return ClickOutcome{ClickOutcomeKind::WalkTarget, -1, wall_hit.point};
        }

        if (!has_ground) {
            return ClickOutcome{ClickOutcomeKind::NoHit, -1, Vec3::zero()};
        }

        has_walk_target = true;
        walk_target = ground_hit.point.xy();
        return ClickOutcome{ClickOutcomeKind::WalkTarget, -1, ground_hit.point};
    }

    bool interact_nearest(ClickOutcome& out) noexcept {
        bool has_best = false;
        uint32_t best_idx = 0u;
        double best_dist = std::numeric_limits<double>::infinity();

        for (uint32_t idx = 0u; idx < actor_count; ++idx) {
            const Actor& a = actors[idx];
            if (!a.is_visible_target() || a.kind == ActorKind::Pillar) continue;
            const double d = a.box.distance(player);
            if (d <= rules.interact_distance && d < best_dist) {
                best_dist = d;
                best_idx = idx;
                has_best = true;
            }
        }
        if (!has_best) {
            return false;
        }
        Actor& actor = actors[best_idx];
        has_walk_target = false;
        switch (actor.kind) {
            case ActorKind::ClosedDoor:
            case ActorKind::BreakableObstacle:
                actor.opened = true;
                out = ClickOutcome{ClickOutcomeKind::Opened, actor.id, Vec3::zero()};
                return true;
            case ActorKind::Gate:
            case ActorKind::Altar:
            case ActorKind::RedPortal:
                out = ClickOutcome{ClickOutcomeKind::Activated, actor.id, Vec3::zero()};
                return true;
            case ActorKind::Pillar:
                out = ClickOutcome{ClickOutcomeKind::PermanentObstacle, actor.id, Vec3::zero()};
                return true;
        }
        return false;
    }

    bool is_cylinder_standable(const Vec2& pos) const noexcept {
        if (!terrain.is_valid() || !pos.is_finite()) {
            return false;
        }
        const double r = rules.player_radius;
        if (!(pos.x - r >= terrain.origin.x) ||
            !(pos.y - r >= terrain.origin.y) ||
            !(pos.x + r <= terrain.max_x()) ||
            !(pos.y + r <= terrain.max_y())) {
            return false;
        }

        double z = terrain.height(pos.x, pos.y);
        const double h = rules.player_height;

        if (mode == PhysicsMode::Casc3D) {
            const int32_t cx = std::min(terrain.cols - 1, std::max(0, static_cast<int32_t>(std::floor((pos.x - terrain.origin.x) / terrain.cell_size))));
            const int32_t cy = std::min(terrain.rows - 1, std::max(0, static_cast<int32_t>(std::floor((pos.y - terrain.origin.y) / terrain.cell_size))));
            if (!terrain.is_walkable_cell(cx, cy)) {
                return false;
            }
            if (terrain.is_overhang_cell(cx, cy)) {
                if (terrain.overhang_view != nullptr) {
                    double ov_z = z;
                    uint32_t sid = active_surface_id;
                    if (!terrain.resolve_overhang_support(cx, cy, active_surface_id, player.z,
                                                          rules.max_tp_height_delta > 0.0 ? rules.max_tp_height_delta : 1e9,
                                                          rules.max_tp_height_delta > 0.0 ? rules.max_tp_height_delta : 1e9,
                                                          rules.player_height, rules.headroom_clearance,
                                                          ov_z, sid)) {
                        return false;
                    }
                    z = ov_z;
                } else if (rules.enforce_overhang_no_walk) {
                    return false;
                }
            }
            if (rules.max_slope_radians > 0.0) {
                const double tan_max = std::tan(rules.max_slope_radians);
                const double tan_sq = tan_max * tan_max;
                const Vec2 sample_pts[5] = {
                    pos,
                    Vec2{pos.x + r * 0.5, pos.y},
                    Vec2{pos.x - r * 0.5, pos.y},
                    Vec2{pos.x, pos.y + r * 0.5},
                    Vec2{pos.x, pos.y - r * 0.5}
                };
                for (int s = 0; s < 5; ++s) {
                    const Vec2 grad = terrain.triangle_gradient(sample_pts[s].x, sample_pts[s].y);
                    if (grad.length_squared() > tan_sq + 1e-12) {
                        return false;
                    }
                }
            }
        }

        const int32_t gx0 = std::max(0, static_cast<int32_t>(std::floor((pos.x - r - terrain.origin.x) / terrain.cell_size)));
        const int32_t gx1 = std::min(terrain.cols - 1, static_cast<int32_t>(std::floor((pos.x + r - terrain.origin.x) / terrain.cell_size)));
        const int32_t gy0 = std::max(0, static_cast<int32_t>(std::floor((pos.y - r - terrain.origin.y) / terrain.cell_size)));
        const int32_t gy1 = std::min(terrain.rows - 1, static_cast<int32_t>(std::floor((pos.y + r - terrain.origin.y) / terrain.cell_size)));

        if (gx0 <= gx1 && gy0 <= gy1) {
            for (int32_t iy = gy0; iy <= gy1; ++iy) {
                for (int32_t ix = gx0; ix <= gx1; ++ix) {
                    if (terrain.is_walkable_cell(ix, iy)) continue;
                    const AABB box = terrain.wall_aabb(ix, iy, rules.terrain_wall_height);
                    if (box.horizontal_distance(pos) < r - 1e-9 &&
                        z <= box.max.z - 1e-9 && (z + h) >= box.min.z + 1e-9) {
                        return false;
                    }
                }
            }
        }

        for (uint32_t i = 0u; i < actor_count; ++i) {
            const Actor& actor = actors[i];
            if (!actor.is_blocking()) continue;
            if (actor.box.horizontal_distance(pos) < r - 1e-9 &&
                z <= actor.box.max.z - 1e-9 && (z + h) >= actor.box.min.z + 1e-9) {
                return false;
            }
        }
        return true;
    }

    bool check_teleport_los_casc3d(const Vec2& target_xy, double target_z) const noexcept {
        if (rules.teleport_allows_wall_jump) {
            return true;
        }
        const Vec3 los_origin{player.x, player.y, player.z + 0.5 * rules.player_height};
        const Vec3 los_target{target_xy.x, target_xy.y, target_z + 0.5 * rules.player_height};
        const Vec3 los_vec = los_target - los_origin;
        const double los_dist = los_vec.length();
        if (!(los_dist > 1e-6)) {
            return true;
        }
        const Ray los_ray{los_origin, los_vec / los_dist};
        RayHit h;
        if (terrain.intersect_walls(los_ray, rules.terrain_wall_height, los_dist, h, mode) &&
            h.t < los_dist - 1e-5) {
            return false;
        }
        if (terrain.intersect(los_ray, los_dist, h) && h.t < los_dist - 1e-5) {
            return false;
        }
        if (terrain.intersect_overhangs(los_ray, SURFACE_TP_BLOCKING, los_dist, h) &&
            h.t < los_dist - 1e-5) {
            return false;
        }
        uint32_t b_idx = 0u;
        if (first_blocking_actor(los_ray, los_dist, b_idx, h) && h.t < los_dist - 1e-5) {
            return false;
        }
        return true;
    }

    bool validate_teleport_landing_casc3d(const Vec2& cand_xy,
                                          double& out_z,
                                          uint32_t& out_surface_id) const noexcept {
        const double dist = (cand_xy - player.xy()).length();
        if (!std::isfinite(dist) ||
            dist < rules.teleport_min_world - 1e-9 ||
            dist > rules.teleport_max_world + 1e-9) {
            return false;
        }
        if (!is_cylinder_standable(cand_xy)) {
            return false;
        }
        double z = terrain.height(cand_xy.x, cand_xy.y);
        uint32_t sid = active_surface_id;
        const int32_t cx = std::min(terrain.cols - 1, std::max(0, static_cast<int32_t>(std::floor((cand_xy.x - terrain.origin.x) / terrain.cell_size))));
        const int32_t cy = std::min(terrain.rows - 1, std::max(0, static_cast<int32_t>(std::floor((cand_xy.y - terrain.origin.y) / terrain.cell_size))));
        if (terrain.is_overhang_cell(cx, cy) && terrain.overhang_view != nullptr) {
            if (!terrain.resolve_overhang_support(cx, cy, active_surface_id, player.z,
                                                  rules.max_tp_height_delta > 0.0 ? rules.max_tp_height_delta : 1e9,
                                                  rules.max_tp_height_delta > 0.0 ? rules.max_tp_height_delta : 1e9,
                                                  rules.player_height, rules.headroom_clearance,
                                                  z, sid)) {
                return false;
            }
        }
        if (rules.max_tp_height_delta > 0.0 && std::abs(z - player.z) > rules.max_tp_height_delta + 1e-9) {
            return false;
        }
        if (!check_teleport_los_casc3d(cand_xy, z)) {
            return false;
        }
        out_z = z;
        out_surface_id = sid;
        return true;
    }

    TeleportOutcome teleport(double u, double v, const Camera& camera) noexcept {
        ClippedRay clipped;
        if (!camera.clipped_ray(u, v, clipped)) {
            return TeleportOutcome{TeleportOutcomeKind::NoGroundHit, Vec3::zero(), false};
        }
        RayHit ground_hit{};
        bool has_ground = false;
        RayHit wall_hit{};
        bool has_wall = false;
        raycast_ground_and_walls(clipped, camera, has_ground, ground_hit, has_wall, wall_hit);

        Vec3 hit_point{};
        if (has_ground && has_wall) {
            hit_point = (wall_hit.t < ground_hit.t) ? wall_hit.point : ground_hit.point;
        } else if (has_ground) {
            hit_point = ground_hit.point;
        } else if (has_wall) {
            hit_point = wall_hit.point;
        } else {
            return TeleportOutcome{TeleportOutcomeKind::NoGroundHit, Vec3::zero(), false};
        }

        Vec2 delta_xy = hit_point.xy() - player.xy();
        const double len = delta_xy.length();
        if (len > 1e-9) {
            const double clamped = std::min(rules.teleport_max_world, std::max(rules.teleport_min_world, len));
            delta_xy = delta_xy * (clamped / len);
        } else {
            return TeleportOutcome{TeleportOutcomeKind::Blocked, Vec3{player.x, player.y, 0.0}, false};
        }
        const Vec2 target_xy = player.xy() + delta_xy;
        has_walk_target = false;

        if (mode == PhysicsMode::SwiftCompat) {
            if (!rules.teleport_allows_wall_jump) {
                const Vec3 los_origin{player.x, player.y, player.z + 0.5 * rules.player_height};
                const double target_z = terrain.height(target_xy.x, target_xy.y);
                const Vec3 los_target{target_xy.x, target_xy.y, target_z + 0.5 * rules.player_height};
                const Vec3 los_vec = los_target - los_origin;
                const double los_dist = los_vec.length();
                if (los_dist > 1e-6) {
                    const Ray los_ray{los_origin, los_vec / los_dist};
                    RayHit h;
                    if (terrain.intersect_walls(los_ray, rules.terrain_wall_height, los_dist, h, mode)) {
                        return TeleportOutcome{TeleportOutcomeKind::Blocked, Vec3{target_xy.x, target_xy.y, 0.0}, false};
                    }
                    uint32_t a_idx = 0u;
                    if (first_actor(los_ray, los_dist, false, false, 0, a_idx, h) && actors[a_idx].is_blocking()) {
                        return TeleportOutcome{TeleportOutcomeKind::Blocked, Vec3{target_xy.x, target_xy.y, 0.0}, false};
                    }
                }
            }

            if (is_cylinder_standable(target_xy)) {
                const double z = terrain.height(target_xy.x, target_xy.y);
                player = Vec3{target_xy.x, target_xy.y, z};
                return TeleportOutcome{TeleportOutcomeKind::Landed, player, false};
            }

            if (rules.teleport_snap_world > 0.0) {
                const double snap_r = rules.teleport_snap_world;
                bool has_cand = false;
                Vec2 best_cand{};
                double best_dist2 = std::numeric_limits<double>::infinity();
                constexpr int rings = 2;
                constexpr int angles = 16;
                for (int ring = 1; ring <= rings; ++ring) {
                    const double rad = snap_r * static_cast<double>(ring) / static_cast<double>(rings);
                    for (int k = 0; k < angles; ++k) {
                        const double ang = 2.0 * kPi * static_cast<double>(k) / static_cast<double>(angles);
                        const Vec2 cand = target_xy + Vec2{std::cos(ang) * rad, std::sin(ang) * rad};
                        const double d2 = (cand - target_xy).length_squared();
                        if (d2 < best_dist2 && is_cylinder_standable(cand)) {
                            best_dist2 = d2;
                            best_cand = cand;
                            has_cand = true;
                        }
                    }
                }
                if (has_cand) {
                    const double z = terrain.height(best_cand.x, best_cand.y);
                    player = Vec3{best_cand.x, best_cand.y, z};
                    return TeleportOutcome{TeleportOutcomeKind::Landed, player, true};
                }
            }
            return TeleportOutcome{TeleportOutcomeKind::Blocked, Vec3{target_xy.x, target_xy.y, 0.0}, false};
        }

        double land_z = 0.0;
        uint32_t land_sid = active_surface_id;
        if (validate_teleport_landing_casc3d(target_xy, land_z, land_sid)) {
            player = Vec3{target_xy.x, target_xy.y, land_z};
            active_surface_id = land_sid;
            return TeleportOutcome{TeleportOutcomeKind::Landed, player, false};
        }

        if (rules.teleport_snap_world > 0.0) {
            const double snap_r = rules.teleport_snap_world;
            bool has_cand = false;
            Vec2 best_cand{};
            double best_z = 0.0;
            uint32_t best_sid = active_surface_id;
            double best_dist2 = std::numeric_limits<double>::infinity();
            constexpr int rings = 2;
            constexpr int angles = 16;
            for (int ring = 1; ring <= rings; ++ring) {
                const double rad = snap_r * static_cast<double>(ring) / static_cast<double>(rings);
                for (int k = 0; k < angles; ++k) {
                    const double ang = 2.0 * kPi * static_cast<double>(k) / static_cast<double>(angles);
                    const Vec2 cand = target_xy + Vec2{std::cos(ang) * rad, std::sin(ang) * rad};
                    const double d2 = (cand - target_xy).length_squared();
                    double cand_z = 0.0;
                    uint32_t cand_sid = active_surface_id;
                    if (d2 < best_dist2 && validate_teleport_landing_casc3d(cand, cand_z, cand_sid)) {
                        best_dist2 = d2;
                        best_cand = cand;
                        best_z = cand_z;
                        best_sid = cand_sid;
                        has_cand = true;
                    }
                }
            }
            if (has_cand) {
                player = Vec3{best_cand.x, best_cand.y, best_z};
                active_surface_id = best_sid;
                return TeleportOutcome{TeleportOutcomeKind::Landed, player, true};
            }
        }
        return TeleportOutcome{TeleportOutcomeKind::Blocked, Vec3{target_xy.x, target_xy.y, 0.0}, false};
    }

    bool first_swept_collision(const Vec2& start_xy,
                               const Vec2& end_xy,
                               double current_z,
                               SweepHit& out) const noexcept {
        const double r = rules.player_radius;
        const double h = rules.player_height;
        const double min_world_x = terrain.origin.x + r;
        const double max_world_x = terrain.max_x() - r;
        const double min_world_y = terrain.origin.y + r;
        const double max_world_y = terrain.max_y() - r;

        const double tan_max_sq = (mode == PhysicsMode::Casc3D && rules.max_slope_radians > 0.0)
                                      ? (std::tan(rules.max_slope_radians) * std::tan(rules.max_slope_radians))
                                      : std::numeric_limits<double>::infinity();

        double seg_z = current_z;
        bool found_collision = false;

        for_each_triangle_linear_segment(terrain, start_xy, end_xy, [&](double s0, double s1) noexcept -> bool {
            const Vec2 a_xy = start_xy + (end_xy - start_xy) * s0;
            const Vec2 b_xy = start_xy + (end_xy - start_xy) * s1;
            const Vec2 seg_dp = b_xy - a_xy;

            double a_z = terrain.height(a_xy.x, a_xy.y);
            double b_z = terrain.height(b_xy.x, b_xy.y);

            if (mode == PhysicsMode::Casc3D) {
                const Vec2 mid_xy = (a_xy + b_xy) * 0.5;
                const int32_t mx = std::min(terrain.cols - 1, std::max(0, static_cast<int32_t>(std::floor((mid_xy.x - terrain.origin.x) / terrain.cell_size))));
                const int32_t my = std::min(terrain.rows - 1, std::max(0, static_cast<int32_t>(std::floor((mid_xy.y - terrain.origin.y) / terrain.cell_size))));

                if (terrain.is_overhang_cell(mx, my)) {
                    if (terrain.overhang_view != nullptr) {
                        double next_z = seg_z;
                        uint32_t next_sid = active_surface_id;
                        if (!terrain.resolve_overhang_support(mx, my, active_surface_id, seg_z,
                                                              rules.max_step_up, rules.max_step_down,
                                                              rules.player_height, rules.headroom_clearance,
                                                              next_z, next_sid)) {
                            out = SweepHit{s0, -seg_dp.unit()};
                            exp014_record(5,mx,my,-1,a_xy.x,a_xy.y,seg_z,out.normal_xy.x,out.normal_xy.y,s0);
                            found_collision = true;
                            return true;
                        }
                        a_z = seg_z;
                        b_z = next_z;
                        seg_z = next_z;
                    } else if (rules.enforce_overhang_no_walk) {
                        out = SweepHit{s0, -seg_dp.unit()};
                            exp014_record(5,mx,my,-1,a_xy.x,a_xy.y,seg_z,out.normal_xy.x,out.normal_xy.y,s0);
                        found_collision = true;
                        return true;
                    }
                } else {
                    const Vec2 grad = terrain.triangle_gradient(mid_xy.x, mid_xy.y);
                    const double slope_sq = grad.length_squared();
                    if (slope_sq > tan_max_sq + 1e-12) {
                        const double dir_dot_grad = seg_dp.dot(grad);
                        if (dir_dot_grad > 1e-12) {
                            out = SweepHit{s0, -grad.unit()};
                            exp014_record(4,mx,my,-1,a_xy.x,a_xy.y,seg_z,out.normal_xy.x,out.normal_xy.y,s0);
                            found_collision = true;
                            return true;
                        }
                        if (!rules.allow_cliff_drop) {
                            if (dir_dot_grad < -1e-12 && s0 > 1e-12) {
                                out = SweepHit{s0, grad.unit()};
                            exp014_record(4,mx,my,-1,a_xy.x,a_xy.y,seg_z,out.normal_xy.x,out.normal_xy.y,s0);
                                found_collision = true;
                                return true;
                            }
                            if (s0 > 1e-12 && std::abs(dir_dot_grad) <= 1e-12) {
                                out = SweepHit{s0, -seg_dp.unit()};
                                found_collision = true;
                                return true;
                            }
                        }
                    }
                    seg_z = b_z;
                }
            }

            const Vec3 a3{a_xy.x, a_xy.y, a_z};
            const Vec3 b3{b_xy.x, b_xy.y, b_z};

            double best_local_t = std::numeric_limits<double>::infinity();
            Vec2 best_normal = Vec2::zero();
            int cause=3, hit_x=-1, hit_y=-1, hit_actor=-1;

            if (seg_dp.x < -1e-12 && b_xy.x < min_world_x) {
                const double t = std::max(0.0, (min_world_x - a_xy.x) / seg_dp.x);
                if (t <= 1.0 && t < best_local_t) {
                    best_local_t = t;
                    best_normal = Vec2{1.0, 0.0};
                }
            }
            if (seg_dp.x > 1e-12 && b_xy.x > max_world_x) {
                const double t = std::max(0.0, (max_world_x - a_xy.x) / seg_dp.x);
                if (t <= 1.0 && t < best_local_t) {
                    best_local_t = t;
                    best_normal = Vec2{-1.0, 0.0};
                }
            }
            if (seg_dp.y < -1e-12 && b_xy.y < min_world_y) {
                const double t = std::max(0.0, (min_world_y - a_xy.y) / seg_dp.y);
                if (t <= 1.0 && t < best_local_t) {
                    best_local_t = t;
                    best_normal = Vec2{0.0, 1.0};
                }
            }
            if (seg_dp.y > 1e-12 && b_xy.y > max_world_y) {
                const double t = std::max(0.0, (max_world_y - a_xy.y) / seg_dp.y);
                if (t <= 1.0 && t < best_local_t) {
                    best_local_t = t;
                    best_normal = Vec2{0.0, -1.0};
                }
            }

            const int32_t lo_x = std::max(0, static_cast<int32_t>(std::floor((std::min(a_xy.x, b_xy.x) - r - terrain.origin.x) / terrain.cell_size)) - 1);
            const int32_t hi_x = std::min(terrain.cols - 1, static_cast<int32_t>(std::floor((std::max(a_xy.x, b_xy.x) + r - terrain.origin.x) / terrain.cell_size)) + 1);
            const int32_t lo_y = std::max(0, static_cast<int32_t>(std::floor((std::min(a_xy.y, b_xy.y) - r - terrain.origin.y) / terrain.cell_size)) - 1);
            const int32_t hi_y = std::min(terrain.rows - 1, static_cast<int32_t>(std::floor((std::max(a_xy.y, b_xy.y) + r - terrain.origin.y) / terrain.cell_size)) + 1);

            if (lo_x <= hi_x && lo_y <= hi_y) {
                for (int32_t iy = lo_y; iy <= hi_y; ++iy) {
                    for (int32_t ix = lo_x; ix <= hi_x; ++ix) {
                        if (terrain.is_walkable_cell(ix, iy)) continue;
                        const AABB box = terrain.wall_aabb(ix, iy, rules.terrain_wall_height);
                        SweepHit hit;
                        if (sweep_linear_cylinder_against_aabb(a3, b3, r, h, box, hit, mode) &&
                            hit.t < best_local_t) {
                            best_local_t = hit.t;
                            best_normal = hit.normal_xy; cause=1; hit_x=ix; hit_y=iy;
                        }
                    }
                }
            }

            for (uint32_t ai = 0u; ai < actor_count; ++ai) {
                const Actor& actor = actors[ai];
                if (!actor.is_blocking()) continue;
                SweepHit hit;
                if (sweep_linear_cylinder_against_aabb(a3, b3, r, h, actor.box, hit, mode) &&
                    hit.t < best_local_t) {
                    best_local_t = hit.t;
                    best_normal = hit.normal_xy; cause=2; hit_actor=int(ai);hit_x=hit_y=-1;
                }
            }

            if (best_local_t <= 1.0) {
                const double global_t = s0 + (s1 - s0) * best_local_t;
                out = SweepHit{global_t, best_normal};
                const auto p=a_xy+(b_xy-a_xy)*best_local_t;
                exp014_record(cause,hit_x,hit_y,hit_actor,p.x,p.y,a_z+(b_z-a_z)*best_local_t,best_normal.x,best_normal.y,global_t);
                found_collision = true;
                return true;
            }
            return false;
        });

        return found_collision;
    }

    void step_walk(double dt, bool has_velocity_xy = false, const Vec2& velocity_xy = Vec2::zero()) noexcept {
        if (!std::isfinite(dt) || !(dt > 0.0) || !terrain.is_valid()) {
            return;
        }

        Vec2 total_remaining{};
        if (has_velocity_xy) {
            if (!velocity_xy.is_finite()) return;
            const double speed = velocity_xy.length();
            const double cap = rules.walk_speed_world_per_sec;
            const Vec2 clamped_vel = (speed > cap) ? (velocity_xy * (cap / speed)) : velocity_xy;
            total_remaining = clamped_vel * dt;
            has_walk_target = false;
        } else if (has_walk_target) {
            const Vec2 to_target = walk_target - player.xy();
            const double dist = to_target.length();
            if (dist <= 1e-4) {
                has_walk_target = false;
                return;
            }
            const double step_len = std::min(dist, rules.walk_speed_world_per_sec * dt);
            total_remaining = (to_target / dist) * step_len;
        } else {
            return;
        }

        if (mode == PhysicsMode::Casc3D && rules.enable_slope_speed_attenuation) {
            const double rem_len = total_remaining.length();
            if (rem_len > 1e-12) {
                const Vec2 dir = total_remaining / rem_len;
                const Vec2 grad = terrain.triangle_gradient(player.x, player.y);
                const double directional_slope = grad.dot(dir);
                const double scale = 1.0 / std::sqrt(1.0 + directional_slope * directional_slope);
                total_remaining = total_remaining * scale;
            }
        }

        uint32_t substeps = 1u;
        if (mode == PhysicsMode::Casc3D && rules.max_walk_substep_cells > 0.0) {
            const double max_sub_dist = rules.max_walk_substep_cells * terrain.cell_size;
            const double total_len = total_remaining.length();
            if (total_len > max_sub_dist && max_sub_dist > 1e-9) {
                substeps = static_cast<uint32_t>(std::ceil(total_len / max_sub_dist));
            }
        }

        Vec2 current_xy = player.xy();
        double current_z = player.z;
        const Vec2 sub_move = total_remaining / static_cast<double>(substeps);

        for (uint32_t sub = 0u; sub < substeps; ++sub) {
            Vec2 remaining = sub_move;
            for (int iter = 0; iter < 3; ++iter) {
                const double rem_len = remaining.length();
                if (rem_len <= 1e-7) break;
                const Vec2 desired_end = current_xy + remaining;
                SweepHit hit;
                if (first_swept_collision(current_xy, desired_end, current_z, hit)) {
                    const double safe_t = std::max(0.0, hit.t - 1e-6 / std::max(1e-6, rem_len));
                    current_xy = current_xy + remaining * safe_t;
                    const Vec2 leftover = remaining * (1.0 - safe_t);
                    const double into_wall = leftover.dot(hit.normal_xy);
                    if (into_wall < 0.0) {
                        remaining = leftover - hit.normal_xy * into_wall;
                    } else {
                        remaining = leftover;
                    }
                } else {
                    current_xy = desired_end;
                    break;
                }
            }

            if (mode == PhysicsMode::Casc3D) {
                const int32_t ix = std::min(terrain.cols - 1, std::max(0, static_cast<int32_t>(std::floor((current_xy.x - terrain.origin.x) / terrain.cell_size))));
                const int32_t iy = std::min(terrain.rows - 1, std::max(0, static_cast<int32_t>(std::floor((current_xy.y - terrain.origin.y) / terrain.cell_size))));
                if (terrain.is_overhang_cell(ix, iy) && terrain.overhang_view != nullptr) {
                    double next_z = current_z;
                    uint32_t next_sid = active_surface_id;
                    if (terrain.resolve_overhang_support(ix, iy, active_surface_id, current_z,
                                                          rules.max_step_up, rules.max_step_down,
                                                          rules.player_height, rules.headroom_clearance,
                                                          next_z, next_sid)) {
                        current_z = next_z;
                        active_surface_id = next_sid;
                    }
                } else {
                    current_z = terrain.height(current_xy.x, current_xy.y);
                }
            } else {
                current_z = terrain.height(current_xy.x, current_xy.y);
            }
        }

        player = Vec3{current_xy.x, current_xy.y, current_z};
        if (has_walk_target && (walk_target - player.xy()).length() <= 0.05) {
            has_walk_target = false;
        }
    }

    bool render_raw_floor_mask_bytes(int32_t side,
                                     double native_span_px,
                                     double map_scale,
                                     uint8_t* out_bytes) const noexcept {
        return render_floor_mask_bytes(terrain, player.xy(), side, native_span_px, map_scale, out_bytes);
    }

    bool render_raw_floor_mask_bits(int32_t side,
                                    double native_span_px,
                                    double map_scale,
                                    uint8_t* out_bits) const noexcept {
        return render_floor_mask_bits(terrain, player.xy(), side, native_span_px, map_scale, out_bits);
    }

    uint32_t detect_visible_objects(const Camera& truth_camera,
                                    const Viewport* viewport,
                                    Detection* out_dets,
                                    uint32_t max_dets) const noexcept {
        if (out_dets == nullptr || max_dets == 0u) {
            return 0u;
        }
        uint32_t count = 0u;

        const auto to_frame_rect = [&](const Rect2& content_rect, Rect2& out_rect) noexcept -> bool {
            if (viewport == nullptr) {
                out_rect = content_rect;
                return true;
            }
            return viewport->content_rect_to_frame(content_rect, out_rect);
        };

        for (uint32_t ai = 0u; ai < actor_count; ++ai) {
            const Actor& actor = actors[ai];
            if (!actor.is_visible_target()) continue;

            BoxProjection proj;
            if (!truth_camera.project_clipped_box(actor.box, proj, mode)) {
                continue;
            }

            bool visible = false;
            for (uint32_t si = 0u; si < proj.sample_count; ++si) {
                const Vec2& uv = proj.samples[si];
                ClippedRay cray;
                if (!truth_camera.clipped_ray(uv.x, uv.y, cray)) continue;
                RayHit self_hit;
                if (!actor.box.intersect(cray.ray, cray.max_t, self_hit)) continue;

                const double occluder_limit = std::max(0.0, self_hit.t - 1e-5);
                if (occluder_limit > 0.0) {
                    RayHit h;
                    uint32_t other_idx = 0u;
                    if (first_actor(cray.ray, occluder_limit, true, true, actor.id, other_idx, h) &&
                        h.t < occluder_limit) {
                        continue;
                    }
                    if (terrain.intersect_walls(cray.ray, rules.terrain_wall_height, occluder_limit, h, mode) &&
                        h.t < occluder_limit) {
                        continue;
                    }
                    if (terrain.intersect(cray.ray, occluder_limit, h) && h.t < occluder_limit) {
                        continue;
                    }
                    if (mode == PhysicsMode::Casc3D &&
                        terrain.intersect_overhangs(cray.ray, SURFACE_OPAQUE, occluder_limit, h) &&
                        h.t < occluder_limit) {
                        continue;
                    }
                }
                visible = true;
                break;
            }

            if (!visible) continue;

            Rect2 frame_rect;
            if (!to_frame_rect(proj.bbox, frame_rect)) {
                continue;
            }

            if (count < max_dets) {
                out_dets[count++] = Detection{detection_kind_for_actor(actor.kind), frame_rect, 1.0};
            }

            if (actor.kind != ActorKind::Pillar && actor.box.distance(player) <= rules.prompt_distance) {
                const double prompt_w = std::min(0.12, std::max(0.04, proj.bbox.width() * 0.6));
                const double prompt_h = 0.035;
                const double prompt_x = std::min(1.0 - prompt_w, std::max(0.0, proj.bbox.mid_u() - 0.5 * prompt_w));
                const double prompt_y = std::min(1.0 - prompt_h, std::max(0.0, proj.bbox.min_v - prompt_h));
                const Rect2 prompt_content{prompt_x, prompt_y, prompt_x + prompt_w, prompt_y + prompt_h};
                Rect2 prompt_frame;
                if (to_frame_rect(prompt_content, prompt_frame)) {
                    if (count < max_dets) {
                        out_dets[count++] = Detection{DetectionKind::InteractPrompt, prompt_frame, 1.0};
                    }
                }
            }
        }
        return count;
    }
};

} // namespace d4::geom3d
