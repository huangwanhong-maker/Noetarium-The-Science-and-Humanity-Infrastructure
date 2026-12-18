// Finite ensembles with probability proportional to exp(-beta E).
// Energy and the scalar order parameter are extensive. Counts describe
// observations at reference_beta or a density of states at beta = 0.
// Single-histogram reweighting follows Ferrenberg & Swendsen (1988).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace klimax::criticality {

struct Bin {
  double energy;
  double order;
  std::uint64_t count = 1;
};
struct Histogram {
  std::size_t sites;
  double reference_beta;
  std::vector<Bin> bins;
};

namespace detail {
inline double checked(long double x) {
  constexpr auto limit = std::numeric_limits<double>::max();
  if (!(x >= -limit && x <= limit)) throw std::overflow_error("criticality: unrepresentable statistic");
  return static_cast<double>(x);
}

inline long double validate(const Histogram& h) {
  if (!h.sites || h.bins.empty() || !std::isfinite(h.reference_beta) || h.reference_beta < 0)
    throw std::invalid_argument("criticality: require sites, observations and a nonnegative finite reference beta");
  long double n = 0;
  for (const auto& b : h.bins) {
    if (!std::isfinite(b.energy) || !std::isfinite(b.order) || !b.count)
      throw std::invalid_argument("criticality: invalid joint histogram bin");
    n += b.count;
  }
  return n;
}

// Subtract the extremal energy before multiplying. The largest weight
// per original observation is exactly one even far from the reference.
struct Weights {
  long double anchor, total, square, n;
  std::vector<long double> mass;
};
inline Weights weights(const Histogram& h, double beta) {
  Weights w{};
  w.n = validate(h);
  if (!std::isfinite(beta) || beta < 0) throw std::invalid_argument("criticality: require nonnegative finite beta");
  const long double delta = static_cast<long double>(beta) - h.reference_beta;
  const auto [low, high] =
      std::minmax_element(h.bins.begin(), h.bins.end(), [](const Bin& x, const Bin& y) { return x.energy < y.energy; });
  w.anchor = delta >= 0 ? low->energy : high->energy;
  w.mass.reserve(h.bins.size());
  for (const auto& b : h.bins) {
    const long double v = delta == 0 ? 1 : std::exp(-delta * (b.energy - w.anchor));
    w.mass.push_back(v * b.count);
    w.total += w.mass.back();
    w.square += w.mass.back() * v;
  }
  for (auto& p : w.mass)
    p /= w.total;
  return w;
}
} // namespace detail

struct Thermal {
  double beta;
  double energy_density;
  double order_density;
  double absolute_density;
  double heat_capacity;               // per site, k_B = 1
  double susceptibility;              // beta Var(M) / N
  double absolute_susceptibility;     // beta Var(|M|) / N
  std::optional<double> binder;       // 1 - <M^4> / (3 <M^2>^2)
  std::optional<double> binder_slope; // d U / d beta
  double log_mean_weight;             // log Z(beta) - log Z(reference_beta) for exact density
  double effective_fraction;          // Kish effective count divided by original count
  double largest_weight;              // largest normalized weight of one original observation
};

inline Thermal reweight(const Histogram& h, double beta) {
  const auto w = detail::weights(h, beta);
  const long double n = h.sites;
  long double scale = 0;
  for (const auto& b : h.bins)
    scale = std::max(scale, std::abs(static_cast<long double>(b.order)));
  if (scale == 0) scale = 1;
  long double e = 0, m = 0, a = 0, m2 = 0, m4 = 0;
  for (std::size_t i = 0; i < h.bins.size(); ++i) {
    const long double x = h.bins[i].order / scale, p = w.mass[i];
    e += p * (h.bins[i].energy - w.anchor);
    m += p * x;
    a += p * std::abs(x);
    m2 += p * x * x;
    m4 += p * x * x * x * x;
  }
  long double ve = 0, vm = 0, va = 0, c2 = 0, c4 = 0;
  for (std::size_t i = 0; i < h.bins.size(); ++i) {
    const long double x = h.bins[i].order / scale, p = w.mass[i];
    const long double de = (h.bins[i].energy - w.anchor) - e;
    ve += p * de * de;
    vm += p * (x - m) * (x - m);
    va += p * (std::abs(x) - a) * (std::abs(x) - a);
    c2 += p * de * (x * x - m2);
    c4 += p * de * (x * x * x * x - m4);
  }
  using detail::checked;
  Thermal t{beta,
            checked((w.anchor + e) / n),
            checked(m * scale / n),
            checked(a * scale / n),
            checked(ve * beta * beta / n),
            checked(vm * beta * scale * scale / n),
            checked(va * beta * scale * scale / n),
            {},
            {},
            checked(std::log(w.total / w.n) - (static_cast<long double>(beta) - h.reference_beta) * w.anchor),
            std::min(1.0, checked((w.total / w.square) * (w.total / w.n))),
            checked(1 / w.total)};
  if (m2 > 0) {
    const auto ratio = m4 / m2 / m2;
    t.binder = checked(1 - ratio / 3);
    // d<A>/d beta = -cov(A,E), for beta-independent A.
    t.binder_slope = checked((c4 / m2 / m2 - 2 * ratio * c2 / m2) / 3);
  }
  return t;
}

struct Bracket {
  double low, high;
  double size_ratio;           // L_large / L_small, not the volume ratio
  double minimum_fraction = 0; // minimum Kish fraction at the estimated crossing
};

struct Crossing {
  Thermal small, large;
  double slope_difference;             // d(U_large - U_small)/d beta
  std::optional<double> inverse_nu;    // log slope ratio / log size ratio
  std::optional<double> gamma_over_nu; // from signed response, same geometry
  std::optional<double> beta_over_nu;  // order exponent from <|M|>/N
};

// One isolated sign-changing intersection in the supplied bracket. The
// caller should first inspect the curves for multiple roots and plateaus.
inline Crossing crossing(const Histogram& small, const Histogram& large, Bracket b) {
  if (!(b.low >= 0 && b.high > b.low && std::isfinite(b.high) && b.size_ratio > 1 && std::isfinite(b.size_ratio) &&
        b.minimum_fraction >= 0 && b.minimum_fraction <= 1 && large.sites > small.sites))
    throw std::invalid_argument("criticality: invalid crossing bracket, size pair or overlap threshold");
  auto at = [&](double beta) {
    Crossing c{reweight(small, beta), reweight(large, beta), 0, {}, {}, {}};
    if (!c.small.binder || !c.large.binder) throw std::domain_error("criticality: zero second moment in crossing search");
    return c;
  };
  auto gap = [](const Crossing& c) { return *c.large.binder - *c.small.binder; };
  auto left = at(b.low), right = at(b.high);
  if ((gap(left) == 0 && gap(right) == 0) ||
      (gap(left) != 0 && gap(right) != 0 && std::signbit(gap(left)) == std::signbit(gap(right))))
    throw std::domain_error("criticality: require a unique sign change in the crossing bracket");
  while (gap(left) != 0 && gap(right) != 0) {
    double mid = std::midpoint(left.small.beta, right.small.beta);
    if (mid == left.small.beta || mid == right.small.beta) break;
    auto next = at(mid);
    if (std::signbit(gap(next)) == std::signbit(gap(left)))
      left = next;
    else
      right = next;
  }
  auto c = std::abs(gap(left)) < std::abs(gap(right)) ? left : right;
  if (std::min(c.small.effective_fraction, c.large.effective_fraction) < b.minimum_fraction)
    throw std::domain_error("criticality: insufficient histogram overlap at intersection");
  const auto ds = *c.small.binder_slope, dl = *c.large.binder_slope;
  c.slope_difference = detail::checked(static_cast<long double>(dl) - ds);
  if (!c.slope_difference) throw std::domain_error("criticality: unresolved tangent crossing");
  auto exponent = [&](double y, double x) -> std::optional<double> {
    if (y == 0 || x == 0 || std::signbit(x) != std::signbit(y)) return {};
    return (std::log(std::abs(y)) - std::log(std::abs(x))) / std::log(b.size_ratio);
  };
  c.inverse_nu = exponent(dl, ds);
  c.gamma_over_nu = exponent(c.large.susceptibility, c.small.susceptibility);
  c.beta_over_nu = exponent(c.small.absolute_density, c.large.absolute_density);
  return c;
}

struct CrossingUncertainty {
  Crossing estimate;
  std::vector<Crossing> deletions; // one full re-solve per omitted block
  double beta_error;               // jackknife standard error
  double beta_bias;                // estimated leading bias of the full-sample root
  std::optional<double> inverse_nu_error;
};

// The two chains must be partitioned into the same number of blocks.
// Keep externally coupled measurements paired. A failed deletion is an
// error, never discarded when computing the spread.
inline CrossingUncertainty block_crossing(std::span<const Histogram> small, std::span<const Histogram> large, Bracket b) {
  const auto blocks = small.size();
  if (blocks < 2 || large.size() != blocks) throw std::invalid_argument("criticality: require at least two paired blocks");
  auto pool = [](std::span<const Histogram> list, std::size_t omit) {
    Histogram h{list.front().sites, list.front().reference_beta, {}};
    const auto n = detail::validate(list.front());
    for (std::size_t i = 0; i < list.size(); ++i) {
      const auto& x = list[i];
      if (x.sites != h.sites || x.reference_beta != h.reference_beta || detail::validate(x) != n)
        throw std::invalid_argument("criticality: incompatible or uneven blocks within one system");
      if (i != omit) h.bins.insert(h.bins.end(), x.bins.begin(), x.bins.end());
    }
    return h;
  };
  auto solve = [&](std::size_t omit) { return crossing(pool(small, omit), pool(large, omit), b); };
  CrossingUncertainty out{solve(blocks), {}, 0, 0, {}};
  out.deletions.reserve(blocks);
  bool exponents = out.estimate.inverse_nu.has_value();
  for (std::size_t i = 0; i < blocks; ++i) {
    out.deletions.push_back(solve(i));
    exponents = exponents && out.deletions.back().inverse_nu.has_value();
  }
  const long double n = blocks;
  auto statistics = [&](auto project, double& error, double& bias) {
    long double mean = 0, ss = 0;
    for (const auto& x : out.deletions)
      mean += project(x) / n;
    for (const auto& x : out.deletions) {
      long double delta = project(x) - mean;
      ss += delta * delta;
    }
    error = detail::checked(std::sqrt(ss * (n - 1) / n));
    bias = detail::checked((n - 1) * (mean - project(out.estimate)));
  };
  statistics([](const Crossing& c) { return c.small.beta; }, out.beta_error, out.beta_bias);
  if (exponents) {
    double ignored;
    statistics([](const Crossing& c) { return *c.inverse_nu; }, out.inverse_nu_error.emplace(), ignored);
  }
  return out;
}

} // namespace klimax::criticality
