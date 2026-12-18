// Contributions to a finite change along a declared simultaneous path
// in log multipliers. See commuting/README.md for the interaction convention.
#pragma once

#include "incidence.hpp"
#include <calx/quadrature/gauss.hpp>

namespace economics::commuting {

// Hold slopes and preference parameters fixed. A subsequent shock must
// be relative to this new benchmark. A closed pair becomes structural.
inline City rebase(const Equilibrium& e) {
  auto b = e.city();
  const auto& o = e.outcome();
  for (std::size_t j = 0; j < b.workplaces(); ++j)
    b.wage[j] *= o.wage_hat[j];
  for (std::size_t g = 0; g < b.groups.size(); ++g)
    b.groups[g].workers = o.groups[g].flow;
  return b;
}

struct PathOptions {
  double tolerance = 1.e-9; // absolute L1 change and absolute discrepancy
  int max_refinements = 5;  // doublings after the first four-point rule
  Options solver{};
};

struct Attribution {
  Direction contributions;     // target units, one contribution per input
  double change = 0;           // direct difference of the two endpoint outcomes
  double discrepancy = 0;      // sum of all contributions minus change
  double refinement = 0;       // L1 change between successive quadratures
  std::size_t evaluations = 0; // interior equilibria
  bool converged = false;
};

namespace detail {
inline std::vector<const Vector*> fields(const Scenario& s) {
  std::vector<const Vector*> parts{&s.productivity_hat, &s.stock_hat, &s.amenity_hat.a};
  for (const auto& m : s.commute_hat)
    parts.push_back(&m.a);
  return parts;
}
inline std::vector<Vector*> fields(Direction& d) {
  std::vector<Vector*> parts{&d.productivity, &d.stock, &d.amenity.a};
  for (auto& m : d.commute)
    parts.push_back(&m.a);
  return parts;
}
} // namespace detail

// Aumann-Shapley path in the logarithms of exogenous multipliers.
// Changed route support requires a separate discrete comparison.
inline Attribution attribute(const City& b, const Scenario& from, const Scenario& to, const Target& t,
                             PathOptions options = {}) {
  detail::require(detail::positive(options.tolerance) && options.max_refinements >= 1,
                  "commuting: positive attribution tolerance and refinement budget required");
  Attribution out{zero_direction(b)};
  const auto initial = value(Equilibrium(b, from, options.solver), t);
  const auto final = value(Equilibrium(b, to, options.solver), t);
  out.change = detail::finite(final - initial);
  Scenario sample = from;
  std::vector<Vector*> current{&sample.productivity_hat, &sample.stock_hat, &sample.amenity_hat.a};
  for (auto& m : sample.commute_hat)
    current.push_back(&m.a);
  const auto begin = detail::fields(from), end = detail::fields(to);
  auto rates = zero_direction(b);
  const auto slopes = detail::fields(rates);
  for (std::size_t k = 0; k < begin.size(); ++k)
    for (std::size_t j = 0; j < begin[k]->size(); ++j) {
      if (k >= 3 && !b.groups[k - 3].workers.a[j]) continue;
      const double x = (*begin[k])[j], y = (*end[k])[j];
      detail::require((x == 0) == (y == 0), "commuting: log attribution requires common support");
      if (x > 0) (*slopes[k])[j] = std::log(y) - std::log(x);
    }
  const auto rule = calx::quadrature::gauss_legendre(4);
  std::size_t panels = 1;
  for (int level = 0;; ++level) {
    auto integral = zero_direction(b);
    const auto sums = detail::fields(integral);
    for (std::size_t p = 0; p < panels; ++p)
      for (std::size_t i = 0; i < rule.x.size(); ++i) {
        const double h = (p + .5 * (1 + rule.x[i])) / panels;
        const double w = .5 * rule.w[i] / panels;
        for (std::size_t k = 0; k < begin.size(); ++k)
          for (std::size_t j = 0; j < begin[k]->size(); ++j)
            if ((*slopes[k])[j])
              (*current[k])[j] = detail::resolved(std::exp(std::log((*begin[k])[j]) + h * (*slopes[k])[j]));
        auto effect = gradient(Equilibrium(b, sample, options.solver), t).shock;
        const auto coeff = detail::fields(effect);
        for (std::size_t k = 0; k < sums.size(); ++k)
          for (std::size_t j = 0; j < sums[k]->size(); ++j)
            (*sums[k])[j] += w * (*coeff[k])[j] * (*slopes[k])[j];
        ++out.evaluations;
      }
    long double sum = 0, error = 0;
    const auto previous = detail::fields(out.contributions);
    for (std::size_t k = 0; k < sums.size(); ++k)
      for (std::size_t j = 0; j < sums[k]->size(); ++j) {
        sum += (*sums[k])[j];
        error += std::abs((*sums[k])[j] - (*previous[k])[j]);
      }
    out.discrepancy = detail::finite(double(sum - out.change));
    out.refinement = detail::finite(double(error));
    out.contributions = std::move(integral);
    out.converged = level > 0 && std::max(std::abs(out.discrepancy), out.refinement) <= options.tolerance;
    if (out.converged || level == options.max_refinements) break;
    if (panels > std::numeric_limits<std::size_t>::max() / 16)
      throw std::length_error("commuting: attribution grid overflow");
    panels *= 2;
  }
  return out;
}
} // namespace economics::commuting
