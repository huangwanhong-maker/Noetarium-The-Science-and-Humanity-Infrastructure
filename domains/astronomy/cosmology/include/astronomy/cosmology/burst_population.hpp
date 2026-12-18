// Positive host and cosmic scatter at fixed redshift. See dispersion.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/quadrature/gauss.hpp>

namespace astronomy::cosmology::frb {

struct Selection {
  double low = 0, high = std::numeric_limits<double>::infinity(); // after Galactic subtraction
  bool contains(double dm) const { return dm >= low && dm <= high; }
};

struct Partition {
  double log_density;               // untruncated observer-frame density per pc cm^-3
  double cosmic_mean, cosmic_sigma; // conditioned on the observed sum
};

// Independent lognormal columns C and H. Conditional on their log ratio,
// log(C + H) is exactly normal. Only one quadrature dimension remains.
class BurstPopulation {
public:
  BurstPopulation(double z, double cosmic_mean, double cosmic_log_sigma, double rest_host_median, double host_log_sigma) {
    const double a = cosmic_log_sigma, b = host_log_sigma;
    if (!(z >= 0 && std::isfinite(z) && cosmic_mean > 0 && std::isfinite(cosmic_mean) && rest_host_median > 0 &&
          std::isfinite(rest_host_median) && a >= .01 && b >= .01 && a <= 3 && b <= 3))
      throw std::invalid_argument("burst population: expected positive columns and log widths in [0.01,3]");
    const double mc = std::log(cosmic_mean) - .5 * a * a, mh = std::log(rest_host_median) - std::log1p(z);
    const double r = std::hypot(a, b);
    width_ = a * b / r;
    // d E[log S | u]/du is between -a²/r and b²/r. Resolve the narrower
    // conditional peaks even when the input log widths differ substantially.
    constexpr double limit = 36;
    const int panels = static_cast<int>(std::ceil(limit * std::max(a / b, b / a)));
    static const auto rule = calx::quadrature::gauss_legendre(20);
    const double half = limit / panels;
    double norm = 0;
    for (int i = 0; i < panels; ++i) {
      for (std::size_t j = 0; j < rule.x.size(); ++j) {
        const double u = -limit + half * (2 * i + 1 + rule.x[j]);
        const double lc = mc - a * a / r * u, lh = mh + b * b / r * u;
        const double mean = std::max(lc, lh) + std::log1p(std::exp(-std::abs(lh - lc)));
        const double w = half * rule.w[j] * std::exp(-.5 * u * u);
        nodes_.push_back({w, mean, std::exp(lc - mean)});
        norm += w;
      }
    }
    for (auto& n : nodes_)
      n.weight /= norm;
  }

  double probability(Selection window) const {
    if (!(window.low >= 0 && window.high > window.low))
      throw std::invalid_argument("burst population: invalid selection interval");
    const double lo = window.low == 0 ? -std::numeric_limits<double>::infinity() : std::log(window.low);
    const double hi = std::log(window.high);
    double sum = 0;
    for (const auto& n : nodes_) {
      const double x = (lo - n.mean) / (width_ * std::numbers::sqrt2);
      const double y = (hi - n.mean) / (width_ * std::numbers::sqrt2);
      // Take differences in the smaller tail.
      sum += n.weight * .5 * (x >= 0 ? std::erfc(x) - std::erfc(y) : std::erfc(-y) - std::erfc(-x));
    }
    // The omitted Gaussian mass is < 1e-282. Refuse tails in which it could matter.
    if (!(sum >= 1e-265)) throw std::domain_error("burst population: unresolved selection probability");
    return std::min(1., sum);
  }

  Partition partition(double dm) const {
    if (!(dm > 0 && std::isfinite(dm))) throw std::invalid_argument("burst population: invalid extragalactic DM");
    const double logdm = std::log(dm);
    double peak = -std::numeric_limits<double>::infinity();
    const auto exponent = [&](const Node& n) {
      const double t = (logdm - n.mean) / width_;
      return -.5 * t * t;
    };
    for (const auto& n : nodes_)
      peak = std::max(peak, exponent(n));
    // Weighted online variance avoids cancellation for nearly single-component bursts.
    double sum = 0, mean = 0, m2 = 0;
    for (const auto& n : nodes_) {
      const double w = n.weight * std::exp(exponent(n) - peak);
      if (w == 0) continue;
      sum += w;
      const double delta = n.fraction - mean;
      mean += w / sum * delta;
      m2 += w * delta * (n.fraction - mean);
    }
    const double logpdf = peak + std::log(sum) - std::log(width_ * std::sqrt(2 * std::numbers::pi)) - logdm;
    if (!(logpdf + logdm >= -610)) throw std::domain_error("burst population: unresolved density tail");
    return {logpdf, dm * mean, dm * std::sqrt(std::max(0., m2 / sum))};
  }

  // Conditional on a detection at the given z. A prior for intrinsic source
  // redshift needs the untruncated density instead, see dispersion.md.
  double log_likelihood(double dm, Selection window = {}) const {
    if (!std::isfinite(dm)) throw std::invalid_argument("burst population: invalid DM");
    const double p = probability(window);
    if (!window.contains(dm)) return -std::numeric_limits<double>::infinity();
    return partition(dm).log_density - std::log(p);
  }

private:
  struct Node {
    double weight, mean, fraction;
  };
  double width_;
  std::vector<Node> nodes_;
};

} // namespace astronomy::cosmology::frb
