// One complex coordinate of a joint histogram. Real-coordinate tilting
// and continuation in imaginary angle share the same centering and scale.
#pragma once

#include <klimax/criticality/equilibrium.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace klimax::zeros {
using Complex = std::complex<long double>;
using criticality::Histogram;

enum class Axis { field, beta };
struct Probe {
  Axis axis;
  long double fixed; // real beta for complex reduced H, real reduced H for complex beta
};

struct Evaluation {
  Complex value;                  // centered Z divided by its positive real-axis value
  Complex derivative;             // Z' with the same divisor, NOT the derivative of the quotient
  long double second_moment;      // sum p_i x_i^2
  long double radius;             // max |x_i|
  long double effective_fraction; // Kish fraction for the real tilt
  long double largest_weight;     // largest per-observation probability
};

namespace detail {
inline long double finite(long double x) {
  if (!std::isfinite(x)) throw std::overflow_error("zeros: non-finite intermediate");
  return x;
}

// Neumaier sums keep small terms during cancellations near a zero.
struct Sum {
  long double sum{}, correction{};
  void add(long double x) {
    auto next = sum + x;
    correction += std::abs(sum) >= std::abs(x) ? (sum - next) + x : (x - next) + sum;
    sum = next;
  }
  long double total() const { return finite(sum + correction); }
};

inline void phase_guard(long double angle, long double radius) {
  if (!std::isfinite(angle)) throw std::invalid_argument("zeros: non-finite angle");
  if (std::abs(angle) * radius > 1e5L) throw std::range_error("zeros: phase too large, reduce the search range");
}
} // namespace detail

class Transform {
  struct Bin {
    long double x, energy, order, count;
  };
  std::vector<Bin> bins_;
  Probe probe_;
  long double ref_, observations_ = 0, radius_ = 0;

public:
  explicit Transform(const Histogram& h, Probe probe) : probe_(probe), ref_(h.reference_beta) {
    if ((probe.axis != Axis::field && probe.axis != Axis::beta) || !std::isfinite(probe.fixed) ||
        (probe.axis == Axis::field && probe.fixed < 0) || !h.sites || !std::isfinite(ref_) || ref_ < 0 || h.bins.empty())
      throw std::invalid_argument("zeros: invalid histogram or probe");
    auto emin = h.bins[0].energy, emax = emin, mmin = h.bins[0].order, mmax = mmin;
    for (auto b : h.bins) {
      if (!b.count || !std::isfinite(b.energy) || !std::isfinite(b.order))
        throw std::invalid_argument("zeros: invalid energy, order or count");
      observations_ += b.count;
      emin = std::min(emin, b.energy);
      emax = std::max(emax, b.energy);
      mmin = std::min(mmin, b.order);
      mmax = std::max(mmax, b.order);
    }
    auto e0 = std::midpoint<long double>(emin, emax), m0 = std::midpoint<long double>(mmin, mmax);
    bins_.reserve(h.bins.size());
    for (auto b : h.bins) {
      auto e = b.energy - e0, m = b.order - m0;
      auto x = probe.axis == Axis::field ? m : -e;
      bins_.push_back({x, e, m, static_cast<long double>(b.count)});
      radius_ = std::max(radius_, std::abs(x));
    }
    detail::finite(radius_ * radius_);
  }

  struct Support {
    long double x;      // centered M or -E
    long double energy; // centered E
    long double probability;
  };
  struct State {
    std::vector<Support> weights;
    long double radius, second_moment, effective_fraction, largest_weight;
  };

  // Partition tilt on the real axis. Signed real beta is allowed in a
  // temperature probe, for analytic continuation of finite ensembles.
  State tilt(long double real) const {
    if (!std::isfinite(real)) throw std::invalid_argument("zeros: non-finite real coordinate");
    auto db = (probe_.axis == Axis::beta ? real : probe_.fixed) - ref_;
    auto h = probe_.axis == Axis::field ? real : probe_.fixed;
    State s{{}, radius_, 0, 0, 0};
    s.weights.reserve(bins_.size());
    auto max_log = -std::numeric_limits<long double>::infinity();
    for (auto b : bins_) {
      auto log_w = detail::finite(std::fma(-db, b.energy, h * b.order));
      max_log = std::max(max_log, log_w);
      s.weights.push_back({b.x, b.energy, log_w});
    }
    detail::Sum mass, square;
    for (std::size_t i = 0; i < bins_.size(); ++i) {
      auto& p = s.weights[i].probability;
      auto w = std::exp(p - max_log);
      p = bins_[i].count * w;
      mass.add(p);
      square.add(p * w);
    }
    auto normal = mass.total();
    detail::Sum second;
    for (auto& a : s.weights) {
      a.probability /= normal;
      second.add((a.probability * a.x) * a.x);
    }
    s.second_moment = second.total();
    s.effective_fraction = std::min(1.L, (normal / observations_) * (normal / square.total()));
    s.largest_weight = 1 / normal;
    return s;
  }

  Evaluation operator()(Complex z) const {
    auto s = tilt(z.real());
    detail::phase_guard(z.imag(), s.radius);
    detail::Sum cr, ci, dr, di;
    for (auto a : s.weights) {
      auto phase = a.x * z.imag();
      auto c = a.probability * std::cos(phase), v = a.probability * std::sin(phase);
      cr.add(c);
      ci.add(v);
      dr.add(a.x * c);
      di.add(a.x * v);
    }
    return {{cr.total(), ci.total()}, {dr.total(), di.total()}, s.second_moment, s.radius,
            s.effective_fraction,     s.largest_weight};
  }
};
} // namespace klimax::zeros
