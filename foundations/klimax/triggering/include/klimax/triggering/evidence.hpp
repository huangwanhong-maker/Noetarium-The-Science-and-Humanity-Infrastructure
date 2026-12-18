// Time-uniform evidence against a specified family of forced Poisson
// models, and terminal confidence sets from a held-out likelihood.
// All numerator models and weights must be fixed before this record.
#pragma once

#include "likelihood.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace klimax::triggering {

struct Alternative {
  Kernel kernel;
  Model model;
  double weight = 1;
};

struct Look {
  double time;
  double log_predictive; // mixture log likelihood through this time
  double log_poisson;    // maximized null log likelihood on this prefix
  double log_e() const { return detail::finite(static_cast<long double>(log_predictive) - log_poisson); }
};

struct Component {
  std::size_t kernel;
  Band interval;
};

class Evidence {
  Catalogue data_;
  std::vector<Look> path_;
  static double threshold(double alpha) {
    if (!(0 < alpha && alpha < 1)) throw std::invalid_argument("triggering: probability must be in (0,1)");
    return -std::log(alpha);
  }

public:
  // Discrete looks immediately after each event and once at the stop.
  // The numerator is a mixture of *path likelihoods*. Averaging the
  // instantaneous intensities with constant weights would be different.
  Evidence(Catalogue data, std::span<const Alternative> fixed) : data_(std::move(data)) {
    if (fixed.empty()) throw std::invalid_argument("triggering: missing fixed models");
    const auto& w = data_.window();
    const auto& times = data_.times();
    const auto m = times.size();
    std::vector<long double> exposure(w.areas().size());
    std::vector<std::size_t> counts(w.areas().size());
    long double log_forcing = 0, profile = 0;
    double previous = w.start();
    std::size_t segment = 0;
    const auto term = [&](std::size_t g) -> long double {
      const long double n = counts[g];
      if (!n) return 0;
      if (!(exposure[g] > 0)) throw std::domain_error("triggering: event at start of an unexposed group");
      return n * (std::log(n / exposure[g]) - 1);
    };
    for (std::size_t i = 0; i <= m; ++i) {
      const auto t = i < m ? times[i] : w.stop();
      while (previous < t) {
        const auto& b = w.segments()[segment];
        const auto end = std::min(t, b.until);
        profile -= term(b.group);
        exposure[b.group] += b.shape.integral(previous, end);
        profile += term(b.group);
        previous = end;
        if (previous == b.until) ++segment;
      }
      if (i < m) {
        const auto& b = w.segments()[segment];
        log_forcing += std::log(b.shape.value(t));
        profile -= term(b.group);
        ++counts[b.group];
        profile += term(b.group);
      }
      path_.push_back({t, 0, detail::finite(profile + log_forcing)});
    }

    long double sum = 0;
    for (const auto& a : fixed) {
      if (!(a.weight > 0 && std::isfinite(a.weight))) throw std::invalid_argument("triggering: invalid mixture weight");
      for (double r : a.model.rates)
        if (!(r > 0)) throw std::invalid_argument("triggering: numerator requires positive background support");
      sum += a.weight;
    }
    for (std::size_t j = 0; j < fixed.size(); ++j) {
      const auto& a = fixed[j];
      const auto eval = Likelihood(data_, a.kernel).evaluate(a.model);
      long double log_path = std::log(a.weight) - std::log(sum);
      for (std::size_t i = 0; i <= m; ++i) {
        log_path +=
            i < m ? std::log(static_cast<long double>(eval.intensity[i])) - eval.integrated_gaps[i] : -eval.terminal;
        auto& mixture = path_[i].log_predictive;
        if (!j)
          mixture = detail::finite(log_path);
        else {
          const long double previous_log = mixture;
          mixture =
              detail::finite(std::max(log_path, previous_log) + std::log1p(std::exp(-std::abs(log_path - previous_log))));
        }
      }
    }
  }

  const std::vector<Look>& path() const { return path_; }
  const Look& terminal() const { return path_.back(); }
  std::optional<double> first_crossing(double alpha) const {
    const auto cutoff = threshold(alpha);
    for (const auto& p : path_)
      if (p.log_e() >= cutoff) return p.time;
    return std::nullopt;
  }

  // The confidence set is the union of returned intervals. Keep the
  // kernel labels and any gaps. A fixed conditional predictive density
  // Q yields coverage by excluding n only when Q/sup_{kernel,mu} L >= 1/alpha.
  std::vector<Component> confidence(std::span<const Kernel> candidates, double alpha) const {
    if (candidates.empty()) throw std::invalid_argument("triggering: empty kernel menu");
    const double cutoff = terminal().log_predictive - threshold(alpha);
    std::vector<Component> result;
    for (std::size_t i = 0; i < candidates.size(); i++) {
      const Likelihood l(data_, candidates[i]);
      const double drop = l.fit().log_likelihood - cutoff;
      if (drop >= 0) result.push_back({i, l.support(detail::finite(2.L * drop))});
    }
    return result;
  }
};

} // namespace klimax::triggering
