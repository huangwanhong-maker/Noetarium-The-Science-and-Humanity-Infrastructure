// Quadratic limb profiles form a triangle. In coordinates weighted by
// each vertex's total disc flux, the transit signal is exactly affine.
// Projecting out additive baselines preserves that property for any fixed
// covariance. Three light curves suffice for the entire coefficient plane.
#pragma once
#include "likelihood.hpp"

namespace astronomy::transit_inference {

struct LimbOptimum {
  QuadraticLimb limb;
  double q1, q2, chi2;
  std::size_t rank;
};

struct LimbAverage {
  double log_restricted; // integrated over uniform q1,q2
  double log_fraction;   // log ratio to the maximum restricted likelihood
  QuadraticLimb mean;
  Matrix covariance; // of u1,u2 conditional on orbit, dilution and noise
};

class LimbSurface {
  struct Point {
    double b, c;
  };
  static constexpr double tb = 5. / 6, tc = .5;
  Point center_{};
  long double minimum_ = 0, beta_ = 0, gamma_ = 0, bb_ = 0, bc_ = 0, cc_ = 0;
  std::size_t rank_ = 0;
  double baseline_;

  static long double product(const Vector& a, const Vector& b) {
    long double sum = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
      sum += static_cast<long double>(a[i]) * b[i];
    return sum;
  }
  static Point unweight(Point x) {
    const double z = 1 - x.b - x.c + x.b / tb + x.c / tc;
    return {x.b / (tb * z), x.c / (tc * z)};
  }
  // Recenter after finding the optimum to avoid subtracting two large
  // squared norms when the best-fitting residuals are small.
  double difference(Point x) const {
    const long double b = x.b - center_.b, c = x.c - center_.c;
    const auto delta = 2 * (b * beta_ + c * gamma_) + b * b * bb_ + 2 * b * c * bc_ + c * c * cc_;
    return static_cast<double>(std::max(0.L, delta));
  }
  double best_c(double b) const {
    if (cc_ == 0) return 0;
    return std::clamp(static_cast<double>(center_.c - (gamma_ + (b - center_.b) * bc_) / cc_), 0., 1. - b);
  }

  // Split a convex slice about its constrained minimum. A narrow peak can
  // otherwise fall between all nodes of the integration rule.
  template <typename F> static Vector cuts(double high, double optimum, F value) {
    Vector knots{0., optimum, high};
    const double low = value(optimum);
    for (double size : {1., 9., 36., 100.}) {
      auto f = [&](double x) { return value(x) - low - size; };
      if (f(0) > 0) knots.push_back(detail::root(f, 0, optimum));
      if (f(high) > 0) knots.push_back(detail::root(f, optimum, high));
    }
    return knots;
  }

  template <typename F> static void integrate(const calx::quadrature::Rule& rule, Vector knots, F add) {
    std::sort(knots.begin(), knots.end());
    for (std::size_t i = 1; i < knots.size(); ++i) {
      const double h = (knots[i] - knots[i - 1]) / 2;
      if (h == 0) continue;
      for (std::size_t j = 0; j < rule.x.size(); ++j)
        add(std::lerp(knots[i - 1], knots[i], .5 + .5 * rule.x[j]), h * rule.w[j]);
    }
  }

public:
  LimbSurface(const Likelihood& data, Planet planet, std::size_t order = 8) {
    planet.q1 = 0;
    planet.q2 = 0;
    const auto flat = data.signal(planet, order);
    const auto evaluation = data.assess(flat);
    baseline_ = evaluation.restricted + .5 * evaluation.chi2;
    Vector a = data.project(flat);
    planet.q1 = 1;
    auto b = data.project(data.signal(planet, order)); // (u1,u2)=(0,1)
    planet.q2 = 1;
    auto c = data.project(data.signal(planet, order)); // (2,-1)
    Rectangular x(a.size(), 2);
    Vector rhs(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
      b[i] -= a[i];
      c[i] -= a[i];
      x(i, 0) = b[i];
      x(i, 1) = c[i];
      rhs[i] = -a[i];
    }
    bb_ = product(b, b);
    bc_ = product(b, c);
    cc_ = product(c, c);
    const auto qr = calx::linalg::qr(std::move(x), true, 1e-12);
    rank_ = qr.rank;
    minimum_ = product(a, a);
    auto consider = [&](Point candidate) {
      if (candidate.b < 0 || candidate.c < 0 || candidate.c > 1 - candidate.b) return;
      long double score = 0;
      for (std::size_t i = 0; i < a.size(); ++i) {
        const long double r = a[i] + candidate.b * b[i] + candidate.c * c[i];
        score += r * r;
      }
      if (score < minimum_) {
        center_ = candidate;
        minimum_ = score;
      }
    };
    if (rank_ == 2) {
      const auto unconstrained = calx::linalg::least_squares(qr, rhs);
      consider({unconstrained[0], unconstrained[1]});
    }
    auto edge = [&](Point origin, Point end) {
      Vector r(a.size()), d(a.size());
      for (std::size_t i = 0; i < a.size(); ++i) {
        r[i] = a[i] + origin.b * b[i] + origin.c * c[i];
        d[i] = (end.b - origin.b) * b[i] + (end.c - origin.c) * c[i];
      }
      const auto curvature = product(d, d);
      if (curvature == 0) return;
      const double t = std::clamp(static_cast<double>(-product(r, d) / curvature), 0., 1.);
      const double first = std::lerp(origin.b, end.b, t);
      consider({first, std::min(1 - first, std::lerp(origin.c, end.c, t))});
    };
    edge({0, 0}, {1, 0});
    edge({0, 0}, {0, 1});
    edge({1, 0}, {0, 1});
    for (std::size_t i = 0; i < a.size(); ++i)
      a[i] += center_.b * b[i] + center_.c * c[i];
    beta_ = product(a, b);
    gamma_ = product(a, c);
  }

  double chi2(double q1, double q2) const {
    if (!(q1 >= 0 && q1 <= 1 && q2 >= 0 && q2 <= 1))
      throw std::invalid_argument("transit inference: invalid limb coordinates");
    const double s = std::sqrt(q1), b = s * (1 - q2) * tb, c = s * q2 * tc, total = 1 - s + b + c;
    return static_cast<double>(minimum_) + difference({b / total, c / total});
  }

  LimbOptimum optimum() const {
    const auto v = unweight(center_);
    const double s = v.b + v.c;
    return {{2 * v.c, v.b - v.c}, std::min(1., s * s), s ? v.c / s : .5, static_cast<double>(minimum_), rank_};
  }

  LimbAverage average(std::size_t order = 16) const {
    if (order < 2 || order > 128) throw std::invalid_argument("transit inference: limb quadrature order outside 2..128");
    const auto rule = calx::quadrature::gauss_legendre(order);
    long double total = 0, first = 0, second = 0, ff = 0, fs = 0, ss = 0;
    auto knots = cuts(1., center_.b, [&](double b) { return difference({b, best_c(b)}); });
    // Include the changes of active edge along the conditional optimum.
    if (cc_ > 0) {
      const long double intercept = cc_ * center_.c + bc_ * center_.b - gamma_;
      auto insert = [&](long double numerator, long double denominator) {
        if (denominator == 0) return;
        const double b = static_cast<double>(numerator / denominator);
        if (b > 0 && b < 1) knots.push_back(b);
      };
      insert(intercept, bc_);
      insert(intercept - cc_, bc_ - cc_);
    }
    integrate(rule, std::move(knots), [&](double b, double wb) {
      const auto inner = cuts(1 - b, best_c(b), [&](double c) { return difference({b, c}); });
      integrate(rule, inner, [&](double c, double wc) {
        const double z = 1 - b - c + b / tb + c / tc;
        const auto v = unweight({b, c});
        // Uniform q1,q2 means density 2 in the unweighted triangle.
        // Undo the normalized disc-flux weights with the full Jacobian.
        const double w = wb * wc * 2 * std::exp(-.5 * difference({b, c})) / (tb * tc * z * z * z);
        const double u1 = 2 * v.c, u2 = v.b - v.c;
        total += w;
        first += w * u1;
        second += w * u2;
        ff += w * u1 * u1;
        fs += w * u1 * u2;
        ss += w * u2 * u2;
      });
    });
    if (!(total > 0 && std::isfinite(total))) throw std::domain_error("transit inference: unresolved limb integral");
    first /= total;
    second /= total;
    Matrix covariance(2);
    covariance(0, 0) = static_cast<double>(ff / total - first * first);
    covariance(1, 1) = static_cast<double>(ss / total - second * second);
    covariance(0, 1) = covariance(1, 0) = static_cast<double>(fs / total - first * second);
    const double log_fraction = static_cast<double>(std::log(total));
    return {baseline_ - .5 * static_cast<double>(minimum_) + log_fraction,
            log_fraction,
            {static_cast<double>(first), static_cast<double>(second)},
            std::move(covariance)};
  }
};
} // namespace astronomy::transit_inference
