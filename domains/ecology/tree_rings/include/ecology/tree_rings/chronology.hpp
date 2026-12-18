// Annual radial growth. Keep gaps, true zero rings and physical tree identities distinct.
#pragma once
#include <calx/linalg/band.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace ecology::tree_rings {
inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();
namespace detail {
inline void require(bool condition, const char* message) {
  if (!condition) throw std::invalid_argument(message);
}
inline double checked(long double value) {
  if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max())
    throw std::overflow_error("tree_rings: value outside finite range");
  return static_cast<double>(value);
}
inline void check_growth(std::span<const double> x) {
  require(!x.empty(), "tree_rings: empty sequence");
  for (double v : x)
    require(std::isnan(v) || (v >= 0 && std::isfinite(v)), "tree_rings: invalid growth");
}
} // namespace detail

struct Years {
  int first, last; // inclusive
  std::size_t size() const {
    const auto n = std::int64_t(last) - first + 1;
    detail::require(n > 0 && n <= std::numeric_limits<int>::max(), "tree_rings: invalid year span");
    return static_cast<std::size_t>(n);
  }
  bool covers(Years window) const { return first <= window.first && window.first <= window.last && window.last <= last; }
};

struct Core {
  std::string tree, sample;
  int first;
  std::vector<double> width;
};
struct Tree {
  std::string id;
  std::vector<double> growth;
};
struct Stand {
  Years years;
  std::vector<Tree> trees;
};
namespace detail {
inline void validate(const Stand& stand) {
  const auto n = stand.years.size();
  require(!stand.trees.empty(), "tree_rings: no trees");
  std::set<std::string> ids;
  for (const auto& t : stand.trees) {
    require(!t.id.empty() && ids.insert(t.id).second && t.growth.size() == n,
            "tree_rings: duplicate tree or unaligned data");
    check_growth(t.growth);
  }
}
inline int offset(Years sample, Years window) {
  require(sample.covers(window), "tree_rings: window outside sample");
  return window.first - sample.first;
}
inline double mean(std::span<const double> x) {
  long double total = 0;
  for (double v : x) {
    if (std::isnan(v)) return missing;
    total += v;
  }
  return x.empty() ? missing : checked(total / x.size());
}
inline double median(std::vector<double> x) {
  std::sort(x.begin(), x.end());
  return std::midpoint(x[(x.size() - 1) / 2], x[x.size() / 2]);
}
inline double biweight(std::span<const double> x) {
  if (x.empty()) return missing;
  const auto m = median({x.begin(), x.end()});
  std::vector<double> distance;
  for (auto v : x)
    distance.push_back(std::abs(v - m));
  const long double mad = median(distance);
  if (mad == 0) return m;
  long double total = 0, sum = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    const auto u = distance[i] / (9 * mad);
    if (u >= 1) continue;
    const auto w = (1 - u * u) * (1 - u * u);
    sum += w * x[i];
    total += w;
  }
  return checked(sum / total);
}
// Online centered sums. Correlations of a constant series are undefined.
struct Correlation {
  long double x = 0, y = 0, xx = 0, yy = 0, xy = 0;
  std::size_t n = 0;
  void add(long double a, long double b) {
    ++n;
    auto dx = a - x, dy = b - y;
    x += dx / n;
    y += dy / n;
    xx += dx * (a - x);
    yy += dy * (b - y);
    xy += dx * (b - y);
  }
  double value() const {
    if (xx <= 0 || yy <= 0) return missing;
    return std::clamp(checked(xy / std::sqrt(xx) / std::sqrt(yy)), -1., 1.);
  }
};
} // namespace detail

// Backward accumulation from the under-bark radius after the final year.
// No radius can be propagated backward through an unobserved width.
inline std::vector<double> basal_area_increment(std::span<const double> mm, double outer_radius_mm) {
  detail::check_growth(mm);
  detail::require(outer_radius_mm > 0 && std::isfinite(outer_radius_mm), "tree_rings: invalid xylem radius");
  std::vector<double> result(mm.size(), missing);
  long double r = outer_radius_mm, total = 0;
  for (double width : mm)
    if (!std::isnan(width)) total += width;
  const auto tol = 16 * std::numeric_limits<double>::epsilon() * r;
  detail::require(total <= r + tol, "tree_rings: observed widths exceed radius");
  for (auto i = mm.size(); i-- > 0 && !std::isnan(mm[i]);) {
    const auto width = std::min<long double>(r, mm[i]);
    result[i] = detail::checked(std::numbers::pi_v<long double> * width * (2 * r - width));
    r -= width;
  }
  return result; // mm²
}

// Retrospective Whittaker smoother. The response of the infinite unbroken
// annual grid at a period of half_amplitude_years is 1/2 in amplitude.
struct Curve {
  std::vector<double> fitted, index;
};
inline Curve detrend(std::span<const double> width, double half_amplitude_years) {
  detail::check_growth(width);
  const auto n = width.size();
  detail::require(n >= 3 && std::isfinite(half_amplitude_years) && half_amplitude_years >= 2,
                  "tree_rings: invalid smoothing period");
  const auto weight = 1 / std::pow(2 * std::sin(std::numbers::pi / half_amplitude_years), 4);
  detail::require(weight < 1.e11, "tree_rings: smoothing penalty too ill-conditioned");
  calx::linalg::Band system(n, 2, 2);
  std::vector<double> rhs(n);
  std::size_t observed = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (std::isfinite(width[i])) {
      ++observed;
      system(i, i) += 1;
      rhs[i] = width[i];
    }
    if (i + 2 < n) {
      constexpr double d[] = {1, -2, 1};
      for (unsigned j = 0; j < 3; ++j)
        for (unsigned k = 0; k < 3; ++k)
          system(i + j, i + k) += weight * d[j] * d[k];
    }
  }
  detail::require(observed >= 2, "tree_rings: slope and intercept unidentified");
  Curve result{calx::linalg::band_solve(system, rhs), std::vector<double>(n, missing)};
  for (std::size_t i = 0; i < n; ++i) {
    auto fit = result.fitted[i];
    detail::checked(fit);
    if (!std::isnan(width[i])) {
      detail::require(fit > 0, "tree_rings: nonpositive growth trend at observed year");
      result.index[i] = detail::checked(width[i] / fit);
    }
  }
  return result;
}

// First average available cores within each tree. Multiple cores from one
// individual must never become independent replicates in the site chronology.
inline Stand collect(std::span<const Core> cores, Years years) {
  const auto n = years.size();
  std::map<std::string, std::map<std::string, const Core*>> groups;
  for (const auto& c : cores) {
    detail::require(!c.tree.empty() && !c.sample.empty() && groups[c.tree].emplace(c.sample, &c).second,
                    "tree_rings: missing identity or duplicate tree/core");
    detail::check_growth(c.width);
    detail::require(c.width.size() - 1 <=
                        static_cast<std::size_t>(std::int64_t(std::numeric_limits<int>::max()) - c.first),
                    "tree_rings: core calendar overflow");
  }
  Stand stand{years, {}};
  for (const auto& [id, samples] : groups) {
    Tree t{id, std::vector<double>(n, missing)};
    std::vector<double> widths;
    bool any = false;
    for (std::size_t i = 0; i < n; ++i) {
      widths.clear();
      for (auto& item : samples) {
        const auto& c = *item.second;
        const std::int64_t j = std::int64_t(years.first) + static_cast<int>(i) - c.first;
        if (j >= 0 && static_cast<std::size_t>(j) < c.width.size() && !std::isnan(c.width[j]))
          widths.push_back(c.width[j]);
      }
      if (!widths.empty()) {
        any = true;
        t.growth[i] = detail::mean(widths);
      }
    }
    if (any) stand.trees.push_back(std::move(t));
  }
  detail::require(!stand.trees.empty(), "tree_rings: no overlapping observed cores");
  return stand;
}

// Freeze a cohort and per-tree denominators using only a declared window.
inline Stand relative(const Stand& stand, Years base, std::size_t min_observations) {
  detail::validate(stand);
  const auto start = detail::offset(stand.years, base);
  detail::require(min_observations > 0 && min_observations <= base.size(), "tree_rings: invalid minimum years");
  Stand output{stand.years, {}};
  for (const auto& t : stand.trees) {
    std::vector<double> values;
    for (std::size_t i = 0; i < base.size(); ++i)
      if (!std::isnan(t.growth[start + i])) values.push_back(t.growth[start + i]);
    if (values.size() < min_observations) continue;
    const auto mean = detail::mean(values);
    if (mean <= 0) continue;
    auto& scaled = output.trees.emplace_back(t);
    for (auto& value : scaled.growth)
      if (!std::isnan(value)) value = detail::checked(value / mean);
  }
  detail::require(!output.trees.empty(), "tree_rings: no positive reference series");
  return output;
}

struct Chronology {
  Years years;
  std::vector<std::size_t> depth;
  std::vector<double> mean, biweight;
};
inline Chronology chronology(const Stand& stand, std::size_t min_depth = 1) {
  detail::validate(stand);
  detail::require(min_depth > 0, "tree_rings: zero minimum depth");
  Chronology out{stand.years, {}, {}, {}};
  std::vector<double> values;
  for (std::size_t i = 0; i < stand.years.size(); ++i) {
    values.clear();
    for (const auto& t : stand.trees)
      if (!std::isnan(t.growth[i])) values.push_back(t.growth[i]);
    out.depth.push_back(values.size());
    out.mean.push_back(values.size() >= min_depth ? detail::mean(values) : missing);
    out.biweight.push_back(values.size() >= min_depth ? detail::biweight(values) : missing);
  }
  return out;
}

// Balanced panel for the window. Pairwise deletion can spuriously change
// mean correlation when sample composition and disturbance history coincide.
struct Signal {
  std::size_t trees = 0, constants = 0;
  double rbar = missing, eps = missing;
};
inline Signal signal(const Stand& stand, Years window) {
  detail::validate(stand);
  const auto start = detail::offset(stand.years, window);
  detail::require(window.size() >= 3, "tree_rings: short signal window");
  std::vector<std::span<const double>> usable;
  Signal out;
  for (const auto& t : stand.trees) {
    const auto x = std::span<const double>(t.growth).subspan(start, window.size());
    if (std::any_of(x.begin(), x.end(), [](double v) { return std::isnan(v); })) continue;
    if (std::all_of(x.begin(), x.end(), [&](double v) { return v == x.front(); }))
      ++out.constants;
    else
      usable.push_back(x);
  }
  out.trees = usable.size();
  if (out.trees < 2) return out;
  long double total = 0;
  std::size_t pairs = 0;
  for (std::size_t i = 0; i < usable.size(); ++i)
    for (std::size_t j = 0; j < i; ++j) {
      detail::Correlation corr;
      for (std::size_t k = 0; k < window.size(); ++k)
        corr.add(usable[i][k], usable[j][k]);
      total += corr.value();
      ++pairs;
    }
  out.rbar = detail::checked(total / pairs);
  if (out.rbar >= 0) out.eps = out.trees * out.rbar / (1 + (out.trees - 1) * out.rbar);
  return out;
}

// Compare first differences with same-tree pairs at both endpoints in
// the leave-one-tree-out reference. Target support is fixed across lags.
struct Alignment {
  std::size_t pairs = 0;
  std::vector<double> correlation; // index lag + radius
};
inline Alignment crossdate(const Stand& stand, const std::string& target, Years window, int radius,
                           std::size_t min_other_trees = 2, std::size_t min_pairs = 20) {
  detail::validate(stand);
  const auto from = detail::offset(stand.years, window);
  const auto n = static_cast<int>(stand.years.size());
  detail::require(radius >= 0 && radius <= (n - 2) / 2 && n >= 2 && min_other_trees > 0 && min_pairs >= 3,
                  "tree_rings: invalid alignment settings");
  const Tree* focal = nullptr;
  std::vector<double> reference(n, missing);
  for (int i = 1; i < n; ++i) {
    std::vector<double> values;
    for (const auto& t : stand.trees) {
      if (t.id == target) {
        focal = &t;
        continue;
      }
      const auto d = t.growth[i] - t.growth[i - 1];
      if (!std::isnan(d)) values.push_back(d);
    }
    if (values.size() >= min_other_trees) reference[i] = detail::mean(values);
  }
  detail::require(focal != nullptr, "tree_rings: unknown target");
  std::vector<detail::Correlation> corr(2 * radius + 1);
  // Both target years must be in the window. The reference may extend
  // beyond it, but never beyond the supplied stand.
  const int end = std::min(n - radius, from + static_cast<int>(window.size()));
  for (int i = std::max(from + 1, 1 + radius); i < end; ++i) {
    const auto d = focal->growth[i] - focal->growth[i - 1];
    if (std::isnan(d) || std::any_of(reference.begin() + i - radius, reference.begin() + i + radius + 1,
                                     [](double v) { return std::isnan(v); }))
      continue;
    for (int k = -radius; k <= radius; ++k)
      corr[k + radius].add(d, reference[i + k]);
  }
  Alignment result{corr.front().n, {}};
  for (const auto& c : corr)
    result.correlation.push_back(c.n >= min_pairs ? c.value() : missing);
  return result;
}
} // namespace ecology::tree_rings
