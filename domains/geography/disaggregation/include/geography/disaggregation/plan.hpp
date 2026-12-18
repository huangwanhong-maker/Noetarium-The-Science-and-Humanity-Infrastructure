// Change of support for counts. A sparse source-target ledger can include
// both known source totals and sources that need unconditional forecasts.
#pragma once

#include "counts.hpp"
#include <calx/linalg/dense.hpp>
#include <calx/random/stream.hpp>

#include <tuple>

namespace geography::disaggregation {

struct Source {
  Vector exposure;
  std::optional<Count> control{}; // absent means the source total is unknown
};

struct Part {
  std::size_t source, target;
  Vector exposure;
};

struct Map {
  Vector mean, process, parameters;
  double variance(std::size_t t) const { return process.at(t) + parameters.at(t); }
};

struct Joint {
  Vector mean;
  calx::linalg::Matrix process, parameters;
  double covariance(std::size_t i, std::size_t j) const {
    if (i >= mean.size() || j >= mean.size()) throw std::out_of_range("disaggregation: contrast index");
    return process(i, j) + parameters(i, j);
  }
};

struct Allocation {
  std::vector<Count> source, target, intersection; // intersection follows Plan::parts()
};

struct Bands {
  std::vector<Count> low, high; // marginal posterior predictive order statistics
};

namespace detail {
// Logs prevent simultaneous underflow for small positive concentrations.
inline long double log_gamma_draw(calx::random::Stream& rng, double shape) {
  if (!positive(shape)) throw std::overflow_error("disaggregation: unrepresentable gamma shape");
  if (shape >= 1) return std::log(rng.gamma(shape));
  return std::log(rng.gamma(shape + 1)) + std::log(static_cast<long double>(rng.uniform())) / shape;
}

inline Count draw_total(calx::random::Stream& rng, double mu, double precision) {
  const auto rate = std::exp(log_gamma_draw(rng, mu * precision) - std::log(precision));
  if (!(rate >= 0 && rate <= max_exact)) throw std::overflow_error("disaggregation: unrepresentable Poisson rate");
  return rng.poisson(static_cast<double>(rate));
}

struct Row {
  std::size_t first, last;
  double mean;       // E[Y]
  double variance;   // Var[Y]
  double allocation; // E[Y(Y+A)/(1+A)] with A the concentration
  double concentration;
};

inline void check_result(std::span<const double> values) {
  for (double x : values)
    if (!std::isfinite(x)) throw std::overflow_error("disaggregation: predictive moments overflow");
}

// Multivariate Welford update for uncertainty in the conditional mean.
inline void update(Joint& result, const Vector& value, double w, double previous) {
  const double fraction = w / (previous + w);
  Vector delta(value.size());
  for (std::size_t i = 0; i < value.size(); ++i) {
    delta[i] = value[i] - result.mean[i];
    result.mean[i] += delta[i] * fraction;
  }
  for (std::size_t i = 0; i < value.size(); ++i)
    for (std::size_t j = 0; j < value.size(); ++j)
      result.parameters(i, j) += fraction * previous * delta[i] * delta[j];
}
} // namespace detail

class Plan {
  std::size_t targets_, dim_;
  std::vector<Source> sources_;
  std::vector<Part> parts_;
  std::vector<std::size_t> offset_;

  void validate(const Ensemble& e) const {
    if (e.dimension() != dim_) throw std::invalid_argument("disaggregation: ensemble and plan dimension mismatch");
  }

  template <class Visit> void rows(const Parameters& state, Visit visit) const {
    Vector probability(parts_.size());
    for (std::size_t s = 0; s < sources_.size(); ++s) {
      const auto first = offset_[s], last = offset_[s + 1];
      long double total = 0;
      for (std::size_t k = first; k < last; ++k) {
        const double mu = detail::mean(parts_[k].exposure, state);
        if (mu == 0 && std::any_of(parts_[k].exposure.begin(), parts_[k].exposure.end(), detail::positive))
          throw std::overflow_error("disaggregation: intensity underflow");
        probability[k] = mu;
        total += mu;
      }
      const double mu = static_cast<double>(total);
      const auto control = sources_[s].control;
      if (mu == 0 || (control && *control == 0)) continue;
      const double a = mu * state.allocation_precision();
      if (!detail::positive(a)) throw std::overflow_error("disaggregation: invalid concentration");
      for (std::size_t k = first; k < last; ++k)
        probability[k] /= mu;
      const double mean = control ? static_cast<double>(*control) : mu;
      const double variance = control ? 0 : mu * (1 + 1 / state.precision);
      // Average the conditional Dirichlet-multinomial covariance over
      // the source count when that count is also unknown.
      const double factor = control ? mean * ((mean + a) / (1 + a)) : mean * (1 + (mu + 1 / state.precision) / (1 + a));
      if (!std::isfinite(variance + factor)) throw std::overflow_error("disaggregation: unrepresentable variance");
      visit(s, detail::Row{first, last, mean, variance, factor, a}, probability);
    }
  }

public:
  Plan(std::vector<Source> sources, std::size_t targets, std::vector<Part> pieces)
      : targets_(targets), dim_(sources.empty() ? 0 : sources.front().exposure.size()), sources_(std::move(sources)) {
    if (!dim_ || !targets_ || pieces.empty()) throw std::invalid_argument("disaggregation: empty plan");
    for (const auto& s : sources_) {
      const bool supported = detail::check(s.exposure, dim_);
      if (s.control) {
        detail::check_count(*s.control);
        if (*s.control && !supported) throw std::invalid_argument("disaggregation: positive control on zero support");
      }
    }
    std::sort(pieces.begin(), pieces.end(),
              [](const Part& a, const Part& b) { return std::tie(a.source, a.target) < std::tie(b.source, b.target); });
    std::vector<bool> seen(targets_);
    for (auto& p : pieces) {
      if (p.source >= sources_.size() || p.target >= targets_)
        throw std::invalid_argument("disaggregation: bad spatial index");
      seen[p.target] = true;
      detail::check(p.exposure, dim_);
      // Pool repeated fragments before computing any target variance.
      if (!parts_.empty() && parts_.back().source == p.source && parts_.back().target == p.target) {
        for (std::size_t j = 0; j < dim_; ++j)
          parts_.back().exposure[j] += p.exposure[j];
      } else
        parts_.push_back(std::move(p));
    }
    if (std::find(seen.begin(), seen.end(), false) != seen.end())
      throw std::invalid_argument("disaggregation: target omitted from ledger");
    std::size_t k = 0;
    offset_.push_back(k);
    for (std::size_t i = 0; i < sources_.size(); ++i) {
      std::vector<long double> totals(dim_);
      while (k < parts_.size() && parts_[k].source == i) {
        for (std::size_t j = 0; j < dim_; ++j)
          totals[j] += parts_[k].exposure[j];
        ++k;
      }
      if (offset_.back() == k) throw std::invalid_argument("disaggregation: source omitted from ledger");
      detail::closure(sources_[i].exposure, totals);
      offset_.push_back(k);
    }
  }

  const std::vector<Part>& parts() const { return parts_; }
  std::size_t targets() const { return targets_; }
  std::size_t sources() const { return sources_.size(); }

  // O(number of targets + intersections) working memory even for large maps.
  Map predict(const Ensemble& e) const {
    validate(e);
    Map out{Vector(targets_), Vector(targets_), Vector(targets_)};
    Vector value(targets_);
    double previous = 0;
    for (const auto& d : e.draws()) {
      if (!d.weight) continue;
      std::fill(value.begin(), value.end(), 0.);
      rows(d.parameters, [&](std::size_t, detail::Row r, const Vector& p) {
        for (std::size_t k = r.first; k < r.last; ++k) {
          const auto t = parts_[k].target;
          value[t] += r.mean * p[k];
          out.process[t] += d.weight * (r.allocation * p[k] * (1 - p[k]) + r.variance * p[k] * p[k]);
        }
      });
      const double fraction = d.weight / (previous + d.weight);
      for (std::size_t t = 0; t < targets_; ++t) {
        const double delta = value[t] - out.mean[t];
        out.mean[t] += fraction * delta;
        out.parameters[t] += fraction * previous * delta * delta;
      }
      previous += d.weight;
    }
    detail::check_result(out.mean);
    detail::check_result(out.process);
    detail::check_result(out.parameters);
    return out;
  }

  // Covariance for arbitrary linear combinations of targets, e.g.
  // overlapping planning regions, a difference or a density per area.
  Joint project(const Ensemble& e, std::span<const Vector> weights) const {
    validate(e);
    const auto n = weights.size();
    if (!n) throw std::invalid_argument("disaggregation: empty projection");
    for (const auto& w : weights) {
      if (w.size() != targets_) throw std::invalid_argument("disaggregation: wrong projection dimension");
      for (auto v : w)
        if (!std::isfinite(v)) throw std::invalid_argument("disaggregation: invalid projection coefficient");
    }
    Joint out{Vector(n), calx::linalg::Matrix(n), calx::linalg::Matrix(n)};
    Vector value(n), average(n);
    double previous = 0;
    for (const auto& d : e.draws()) {
      if (!d.weight) continue;
      std::fill(value.begin(), value.end(), 0.);
      rows(d.parameters, [&](std::size_t, detail::Row r, const Vector& p) {
        for (std::size_t i = 0; i < n; ++i) {
          average[i] = 0;
          for (std::size_t k = r.first; k < r.last; ++k)
            average[i] += p[k] * weights[i][parts_[k].target];
          value[i] += r.mean * average[i];
        }
        for (std::size_t i = 0; i < n; ++i)
          for (std::size_t j = 0; j <= i; ++j) {
            double cov = 0;
            for (std::size_t k = r.first; k < r.last; ++k) {
              const auto t = parts_[k].target;
              cov += p[k] * (weights[i][t] - average[i]) * (weights[j][t] - average[j]);
            }
            out.process(i, j) += d.weight * (r.allocation * cov + r.variance * average[i] * average[j]);
            if (i != j) out.process(j, i) = out.process(i, j);
          }
      });
      detail::update(out, value, d.weight, previous);
      previous += d.weight;
    }
    detail::check_result(out.mean);
    detail::check_result(out.process.a);
    detail::check_result(out.parameters.a);
    return out;
  }

  // Sample one parameter state for the whole map. Within each source,
  // draw its total if absent, then the Dirichlet proportions and counts.
  Allocation draw(const Ensemble& e, calx::random::Stream& rng) const {
    validate(e);
    const auto& state = e.quantile(rng.uniform());
    Allocation out{std::vector<Count>(sources_.size()), std::vector<Count>(targets_), std::vector<Count>(parts_.size())};
    std::vector<long double> mass, suffix;
    rows(state, [&](std::size_t s, detail::Row r, const Vector& p) {
      const auto control = sources_[s].control;
      Count remaining = control ? *control : detail::draw_total(rng, r.mean, state.precision);
      detail::check_count(remaining);
      out.source[s] = remaining;
      if (remaining == 0) return;
      const auto n = r.last - r.first;
      long double peak = -std::numeric_limits<long double>::infinity();
      mass.assign(n, peak);
      for (std::size_t i = 0; i < n; ++i) {
        const double q = p[r.first + i];
        if (q == 0) continue;
        mass[i] = detail::log_gamma_draw(rng, r.concentration * q);
        peak = std::max(peak, mass[i]);
      }
      if (!std::isfinite(peak)) throw std::overflow_error("disaggregation: degenerate proportion draw");
      suffix.assign(n + 1, 0.L);
      for (std::size_t i = n; i-- > 0;) {
        mass[i] = std::exp(mass[i] - peak);
        suffix[i] = mass[i] + suffix[i + 1];
      }
      for (std::size_t i = 0; i < n && remaining > 0; ++i) {
        if (mass[i] == 0) continue;
        const auto k = r.first + i;
        const auto count = rng.binomial(remaining, static_cast<double>(mass[i] / suffix[i]));
        out.intersection[k] = count;
        detail::add(out.target[parts_[k].target], count);
        remaining -= count;
      }
      if (remaining) throw std::logic_error("disaggregation: incomplete multinomial allocation");
    });
    return out;
  }

  Bands intervals(const Ensemble& e, std::uint32_t repetitions, std::uint64_t seed, double coverage = .90,
                  std::size_t max_cells = 16000000) const {
    validate(e);
    if (!repetitions || !(coverage > 0 && coverage < 1))
      throw std::invalid_argument("disaggregation: invalid predictive interval");
    if (targets_ > max_cells / repetitions) throw std::length_error("disaggregation: interval sample budget exceeded");
    std::vector<std::vector<Count>> draws(targets_, std::vector<Count>(repetitions));
    for (std::uint32_t i = 0; i < repetitions; ++i) {
      calx::random::Stream rng(seed, 0, 3, i);
      const auto allocation = draw(e, rng);
      for (std::size_t t = 0; t < targets_; ++t)
        draws[t][i] = allocation.target[t];
    }
    Bands out;
    const auto k = static_cast<std::size_t>(std::floor((1 - coverage) * .5 * (repetitions - 1)));
    for (auto& v : draws) {
      std::sort(v.begin(), v.end());
      out.low.push_back(v[k]);
      out.high.push_back(v[v.size() - 1 - k]);
    }
    return out;
  }
};

} // namespace geography::disaggregation
