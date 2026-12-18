// Conditional Hawkes likelihood on one completely observed time window.
// The mass is unrestricted above one. See triggering/README.md.
#pragma once

#include "record.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace klimax::triggering {

struct Model {
  double mass = 0;
  Values rates;
};

struct Profile {
  Model model;
  double log_likelihood = 0;
  double gain = 0; // relative to fitted Poisson model with identical forcing
  double score = 0;
  double information = 0; // local profile curvature on current active face
};

struct Band {
  double lower;
  std::optional<double> upper; // absent for completely unobserved feedback
};

struct Diagnostics {
  Values intensity, trigger_probability, integrated_gaps;
  double terminal = 0; // right-censored final gap
  double compensator = 0, log_likelihood = 0;
  // Descriptive Kolmogorov distance of the completed rescaled gaps.
  std::optional<double> exponential_distance() const {
    if (integrated_gaps.empty()) return std::nullopt;
    auto gaps = integrated_gaps;
    std::sort(gaps.begin(), gaps.end());
    const auto n = static_cast<double>(gaps.size());
    double d = 0;
    for (std::size_t i = 0; i < gaps.size(); ++i) {
      const auto u = -std::expm1(-gaps[i]);
      d = std::max({d, (i + 1) / n - u, u - i / n});
    }
    return d;
  }
};

class Likelihood {
  using Real = long double;
  struct Group {
    std::vector<Real> z; // A_g H_i / f(t_i) for this group
  };
  struct Event {
    std::size_t group;
    double forcing;
    Real trigger, area;
  };
  Catalogue data_;
  std::vector<Event> events_;
  std::vector<Group> groups_;
  Real exposure_ = 0, terminal_ = 0, poisson_ = 0;

  // For fixed mass n and group g, maximize over s=mu_g A_g >= 0.
  // The decreasing score sum_i 1/(s+n z_i) - 1 has any positive
  // root in (0,number_of_events]. A zero group rate can be optimal.
  static Real level(const Group& g, Real n) {
    const Real count = g.z.size();
    if (!count || n == 0) return count;
    Real at_zero = 0;
    for (Real z : g.z) {
      if (z == 0) {
        at_zero = 2;
        break;
      }
      at_zero += 1 / (n * z);
      if (at_zero > 1) break;
    }
    if (at_zero <= 1) return 0;
    Real low = 0, high = count, s = count;
    for (unsigned iter = 0; iter < 100; iter++) {
      Real a = 0, h = 0;
      for (Real z : g.z) {
        const Real inverse = 1 / (s + n * z);
        a += inverse;
        h += inverse * inverse;
      }
      a -= 1;
      if (std::abs(a) <= 2.e-14L) return s;
      if (a > 0)
        low = s;
      else
        high = s;
      const Real next = h > 0 ? s + a / h : 0;
      s = (low < next && next < high) ? next : std::midpoint(low, high);
      if (high - low <= 2.e-14L * std::max(1.L, high)) return s;
    }
    throw std::runtime_error("triggering: background profile failed to converge");
  }

public:
  // The state of each exponential is its remaining mass, immediately
  // after the preceding event. Integrate it before adding the next jump.
  Likelihood(Catalogue data, const Kernel& kernel) : data_(std::move(data)), groups_(data_.window().areas().size()) {
    const auto& w = data_.window();
    const auto& modes = kernel.modes();
    std::vector<Real> state(modes.size());
    for (double t : data_.past())
      for (std::size_t j = 0; j < modes.size(); ++j)
        state[j] += modes[j].weight * std::exp(-(w.start() - t) / modes[j].scale);
    double previous = w.start();
    auto advance = [&](double t, bool jump) {
      Real h = 0, area = 0;
      for (std::size_t j = 0; j < modes.size(); ++j) {
        const auto dt = (t - previous) / modes[j].scale;
        area += state[j] * (-std::expm1(-dt));
        state[j] *= std::exp(-dt);
        h += state[j] / modes[j].scale;
        if (jump) state[j] += modes[j].weight;
      }
      previous = t;
      exposure_ += area;
      return std::pair{h, area};
    };
    for (double t : data_.times()) {
      const auto [h, area] = advance(t, true);
      const auto& block = w.segments()[w.segment(t)];
      const auto g = block.group;
      const auto f = block.shape.value(t);
      const Real A = w.areas()[g];
      const Real z = A * h / f;
      if (!std::isfinite(z)) throw std::overflow_error("triggering: rescale time or forcing");
      groups_[g].z.push_back(z);
      events_.push_back({g, f, h, area});
      poisson_ += std::log(f) - std::log(A);
    }
    terminal_ = advance(w.stop(), false).second;
    for (const auto& g : groups_)
      if (!g.z.empty()) {
        const Real count = g.z.size();
        poisson_ += count * (std::log(count) - 1);
      }
    detail::finite(poisson_);
    detail::finite(exposure_);
  }

  const Catalogue& data() const { return data_; }
  double exposure() const { return detail::finite(exposure_); }
  double poisson_log_likelihood() const { return detail::finite(poisson_); }

  Profile profile(double mass) const {
    detail::nonnegative(mass);
    Profile result;
    result.model.mass = mass;
    Real gain = -mass * exposure_, score = -exposure_, information = 0;
    for (std::size_t j = 0; j < groups_.size(); ++j) {
      const auto& g = groups_[j];
      const Real count = g.z.size();
      const auto s = level(g, mass);
      result.model.rates.push_back(s ? detail::positive(s / data_.window().areas()[j]) : 0);
      if (!count) continue;
      gain += count - s;
      // Curvature with a free amplitude is a weighted sum of squared
      // deviations of z. At an active zero bound omit the projection.
      Real weights = 0, mean = 0;
      for (Real z : g.z) {
        const auto v = s + mass * z;
        const auto a = 1 / v, b = z / v;
        gain += std::log(v / count);
        score += b;
        if (!s)
          information += b * b;
        else {
          const auto weight = a * a;
          const auto next = weights + weight;
          if (next > 0) {
            const auto diff = z - mean;
            information += weight * (weights / next) * diff * diff;
            mean += weight / next * diff;
          }
          weights = next;
        }
      }
    }
    result.log_likelihood = detail::finite(poisson_ + gain);
    result.gain = detail::finite(gain);
    result.score = detail::finite(score);
    result.information = detail::finite(information);
    return result;
  }

  // By homogeneity a finite-window MLE satisfies n B + sum s_g = N.
  // The profile is concave. Safeguarded Newton keeps the zero boundary
  // and allows a solution anywhere up to N/B, including n >= 1.
  Profile fit() const {
    auto at_zero = profile(0);
    if (!exposure_ || at_zero.score <= 0) return at_zero;
    double lower = 0, upper = detail::positive(events_.size() / exposure_);
    double x = upper / 2;
    for (unsigned i = 0; i < 100; ++i) {
      auto p = profile(x);
      if (std::abs(p.score) <= 2.e-12L * exposure_) return p;
      if (p.score > 0)
        lower = x;
      else
        upper = x;
      const double proposal = p.information > 0 ? x + p.score / p.information : 0;
      x = (lower < proposal && proposal < upper) ? proposal : std::midpoint(lower, upper);
      if (x == lower || x == upper || upper - lower <= 2e-13 * upper) return profile(x);
    }
    throw std::runtime_error("triggering: branching profile failed to converge");
  }

  // Connected likelihood support at a fixed kernel. The caller supplies
  // the tolerance in twice-log-likelihood units, not a confidence level.
  Band support(double twice_drop) const {
    detail::nonnegative(twice_drop);
    const auto optimum = fit();
    if (!exposure_) return {0, std::nullopt};
    const double target = optimum.gain - 0.5 * twice_drop;
    const double best = optimum.model.mass;
    auto bisect = [&](double in, double out) {
      for (unsigned k = 0; k < 100; ++k) {
        const double mid = std::midpoint(in, out);
        if (mid == in || mid == out) break;
        if (profile(mid).gain >= target)
          in = mid;
        else
          out = mid;
      }
      return in;
    };
    const double lower = target <= 0 ? 0 : bisect(best, 0);
    double hi = detail::positive((events_.size() + 1.L) / exposure_);
    while (profile(hi).gain >= target)
      hi = detail::positive(2.L * hi);
    return {lower, bisect(best, hi)};
  }

  // Evaluate a fixed model, e.g. on a subsequent window with the training
  // events supplied as history. No amplitude is re-estimated here.
  Diagnostics evaluate(const Model& model) const {
    detail::nonnegative(model.mass);
    const auto& w = data_.window();
    w.check(model.rates);
    Diagnostics result;
    Real log_sum = 0, compensator = 0;
    double previous = w.start();
    for (std::size_t i = 0; i < events_.size(); ++i) {
      const auto& e = events_[i];
      const auto t = data_.times()[i];
      const auto endogenous = model.mass * e.trigger;
      const auto rate = static_cast<Real>(model.rates[e.group]) * e.forcing + endogenous;
      const auto delta = w.integral(model.rates, previous, t) + model.mass * e.area;
      result.intensity.push_back(detail::positive(rate));
      result.trigger_probability.push_back(detail::finite(endogenous / rate));
      result.integrated_gaps.push_back(detail::finite(delta));
      compensator += delta;
      log_sum += std::log(rate);
      previous = t;
    }
    result.terminal = detail::finite(w.integral(model.rates, previous, w.stop()) + model.mass * terminal_);
    compensator += result.terminal;
    result.compensator = detail::finite(compensator);
    result.log_likelihood = detail::finite(log_sum - compensator);
    return result;
  }
};

} // namespace klimax::triggering
