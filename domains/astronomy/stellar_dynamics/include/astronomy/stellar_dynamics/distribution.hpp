// Eddington and Osipkov-Merritt inversion. Relative potential is -Phi,
// with Phi(infinity)=0. See distribution.md for the integration variables.
#pragma once
#include "jeans.hpp"
#include <algorithm>
#include <limits>

namespace astronomy::stellar_dynamics {

struct AugmentedDensity {
  // h(Psi)=(1+r^2/ra^2) nu(r), h(0)=0. Derivatives are with respect to Psi.
  std::function<double(double)> value, second;
  double slope_at_zero;
  double maximum;            // maximum relative potential, possibly infinite
  double scale;              // length scale for the sightline integral
  bool central_cusp = false; // divergent central surface density and DF
  // Optional stable h''(maximum-gap) in terms of the absolute gap.
  std::function<double(double)> second_from_gap{};
};
enum class VelocityChannel { line_of_sight, sky_radial, sky_tangential };
struct LocalKinematics {
  double density;
  IntrinsicMoments moments;
};
struct VelocityProfile {
  double surface_density;
  double density; // conditional density per physical velocity
};

class SphericalDF {
  static constexpr double pi = std::numbers::pi;
  static constexpr double isotropic = std::numeric_limits<double>::infinity();
  SphericalPotential potential_;
  AugmentedDensity h_;
  double ra_;
  calx::quadrature::Rule rule_;

  static size_t order(size_t n) {
    if (n < 8 || n > 512) throw std::invalid_argument("spherical DF: quadrature order outside [8,512]");
    return n;
  }
  static double finite(long double x) {
    if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
      throw std::overflow_error("spherical DF: nonfinite result");
    return static_cast<double>(x);
  }
  static double positive(double x) {
    if (!(x > 0 && std::isfinite(x))) throw std::domain_error("spherical DF: expected finite positive quantity");
    return x;
  }
  static double nonnegative(double x) {
    if (!(x >= 0 && std::isfinite(x))) throw std::domain_error("spherical DF: negative or nonfinite density");
    return x;
  }
  double factor(double r) const {
    const auto u = r / ra_;
    return finite(1.L + static_cast<long double>(u) * u);
  }
  double psi(double r) const {
    const double x = positive(-potential_(r).phi);
    if (x > h_.maximum) throw std::domain_error("spherical DF: potential exceeds profile support");
    return x;
  }
  // A central cusp concentrates the integrand in a region of width
  // sqrt((Psi_max - Q)/Q). Resolve it before growing the panels.
  template <class F> void angles(double q, F f) const {
    const double end = pi / 2;
    double lo = 0, hi = end;
    if (h_.central_cusp && q > .875 * h_.maximum) {
      if (q >= h_.maximum) throw std::domain_error("spherical DF: unresolved central cusp");
      hi = std::sqrt((h_.maximum - q) / q);
    }
    while (lo < end) {
      const auto half = .5 * (hi - lo);
      for (size_t i = 0; i < rule_.x.size(); ++i) {
        const double theta = lo + half * (1 + rule_.x[i]);
        f(std::sin(theta), std::cos(theta), half * rule_.w[i]);
      }
      lo = hi;
      hi = std::min(end, 2 * hi);
    }
  }
  // Abel kernel or its integral. Psi=Q cos²(theta) removes the
  // endpoint singularity at Psi=Q. The boundary term is kept explicitly.
  double invert(double q, bool integrated) const {
    if (!std::isfinite(q) || q > h_.maximum) throw std::domain_error("spherical DF: binding energy outside domain");
    if (q <= 0) return 0;
    if (q == h_.maximum && h_.central_cusp) throw std::domain_error("spherical DF: divergent binding endpoint");
    const auto root = std::sqrt(q);
    const long double constant = 1.L / (std::numbers::sqrt2_v<long double> * 2 * pi * pi);
    long double value = integrated ? 2.L * root * h_.slope_at_zero : static_cast<long double>(h_.slope_at_zero) / root;
    angles(q, [&](double s, double c, double weight) {
      auto kernel = 2.L * root * c * weight;
      if (integrated) kernel *= 2.L * q * s * s;
      const auto arg = q * c * c;
      const auto derivative =
          h_.second_from_gap && arg > h_.maximum * .5 ? h_.second_from_gap((h_.maximum - q) + q * s * s) : h_.second(arg);
      value += kernel * finite(derivative);
    });
    return finite(constant * value);
  }

  static double scale_ratio(double gm, double a, double total, double ra) {
    positive(gm);
    positive(a);
    positive(total);
    if (!(ra > 0)) throw std::invalid_argument("spherical DF: anisotropy radius must be positive");
    const long double t = static_cast<long double>(a) / ra;
    return finite(t * t);
  }

public:
  SphericalDF(SphericalPotential potential, AugmentedDensity h, double anisotropy_radius = isotropic, size_t n = 40)
      : potential_(std::move(potential)), h_(std::move(h)), ra_(anisotropy_radius),
        rule_(calx::quadrature::gauss_legendre(order(n))) {
    if (!(ra_ > 0 && h_.value && h_.second && h_.maximum > 0 && h_.scale > 0 && std::isfinite(h_.scale) &&
          std::isfinite(h_.slope_at_zero) && h_.value(0) == 0))
      throw std::invalid_argument("spherical DF: invalid density or radius");
  }

  // Two matched potential and tracer shape families. Total is an
  // independent tracer number or luminosity, not the gravitational GM.
  static SphericalDF plummer_model(double gm, double a, double total = 1, double ra = isotropic, size_t n = 40) {
    const double k = scale_ratio(gm, a, total, ra);
    const double p = positive(gm / a), norm = positive(finite(3.L * total / (4 * pi) / a / a / a));
    AugmentedDensity h{[=](double psi) {
                         const auto x = psi / p;
                         return norm * x * x * x * (x * x + k * (1 - x) * (1 + x));
                       },
                       [=](double psi) {
                         const auto x = psi / p;
                         return finite(static_cast<long double>(norm) * x * (20 * (1 - k) * x * x + 6 * k) / p / p);
                       },
                       0, p, a};
    return SphericalDF({plummer(gm, a)}, h, ra, n);
  }
  static SphericalDF hernquist_model(double gm, double a, double total = 1, double ra = isotropic, size_t n = 40) {
    const double k = scale_ratio(gm, a, total, ra);
    const double p = positive(gm / a), norm = positive(finite(static_cast<long double>(total) / (2 * pi) / a / a / a));
    AugmentedDensity h{
        [=](double psi) {
          const auto x = psi / p, u = 1 - x;
          return norm * x * x * (x * x / u + k * u);
        },
        [=](double psi) {
          const auto x = psi / p, u = 1 - x, t = x / u;
          return finite(static_cast<long double>(norm) * (x * t * (12 + 8 * t + 2 * t * t) + k * (2 - 6 * x)) / p / p);
        },
        0,
        p,
        a,
        true,
        [=](double gap) {
          const auto u = gap / p, x = 1 - u;
          return finite(static_cast<long double>(norm) * (2 / u / u / u - 2 - 6 * x + k * (2 - 6 * x)) / p / p);
        }};
    return SphericalDF({hernquist(gm, a)}, h, ra, n);
  }

  double relative_potential(double r) const { return psi(r); }
  double anisotropy(double r) const {
    nonnegative(r);
    const auto u = r / std::hypot(ra_, r);
    return u * u;
  }
  double density(double r) const { return nonnegative(h_.value(psi(r)) / factor(r)); }

  // These signed values allow a proposed density to fail the positivity test.
  double distribution(double q) const { return invert(q, false); }
  double cumulative(double q) const { return invert(q, true); }
  double phase_density(double r, double radial, double tangential_speed) const {
    const auto energy = psi(r);
    const long double vr = finite(radial), vt = nonnegative(tangential_speed);
    const auto q = energy - .5L * (vr * vr + factor(r) * vt * vt);
    return q <= 0 ? 0 : nonnegative(distribution(static_cast<double>(q)));
  }

  // Integrate the recovered DF in stretched, isotropic velocity space.
  // No derivatives of a Jeans moment or of the input tracer are used.
  LocalKinematics reconstruct(double r) const {
    const auto energy = psi(r), a = factor(r);
    long double m0 = 0, m2 = 0, m4 = 0;
    angles(energy, [&](double s, double c, double weight) {
      const long double u2 = 2.L * energy * s * s;
      const auto w = weight * std::sqrt(2.L * energy) * c * u2 * nonnegative(distribution(energy * c * c));
      m0 += w;
      m2 += w * u2;
      m4 += w * u2 * u2;
    });
    const auto nu = positive(finite(4 * pi * m0 / a));
    const auto radial2 = finite(m2 / (3 * m0)), radial4 = finite(m4 / (5 * m0));
    return {nu, {{radial2, radial4}, {radial2 / a, radial4 / a / a}, radial4 / 3 / a}};
  }

  // Density per unit volume and unit measured velocity. The cosine is
  // between the velocity measurement axis and the radial direction.
  double marginal(double r, double v, double cosine) const {
    if (!(std::abs(cosine) <= 1 && std::isfinite(v))) throw std::invalid_argument("spherical DF: invalid projection");
    const auto energy = psi(r), a = factor(r), d = cosine * cosine + (1 - cosine * cosine) / a;
    const auto q = energy - .5L * v * v / d;
    if (q <= 0) return 0;
    return finite(2.L * pi * nonnegative(cumulative(static_cast<double>(q))) / a / std::sqrt(d));
  }

  VelocityProfile projected(double R, double v, VelocityChannel axis = VelocityChannel::line_of_sight,
                            size_t panels = 8) const {
    if (!(R >= 0 && std::isfinite(R) && std::isfinite(v) && panels > 0 && panels <= 2048))
      throw std::invalid_argument("spherical DF: invalid sightline");
    if (R == 0 && h_.central_cusp) throw std::domain_error("spherical DF: divergent central column");
    const auto scale = positive(std::hypot(R, h_.scale));
    const double step = pi / 2 / panels;
    long double area = 0, mass = 0;
    // When R is small a cusped model varies on the depth scale R, not
    // the galaxy scale. Refine just the first panel geometrically.
    auto panel = [&](double left, double right) {
      const double half = .5 * (right - left);
      for (size_t i = 0; i < rule_.x.size(); ++i) {
        const auto t = left + half * (1 + rule_.x[i]), c = std::cos(t);
        const auto z = scale * std::tan(t), r = std::hypot(R, z);
        double cosine;
        switch (axis) {
        case VelocityChannel::line_of_sight:
          cosine = z / r;
          break;
        case VelocityChannel::sky_radial:
          cosine = R / r;
          break;
        case VelocityChannel::sky_tangential:
          cosine = 0;
          break;
        default:
          throw std::invalid_argument("spherical DF: unknown velocity channel");
        }
        const auto w = 2.L * half * rule_.w[i] * scale / c / c;
        area += w * density(r);
        mass += w * marginal(r, v, cosine);
      }
    };
    double lo = 0;
    if (h_.central_cusp) {
      const double ratio = R / scale;
      if (ratio < std::numeric_limits<double>::epsilon())
        throw std::domain_error("spherical DF: unresolved projected cusp");
      for (double cut = ratio; cut < step; cut *= 2) {
        panel(lo, cut);
        lo = cut;
      }
    }
    panel(lo, step);
    for (size_t j = 1; j < panels; ++j)
      panel(step * j, step * (j + 1));
    const auto sigma = positive(finite(area));
    return {sigma, finite(mass / area)};
  }
};
} // namespace astronomy::stellar_dynamics
