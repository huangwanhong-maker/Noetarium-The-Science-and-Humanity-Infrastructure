// Bounded blind search, distinct candidate identifications, local profile
// contours and a finite Monte Carlo calibration of the coarse search.
#pragma once

#include "profile.hpp"
#include <calx/optimisation/minimise.hpp>

#include <cstdint>

namespace astronomy::emission_lines {

struct Search {
  double z_min, z_max;
  double step_mps = 40000;
  double max_dispersion_mps = 300000;
  double dispersion_step_mps = 60000;
  double separation_mps = 500000;
  std::size_t candidates = 4;
  double tolerance_mps = 0.01;
  std::size_t max_grid_cells = 1000000;
};

struct Grid {
  std::vector<Profile> ridge; // best sampled dispersion at each redshift
  std::size_t evaluated = 0, insufficient_response = 0, rank_deficient = 0;
  double maximum = 0;
};

struct Peak {
  Profile profile;
  double lower_shift, upper_shift; // local redshift bracket, in m/s
};

struct SearchResult {
  Grid grid;
  std::vector<Peak> modes; // empty for zero improvement everywhere
  std::optional<double> alias_gap() const {
    if (modes.size() < 2) return {};
    return modes.front().profile.improvement - modes[1].profile.improvement;
  }
};

namespace detail {
inline bool better(const Profile& test, const Profile& best) {
  return test.valid() && (!best.valid() || test.improvement > best.improvement);
}

struct Mesh {
  double lo, hi, z_min, z_max;
  std::size_t steps;
  Vector widths;
  explicit Mesh(const Search& search)
      : lo(shift_mps(search.z_min)), hi(shift_mps(search.z_max)), z_min(search.z_min), z_max(search.z_max) {
    check_width(search.max_dispersion_mps);
    if (!(lo < hi && positive(search.step_mps) && positive(search.dispersion_step_mps) && positive(search.tolerance_mps) &&
          positive(search.separation_mps) && search.candidates > 0))
      throw std::invalid_argument("emission_lines: invalid search bounds or resolution");
    const double nq = std::max(1.0, std::ceil((hi - lo) / search.step_mps));
    const double ns = search.max_dispersion_mps == 0
                          ? 0
                          : std::max(1.0, std::ceil(search.max_dispersion_mps / search.dispersion_step_mps));
    if ((1 + nq) * (1 + ns) > static_cast<double>(search.max_grid_cells) ||
        std::max(nq, ns) >= static_cast<double>(std::numeric_limits<std::size_t>::max() - 1))
      throw std::length_error("emission_lines: grid exceeds cell budget");
    steps = static_cast<std::size_t>(nq);
    widths.push_back(0);
    for (std::size_t i = 1; i <= static_cast<std::size_t>(ns); ++i)
      widths.push_back(std::lerp(0.0, search.max_dispersion_mps, i / ns));
  }
  double shift(std::size_t k) const { return std::lerp(lo, hi, static_cast<double>(k) / steps); }
  double redshift(double q) const {
    if (q <= lo) return z_min;
    if (q >= hi) return z_max;
    return std::expm1(q / c_mps);
  }
};

template <class Sample>
inline Profile refine(double left, double right, double centre, Profile seed, double tolerance, Sample evaluate) {
  if (left == right) return seed;
  // Use an offset to avoid a tolerance proportional to the absolute redshift.
  auto sample = [&](double offset) {
    auto point = evaluate(std::clamp(centre + offset, left, right));
    const double objective = point.valid() ? -point.improvement : 1;
    if (better(point, seed)) seed = std::move(point);
    return objective;
  };
  sample(left - centre);
  sample(right - centre);
  auto result = calx::optimisation::brent_minimise(sample, left - centre, right - centre, tolerance);
  if (!result.converged) throw std::runtime_error("emission_lines: profile refinement failed");
  return seed;
}

inline Profile at_shift(const Model& model, double shift, const Mesh& grid, double tolerance) {
  const double z = grid.redshift(shift);
  auto sample = [&](double s) { return model.evaluate(z, s); };
  std::size_t best = 0;
  Profile seed;
  for (std::size_t k = 0; k < grid.widths.size(); ++k) {
    auto point = sample(grid.widths[k]);
    if (better(point, seed)) {
      seed = std::move(point);
      best = k;
    }
  }
  if (!seed.valid()) return seed;
  return refine(grid.widths[best ? best - 1 : 0], grid.widths[std::min(best + 1, grid.widths.size() - 1)],
                grid.widths[best], std::move(seed), tolerance, sample);
}

} // namespace detail

inline Grid scan(const Model& model, const Search& search) {
  detail::Mesh mesh(search);
  Grid grid;
  for (std::size_t i = 0; i <= mesh.steps; ++i) {
    Profile best;
    const double z = mesh.redshift(mesh.shift(i));
    for (double s : mesh.widths) {
      ++grid.evaluated;
      auto point = model.evaluate(z, s);
      if (point.support == Support::insufficient_response) ++grid.insufficient_response;
      if (point.support == Support::rank_deficient) ++grid.rank_deficient;
      if (s == 0 || detail::better(point, best)) best = std::move(point);
    }
    grid.maximum = std::max(grid.maximum, best.improvement);
    grid.ridge.push_back(std::move(best));
  }
  if (grid.evaluated == grid.insufficient_response + grid.rank_deficient)
    throw std::domain_error("emission_lines: no supported grid cells");
  return grid;
}

inline SearchResult search(const Model& model, const Search& settings) {
  const detail::Mesh mesh(settings);
  SearchResult result;
  result.grid = scan(model, settings);
  const auto& ridge = result.grid.ridge;
  std::vector<std::size_t> peaks;
  for (std::size_t i = 0; i < ridge.size(); ++i) {
    const auto gain = ridge[i].improvement;
    if (gain > 0 && (i == 0 || gain > ridge[i - 1].improvement) &&
        (i + 1 == ridge.size() || gain >= ridge[i + 1].improvement))
      peaks.push_back(i);
  }
  std::stable_sort(peaks.begin(), peaks.end(),
                   [&](auto a, auto b) { return ridge[a].improvement > ridge[b].improvement; });
  auto sample = [&](double q) { return detail::at_shift(model, q, mesh, settings.tolerance_mps); };
  for (const auto i : peaks) {
    const double q = mesh.shift(i);
    auto seed = sample(q);
    const double left = mesh.shift(i ? i - 1 : 0), right = mesh.shift(std::min(i + 1, mesh.steps));
    auto point = detail::refine(left, right, q, std::move(seed), settings.tolerance_mps, sample);
    const double centre = shift_mps(point.z);
    // Separation controls which refined candidates are reported.
    auto& modes = result.modes;
    auto nearby = [&](const Peak& m) { return std::abs(shift_mps(m.profile.z) - centre) < settings.separation_mps; };
    if (std::any_of(modes.begin(), modes.end(),
                    [&](const auto& m) { return nearby(m) && !detail::better(point, m.profile); }))
      continue;
    std::erase_if(modes, nearby);
    const double half = 0.5 * settings.separation_mps;
    modes.push_back({std::move(point), std::max(mesh.lo, centre - half), std::min(mesh.hi, centre + half)});
    if (modes.size() == settings.candidates) break;
  }
  std::stable_sort(result.modes.begin(), result.modes.end(),
                   [](const Peak& a, const Peak& b) { return a.profile.improvement > b.profile.improvement; });
  return result;
}

struct Calibration {
  double observed = 0, probability = 1;
  std::size_t exceedances = 0;
  Vector null_maxima;
};

// Family-wise tail probability for the discrete grid only. Every noise
// realization is shared across all cells, preserving their dependence.
inline Calibration calibrate_scan(const Model& model, const Search& settings, std::uint32_t draws, std::uint64_t seed) {
  if (!draws) throw std::invalid_argument("emission_lines: at least one simulation");
  Calibration out;
  out.observed = scan(model, settings).maximum;
  for (std::uint32_t i = 0; i < draws; ++i) {
    calx::random::Stream rng(seed, 0, 0, i);
    const double value = scan(model.noise_only(rng), settings).maximum;
    out.null_maxima.push_back(value);
    if (value >= out.observed) ++out.exceedances;
  }
  out.probability = (1.0 + out.exceedances) / (1.0 + draws);
  return out;
}

enum class LimitKind { crossing, search_boundary, local_window, loss_of_support };

struct Limit {
  double value;
  LimitKind kind;
};

struct Intervals {
  Limit z_low, z_high, dispersion_low_mps, dispersion_high_mps;
};

namespace detail {
template <class Sample>
inline Limit limit(double centre, double end, LimitKind end_kind, double target, double step, double tolerance,
                   Sample sample) {
  if (centre == end) return {end, end_kind};
  // Trace the connected neighbourhood. Stop at a support gap, never
  // interpreting a rejected trial as a likelihood-ratio crossing.
  double inside = centre;
  for (;;) {
    double outside = std::abs(end - inside) > step ? inside + std::copysign(step, end - inside) : end;
    if (outside == inside) throw std::invalid_argument("emission_lines: step below machine precision");
    auto trial = sample(outside);
    if (trial.valid() && trial.improvement > target) {
      if (outside == end) return {end, end_kind};
      inside = outside;
      continue;
    }
    bool supported = trial.valid();
    while (std::abs(outside - inside) > tolerance) {
      const double mid = std::midpoint(inside, outside);
      if (mid == inside || mid == outside) break;
      auto point = sample(mid);
      if (point.valid() && point.improvement > target)
        inside = mid;
      else {
        outside = mid;
        supported = point.valid();
      }
    }
    if (!supported) return {inside, LimitKind::loss_of_support};
    return {std::midpoint(inside, outside), LimitKind::crossing};
  }
}
} // namespace detail

// Local Delta chi-square contour with the other nonlinear parameter
// profiled out. It need not describe all plausible identifications.
inline Intervals profile_intervals(const Model& model, const Search& settings, const Peak& peak, double delta = 1) {
  detail::Mesh mesh(settings);
  const auto& p = peak.profile;
  const double q = shift_mps(p.z), s = p.dispersion_mps;
  if (!(detail::positive(delta) && p.valid() && p.improvement > 0 && s >= 0 && s <= settings.max_dispersion_mps &&
        peak.lower_shift <= q && q <= peak.upper_shift && peak.lower_shift >= mesh.lo && peak.upper_shift <= mesh.hi))
    throw std::invalid_argument("emission_lines: invalid profile interval or mode");
  const auto reference = model.evaluate(p.z, s);
  if (!reference.valid() || std::abs(reference.improvement - p.improvement) > 1e-10 * (1 + p.improvement))
    throw std::invalid_argument("emission_lines: contour requires a peak from this model");
  const double target = p.improvement - delta;
  const auto tol = settings.tolerance_mps;
  auto pos = std::lower_bound(mesh.widths.begin(), mesh.widths.end(), s);
  if (pos == mesh.widths.end() || *pos != s) mesh.widths.insert(pos, s);
  auto at_shift = [&](double v) { return detail::at_shift(model, v, mesh, tol); };
  auto z_limit = [&](double end) {
    const auto kind = end == mesh.lo || end == mesh.hi ? LimitKind::search_boundary : LimitKind::local_window;
    auto bound = detail::limit(q, end, kind, target, settings.step_mps / 4, tol, at_shift);
    bound.value = mesh.redshift(bound.value);
    return bound;
  };

  Vector shifts{peak.lower_shift, q, peak.upper_shift};
  for (std::size_t k = 1; k < mesh.steps; ++k) {
    const double x = mesh.shift(k);
    if (peak.lower_shift < x && x < peak.upper_shift) shifts.push_back(x);
  }
  std::sort(shifts.begin(), shifts.end());
  shifts.erase(std::unique(shifts.begin(), shifts.end()), shifts.end());
  auto at_dispersion = [&](double v) {
    auto sample = [&](double u) { return model.evaluate(mesh.redshift(u), v); };
    Profile seed;
    std::size_t best = 0;
    for (std::size_t k = 0; k < shifts.size(); ++k) {
      auto trial = sample(shifts[k]);
      if (detail::better(trial, seed)) {
        seed = std::move(trial);
        best = k;
      }
    }
    if (!seed.valid()) return seed;
    return detail::refine(shifts[best ? best - 1 : 0], shifts[std::min(best + 1, shifts.size() - 1)], shifts[best],
                          std::move(seed), tol, sample);
  };
  auto width_limit = [&](double end) {
    return detail::limit(s, end, LimitKind::search_boundary, target, settings.dispersion_step_mps / 4, tol, at_dispersion);
  };
  return {z_limit(peak.lower_shift), z_limit(peak.upper_shift), width_limit(0), width_limit(settings.max_dispersion_mps)};
}

} // namespace astronomy::emission_lines
