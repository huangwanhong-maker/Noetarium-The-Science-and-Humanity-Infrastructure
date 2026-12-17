// Smooth galactic fields. Supply masses as GM and use a consistent length and time unit.
// Phi vanishes at infinity. In a sphere g = dPhi/dr is positive, a = -g r_hat.
// See Bovy, Dynamics and Astrophysics of Galaxies, sections 2.4 and 7.2.
#pragma once

#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <vector>

#include <calx/integrators/symplectic.hpp>
#include <physis/mechanics/two_body.hpp>

namespace astronomy::stellar_dynamics {

using physis::mechanics::Vec3;
using physis::mechanics::cross;
using physis::mechanics::dot;
using physis::mechanics::norm;

struct RadialField {
  double phi = 0, g = 0, four_pi_g_rho = 0;
};

struct Sphere {
  enum class Law { point, plummer, isochrone, hernquist, nfw };
  Law law;
  double gm, scale;
};

inline Sphere point_mass(double gm) { return {Sphere::Law::point, gm, 0}; }
inline Sphere plummer(double gm, double a) { return {Sphere::Law::plummer, gm, a}; }
inline Sphere isochrone(double gm, double b) { return {Sphere::Law::isochrone, gm, b}; }
inline Sphere hernquist(double gm, double a) { return {Sphere::Law::hernquist, gm, a}; }
// gm_scale = 4 pi G rho_s r_s^3. The untruncated halo has no finite total mass.
inline Sphere nfw(double gm_scale, double r_s) { return {Sphere::Law::nfw, gm_scale, r_s}; }

class SphericalPotential {
 public:
  SphericalPotential(std::initializer_list<Sphere> terms) : terms_(terms) {
    for (const auto& p : terms_)
      if (!(p.gm > 0 && std::isfinite(p.gm) && std::isfinite(p.scale) &&
            (p.law == Sphere::Law::point ? p.scale == 0 : p.scale > 0)))
        throw std::invalid_argument("stellar_dynamics: positive GM and scale required");
  }

  RadialField operator()(double r) const {
    if (!(r >= 0 && std::isfinite(r))) throw std::invalid_argument("stellar_dynamics: invalid radius");
    RadialField f;
    for (auto [law, gm, b] : terms_) {
      if (law == Sphere::Law::plummer || law == Sphere::Law::isochrone) {
        const double s = std::hypot(r, b), h = law == Sphere::Law::plummer ? s : s + b;
        const double w = gm / s / h / h, u = b / s;
        f.phi -= gm / h;
        f.g += r * w;
        f.four_pi_g_rho += w * (law == Sphere::Law::plummer ? 3 * u * u : u * (2 + u));
      } else {
        if (r == 0) throw std::domain_error("stellar_dynamics: singular density at the origin");
        if (law == Sphere::Law::nfw) {
          const double x = r / b, l = std::log1p(x);
          // log(1+x) - x/(1+x) starts at order x². Keep the finite force at small radii.
          const double shape = x < 1e-3 ? 0.5 + x * (-2.0/3 + x * (0.75 + x * (-0.8 + x * (5.0/6))))
                                       : (l - x / (1 + x)) / x / x;
          f.phi -= gm / r * l;
          f.g += gm / b / b * shape;
          f.four_pi_g_rho += gm / r / (r + b) / (r + b);
        } else {  // A point mass is the zero-scale Hernquist limit away from the origin.
          f.phi -= gm / (r + b);
          f.g += gm / (r + b) / (r + b);
          f.four_pi_g_rho += 2 * gm / r / (r + b) / (r + b) * (b / (r + b));
        }
      }
    }
    return f;
  }

 private:
  std::vector<Sphere> terms_;
};

struct MiyamotoNagai {
  double gm, a, b;  // radial scale a >= 0, vertical scale b > 0
};

struct GalacticField {
  double phi;
  Vec3 acceleration;
};

// Keeping the flattened components separate prevents their accidental use in spherical actions or Jeans models.
struct Galaxy {
  SphericalPotential spheres;
  std::vector<MiyamotoNagai> discs;

  GalacticField operator()(const Vec3& x) const {
    const double r = norm(x);
    const auto spherical = spheres(r);
    GalacticField field{spherical.phi, {}};
    if (r > 0)
      for (int i = 0; i < 3; ++i) field.acceleration[i] = -spherical.g * (x[i] / r);
    for (auto [gm, a, b] : discs) {
      if (!(gm > 0 && a >= 0 && b > 0 && std::isfinite(gm) && std::isfinite(a) && std::isfinite(b)))
        throw std::invalid_argument("stellar_dynamics: invalid Miyamoto-Nagai disc");
      const double h = std::hypot(x[2], b), d = std::hypot(x[0], x[1], a + h), w = gm / d / d / d;
      field.phi -= gm / d;
      field.acceleration[0] -= w * x[0];
      field.acceleration[1] -= w * x[1];
      field.acceleration[2] -= w * x[2] * ((a + h) / h);
    }
    return field;
  }

  double circular_speed(double radius) const {
    if (!(radius > 0)) throw std::invalid_argument("stellar_dynamics: positive cylindrical radius required");
    return std::sqrt(-radius * (*this)({radius, 0, 0}).acceleration[0]);
  }

  // One fixed step for a tracer star with no back-reaction on the field.
  void step(Vec3& x, Vec3& v, double dt) const {
    if (!std::isfinite(dt)) throw std::invalid_argument("stellar_dynamics: invalid time step");
    auto gradient = [&](const Vec3& q, Vec3& d) {
      d = (*this)(q).acceleration;
      for (double& u : d) u = -u;
    };
    calx::integrators::stormer_verlet<3>({1, 1, 1}, gradient, x, v, dt);
  }
};

}  // namespace astronomy::stellar_dynamics
