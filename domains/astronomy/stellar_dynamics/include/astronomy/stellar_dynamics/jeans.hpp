// Steady spherical Jeans equations through fourth order. A tracer population need not follow
// the gravitating mass. See Richardson & Fairbairn (2013), Cappellari (2015), and
// Bañares-Hernández, Read & Júlio (2026), eqs. 3–18. The README gives the closure assumptions.
#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>

#include <astronomy/stellar_dynamics/potentials.hpp>
#include <calx/quadrature/gauss.hpp>

namespace astronomy::stellar_dynamics {

struct Tracer {
  double scale;  // characteristic radius used for the quadrature
  std::function<double(double)> density;
};

inline Tracer plummer_tracer(double a, double total = 1) {
  if (!(a > 0 && std::isfinite(a) && total > 0 && std::isfinite(total)))
    throw std::invalid_argument("stellar_dynamics: invalid Plummer tracer");
  return {a, [=](double r) {
    const double h = std::hypot(a, r);
    return 3 * total / (4 * std::numbers::pi) * (a / h) * (a / h) / h / h / h;
  }};
}

// beta(r) = beta0 + (beta_inf - beta0) r²/(r²+a²).
// Equal endpoints give constant anisotropy. {0,1,a} gives Osipkov-Merritt anisotropy.
struct Anisotropy {
  double beta0 = 0, beta_inf = 0, a = 1;

  bool operator==(const Anisotropy&) const = default;

  bool valid() const {
    return std::isfinite(beta0) && beta0 < 1 && std::isfinite(beta_inf) && beta_inf <= 1 && a > 0 && std::isfinite(a);
  }

  double one_minus_beta(double r) const {
    const double h = std::hypot(a, r), x = r / h, y = a / h;
    return (1 - beta0) * y * y + (1 - beta_inf) * x * x;
  }

  // Ratio of the integrating factors exp(2 integral beta d log r) at s and r.
  double ratio(double s, double r) const {
    if (beta0 == beta_inf) return beta0 == 0 ? 1 : std::pow(s / r, 2 * beta0);
    const double q = std::hypot(a, s) / std::hypot(a, r);
    if (beta0 == 0 && beta_inf == 1) return q * q;
    return std::pow(s / r, 2 * beta0) * std::pow(q, 2 * (beta_inf - beta0));
  }
};

struct VelocityMoments {
  double second = 0, fourth = 0;

  double kurtosis() const { return fourth / second / second; }

  // Independent Gaussian measurement noise on an already centred velocity.
  VelocityMoments observed(double error) const {
    if (!(error >= 0 && std::isfinite(error))) throw std::invalid_argument("stellar_dynamics: invalid velocity uncertainty");
    const double u = error * error;
    return {second + u, fourth + 6 * second * u + 3 * u * u};
  }

  // A second-moment approximation for one velocity residual. The fourth moment is a separate diagnostic.
  double gaussian_log_likelihood(double residual, double error = 0) const {
    const double variance = observed(error).second;
    if (!(std::isfinite(residual) && variance > 0 && std::isfinite(variance)))
      throw std::invalid_argument("stellar_dynamics: invalid velocity or variance");
    return -0.5 * (std::log(2 * std::numbers::pi * variance) + residual * residual / variance);
  }
};

struct IntrinsicMoments {
  VelocityMoments radial, tangential;  // one tangential component
  double mixed;                       // <v_r² v_theta²>
};

struct ProjectedMoments {
  double surface_density;
  VelocityMoments line_of_sight, pm_radial, pm_tangential;  // all in physical velocity units
};

class SphericalJeans {
 public:
  SphericalJeans(SphericalPotential potential, Tracer tracer, Anisotropy beta = {},
                 std::optional<Anisotropy> beta4 = std::nullopt, std::size_t order = 48)
      : potential_(std::move(potential)), tracer_(std::move(tracer)), beta_(beta), beta4_(beta4.value_or(beta)),
        rule_(calx::quadrature::gauss_legendre(order)) {
    if (!(tracer_.scale > 0 && std::isfinite(tracer_.scale) && tracer_.density && beta_.valid() && beta4_.valid() && order >= 4))
      throw std::invalid_argument("stellar_dynamics: invalid Jeans model or order < 4");
  }

  IntrinsicMoments intrinsic(double r) const {
    if (!(r > 0 && std::isfinite(r))) throw std::invalid_argument("stellar_dynamics: intrinsic radius must be positive");
    const double n = density(r);
    if (n == 0) throw std::domain_error("stellar_dynamics: no tracers at radius");
    const auto field = potential_(r);
    // With equal integrating factors, swapping the order of the two integrations leaves
    // integral_r^s g(u) du = Phi(s) - Phi(r). Both pressures then cost a single pass.
    const bool same = beta_ == beta4_;
    double p2 = 0, p4 = 0;
    integrate(r, r, [&](double s, double ds) {
      const auto f = potential_(s);
      const double term = ds * f.g * density(s) * beta_.ratio(s, r);
      p2 += term;
      p4 += same ? 3 * term * (f.phi - field.phi) : 3 * ds * f.g * pressure(s) * beta4_.ratio(s, r);
    });
    const double m2 = p2 / n, m4 = p4 / n;
    const double t2 = beta_.one_minus_beta(r), t4 = beta4_.one_minus_beta(r);
    const double h = std::hypot(r, beta4_.a), x = r / h, y = beta4_.a / h;
    // D = 1 - beta4 - (r/2) d beta4/dr. This form avoids cancellation at large r.
    const double D = (1 - beta4_.beta0) * y * y * y * y + (1 - beta4_.beta_inf) * x * x * (1 + y * y);
    const double tangential4 = 0.5 * (t4 * t4 + D) * m4 + 0.75 * (t2 - t4) * m2 * r * field.g;
    if (!(m2 > 0 && std::isfinite(m2) && m4 > 0 && std::isfinite(m4) && tangential4 > 0 && std::isfinite(tangential4)))
      throw std::domain_error("stellar_dynamics: invalid moments, check profiles and quadrature");
    return {{m2, m4}, {t2 * m2, tangential4}, t4 * m4 / 3};
  }

  ProjectedMoments projected(double R) const {
    if (!(R >= 0 && std::isfinite(R))) throw std::invalid_argument("stellar_dynamics: invalid projected radius");
    if (R == 0) {
      // The central line of sight requires regular profiles. Singular cusps need a finite aperture.
      if (beta_.beta0 != 0 || beta4_.beta0 != 0 || !std::isfinite(potential_(0).phi) || !(density(0) > 0))
        throw std::domain_error("stellar_dynamics: central projection requires regular profiles");
    }
    ProjectedMoments out{};
    // Integrate over line-of-sight depth z. The Abel endpoint singularity disappears.
    integrate(0, R, [&](double z, double dz) {
      const double r = std::hypot(z, R), w = 2 * dz * density(r);
      if (w == 0) return;
      const auto m = intrinsic(r);
      out.surface_density += w;
      // c and d are squared direction cosines along the radial and tangential axes.
      auto add = [&](VelocityMoments& to, double c, double d) {
        to.second += w * (c * m.radial.second + d * m.tangential.second);
        to.fourth += w * (c * c * m.radial.fourth + 6 * c * d * m.mixed + d * d * m.tangential.fourth);
      };
      const double c = (z / r) * (z / r), d = (R / r) * (R / r);
      add(out.line_of_sight, c, d);
      add(out.pm_radial, d, c);
      add(out.pm_tangential, 0, 1);
    });
    if (!(out.surface_density > 0 && std::isfinite(out.surface_density)))
      throw std::domain_error("stellar_dynamics: invalid projected tracer density");
    for (auto m : {&out.line_of_sight, &out.pm_radial, &out.pm_tangential}) {
      m->second /= out.surface_density;
      m->fourth /= out.surface_density;
    }
    return out;
  }

 private:
  SphericalPotential potential_;
  Tracer tracer_;
  Anisotropy beta_, beta4_;
  calx::quadrature::Rule rule_;

  double density(double r) const {
    const double n = tracer_.density(r);
    if (!(n >= 0 && std::isfinite(n))) throw std::domain_error("stellar_dynamics: invalid tracer density");
    return n;
  }

  // Resolve a cusp at radii much smaller than the tracer scale before mapping the
  // remaining half-line with s = start + scale * t / (1 - t).
  template <class F>
  void integrate(double start, double radius, F&& f) const {
    while (radius > 0 && radius < tracer_.scale / 4) {
      const double half = 1.5 * radius;
      for (std::size_t i = 0; i < rule_.x.size(); ++i)
        f(start + half * (1 + rule_.x[i]), half * rule_.w[i]);
      start += 2 * half;
      radius *= 4;
    }
    const double scale = std::hypot(tracer_.scale, radius);
    for (std::size_t i = 0; i < rule_.x.size(); ++i) {
      const double t = (1 + rule_.x[i]) / 2;
      f(start + scale * t / (1 - t), scale * rule_.w[i] / (2 * (1 - t) * (1 - t)));
    }
  }

  double pressure(double r) const {
    double p = 0;
    integrate(r, r, [&](double s, double ds) { p += ds * density(s) * potential_(s).g * beta_.ratio(s, r); });
    return p;
  }
};

}  // namespace astronomy::stellar_dynamics
