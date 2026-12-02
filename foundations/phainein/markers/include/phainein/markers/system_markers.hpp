// Model-free system markers from observable spacetime events (Method 3).
//
// Estimates attractor structure, natural-shock recovery and hysteresis, empirical landscapes,
// probability currents, detailed-balance breaking, longitudinal attraction versus static
// mixtures, cross-context invariance, plural-reading standing, and humanist anti-manipulation
// guards directly from observable trajectories without imposing a surrogate dynamical law.
//
// Theoretical grounding and invariants:
// - I1 (composition and attraction): cross-sectional modes do not identify attraction because a
//   zero-drift static mixture produces identical marginals. Attraction is tested longitudinally
//   on same-subject trajectories via inward restoring drift toward empirical well centers,
//   augmented by lagged non-overlapping drift to eliminate measurement-noise regression artifacts.
// - I2 (circulation): stationary densities determine the landscape U = -log p_s but not
//   solenoidal probability currents J_ij = pi_i P_ij - pi_j P_ji (Wang 2015, Advances in Physics
//   64(1), 1-137). In dim >= 2, empirical Markov transitions on a 2D state partition quantify
//   exact detailed-balance breaking (entropy production rate Sigma_dot) and rotational flux.
// - I3 (plural readings): standing over admissible readings follows the union rule (Clear when
//   found under every admissible reading, Arguable when found under some with dissenting pivot
//   readings named, Untenable otherwise).
// - I4 / H7 and Section 3.6 (anti-manipulation safeguard): search objectives are admitted only
//   when optimizing policy or plan options on properly marked records, strictly refusing
//   objectives that target population value shift or consume unmarked post-decision records.
//
// Complexity: O(N log N + B^2) for a stream of N samples and B discrete landscape states.
// Pure header-only C++20; performs no file, network, or console I/O.

#pragma once

#include <calx/linalg/dense.hpp>
#include <calx/linalg/rectangular.hpp>
#include <tyche/descriptive/summary.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace phainein::markers {

// -----------------------------------------------------------------------------
// Core Observable Spacetime Types
// -----------------------------------------------------------------------------

struct SpacetimeSample {
  double time = 0.0;
  std::string subject_id;
  std::string context_id;
  std::vector<double> state;
  double forcing = 0.0;
  bool under_decision = false;
};

struct SpacetimeStream {
  std::string name;
  std::vector<std::string> coordinate_names;
  std::vector<SpacetimeSample> samples;
};

// Validates that the stream is non-empty, has uniform non-zero state dimension, and contains
// only finite timestamps, forcing values, and state coordinates. Returns the state dimension.
inline std::size_t validate_stream(const SpacetimeStream& stream) {
  if (stream.samples.empty()) {
    throw std::invalid_argument("phainein::markers::validate_stream: stream contains no samples");
  }
  const std::size_t dim = stream.samples.front().state.size();
  if (dim == 0) {
    throw std::invalid_argument("phainein::markers::validate_stream: state dimension must be at least 1");
  }
  if (!stream.coordinate_names.empty() && stream.coordinate_names.size() != dim) {
    throw std::invalid_argument("phainein::markers::validate_stream: coordinate_names size does not match state dimension");
  }
  for (std::size_t i = 0; i < stream.samples.size(); ++i) {
    const auto& s = stream.samples[i];
    if (!std::isfinite(s.time)) {
      throw std::invalid_argument("phainein::markers::validate_stream: non-finite timestamp at sample " + std::to_string(i));
    }
    if (!std::isfinite(s.forcing)) {
      throw std::invalid_argument("phainein::markers::validate_stream: non-finite forcing at sample " + std::to_string(i));
    }
    if (s.state.size() != dim) {
      throw std::invalid_argument("phainein::markers::validate_stream: non-uniform state dimension at sample " + std::to_string(i));
    }
    for (std::size_t d = 0; d < dim; ++d) {
      if (!std::isfinite(s.state[d])) {
        throw std::invalid_argument("phainein::markers::validate_stream: non-finite coordinate at sample " + std::to_string(i));
      }
    }
  }
  return dim;
}

namespace detail {

inline double euclidean_distance(const std::vector<double>& a, const std::vector<double>& b) {
  double sum_sq = 0.0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const double diff = a[i] - b[i];
    sum_sq += diff * diff;
  }
  return std::sqrt(sum_sq);
}

inline std::map<std::string, std::vector<const SpacetimeSample*>> group_by_subject(const SpacetimeStream& stream) {
  std::map<std::string, std::vector<const SpacetimeSample*>> groups;
  for (const auto& s : stream.samples) {
    groups[s.subject_id].push_back(&s);
  }
  for (auto& [id, traj] : groups) {
    std::stable_sort(traj.begin(), traj.end(), [](const SpacetimeSample* lhs, const SpacetimeSample* rhs) {
      return lhs->time < rhs->time;
    });
  }
  return groups;
}

}  // namespace detail

// -----------------------------------------------------------------------------
// Marker Suite 1: Natural-Shock Recovery & Hysteresis
// -----------------------------------------------------------------------------

struct ShockEvent {
  std::string subject_id;
  std::size_t index = 0;
  double time = 0.0;
  double jump_norm = 0.0;
  double recovery_rate = 0.0;
  double return_fidelity = 0.0;
  double residual_shift = 0.0;
};

struct ShockRecoveryReport {
  std::size_t shocks_detected = 0;
  double mean_recovery_rate = 0.0;
  double mean_return_fidelity = 0.0;
  double mean_hysteresis_residual = 0.0;
  double recovery_asymmetry = 0.0;
  std::vector<ShockEvent> events;
};

// Detects exogenous displacements exceeding max(min_jump_floor, median + shock_sigma * sd)
// along same-subject trajectories, tracks post-shock relaxation over `horizon` steps, and
// summarizes contraction speed, return fidelity, permanent hysteresis offset, and asymmetry.
inline ShockRecoveryReport detect_shock_recovery(
    const SpacetimeStream& stream,
    double shock_sigma = 3.0,
    std::size_t horizon = 8,
    double min_jump_floor = 0.25) {
  const std::size_t dim = validate_stream(stream);
  if (!(shock_sigma > 0.0) || !std::isfinite(shock_sigma)) {
    throw std::invalid_argument("phainein::markers::detect_shock_recovery: shock_sigma must be positive and finite");
  }
  if (horizon == 0) {
    throw std::invalid_argument("phainein::markers::detect_shock_recovery: horizon must be at least 1");
  }
  if (min_jump_floor < 0.0 || !std::isfinite(min_jump_floor)) {
    throw std::invalid_argument("phainein::markers::detect_shock_recovery: min_jump_floor must be non-negative and finite");
  }

  ShockRecoveryReport report;
  const auto trajectories = detail::group_by_subject(stream);

  std::vector<double> step_norms;
  for (const auto& [subject_id, traj] : trajectories) {
    for (std::size_t i = 1; i < traj.size(); ++i) {
      step_norms.push_back(detail::euclidean_distance(traj[i]->state, traj[i - 1]->state));
    }
  }
  if (step_norms.size() < 2) {
    return report;
  }

  const double raw_sd = tyche::descriptive::standard_deviation(step_norms, 1.0);
  const double iqr = tyche::descriptive::interquartile_range(step_norms);
  const double iqr_sd = iqr / 1.3489795003921634;
  const double robust_sd = (iqr_sd > 1e-12) ? std::min(raw_sd, iqr_sd) : raw_sd;
  const double med_step = tyche::descriptive::median(step_norms);
  const double threshold = std::max(min_jump_floor, med_step + shock_sigma * robust_sd);

  std::vector<double> pos_rates;
  std::vector<double> neg_rates;

  for (const auto& [subject_id, traj] : trajectories) {
    const std::size_t n = traj.size();
    if (n < 3) continue;

    std::size_t baseline_floor = 0;
    for (std::size_t i = 1; i + 1 < n; ++i) {
      const double step_norm = detail::euclidean_distance(traj[i]->state, traj[i - 1]->state);
      if (step_norm <= threshold) continue;

      // Local pre-shock baseline: up to 5 samples ending at i - 1, not crossing prior recovery.
      const std::size_t base_start = (i > baseline_floor + 5) ? (i - 5) : baseline_floor;
      const std::size_t base_count = i - base_start;
      std::vector<double> baseline(dim, 0.0);
      for (std::size_t k = base_start; k < i; ++k) {
        for (std::size_t d = 0; d < dim; ++d) baseline[d] += traj[k]->state[d];
      }
      for (std::size_t d = 0; d < dim; ++d) baseline[d] /= static_cast<double>(base_count);

      const double d0 = detail::euclidean_distance(traj[i]->state, baseline);
      if (d0 <= 1e-12) continue;

      const std::size_t h = std::min(horizon, n - 1 - i);
      if (h == 0) continue;

      // Exponential contraction rate lambda_rec from -log(d_k / d_0) ~ lambda_rec * (t_k - t_0).
      double num = 0.0;
      double den = 0.0;
      for (std::size_t k = 1; k <= h; ++k) {
        const double dk = detail::euclidean_distance(traj[i + k]->state, baseline);
        double dt = traj[i + k]->time - traj[i]->time;
        if (dt <= 1e-12) dt = static_cast<double>(k);
        const double log_ratio = -std::log(std::max(dk, 1e-9 * d0) / d0);
        num += dt * log_ratio;
        den += dt * dt;
        // Stop fitting rate once trajectory has already contracted below 5% of initial jump.
        if (dk < 0.05 * d0) break;
      }
      const double rec_rate = (den > 1e-12) ? (num / den) : 0.0;

      // Post-horizon residual shift averaged over the final tail of the recovery window.
      const std::size_t tail_len = std::min<std::size_t>(std::max<std::size_t>(1, h / 3), h);
      const std::size_t tail_start = i + h + 1 - tail_len;
      std::vector<double> post_mean(dim, 0.0);
      for (std::size_t k = tail_start; k <= i + h; ++k) {
        for (std::size_t d = 0; d < dim; ++d) post_mean[d] += traj[k]->state[d];
      }
      for (std::size_t d = 0; d < dim; ++d) post_mean[d] /= static_cast<double>(tail_len);

      const double residual = detail::euclidean_distance(post_mean, baseline);
      const double fidelity = std::clamp(1.0 - residual / d0, 0.0, 1.0);

      ShockEvent ev;
      ev.subject_id = subject_id;
      ev.index = i;
      ev.time = traj[i]->time;
      ev.jump_norm = step_norm;
      ev.recovery_rate = rec_rate;
      ev.return_fidelity = fidelity;
      ev.residual_shift = residual;
      report.events.push_back(ev);

      const double dir0 = traj[i]->state[0] - baseline[0];
      if (dir0 > 1e-12) {
        pos_rates.push_back(rec_rate);
      } else if (dir0 < -1e-12) {
        neg_rates.push_back(rec_rate);
      }

      // Skip past the recovery horizon so post-shock relaxation steps are not double-counted.
      i += h;
      baseline_floor = i;
    }
  }

  report.shocks_detected = report.events.size();
  if (report.shocks_detected > 0) {
    std::vector<double> rates;
    std::vector<double> fidelities;
    std::vector<double> residuals;
    rates.reserve(report.events.size());
    fidelities.reserve(report.events.size());
    residuals.reserve(report.events.size());
    for (const auto& ev : report.events) {
      rates.push_back(ev.recovery_rate);
      fidelities.push_back(ev.return_fidelity);
      residuals.push_back(ev.residual_shift);
    }
    report.mean_recovery_rate = tyche::descriptive::mean(rates);
    report.mean_return_fidelity = tyche::descriptive::mean(fidelities);
    report.mean_hysteresis_residual = tyche::descriptive::mean(residuals);
  }

  if (!pos_rates.empty() && !neg_rates.empty()) {
    const double mp = tyche::descriptive::mean(pos_rates);
    const double mn = tyche::descriptive::mean(neg_rates);
    report.recovery_asymmetry = (mp - mn) / (std::fabs(mp) + std::fabs(mn) + 1e-12);
  }

  return report;
}

// -----------------------------------------------------------------------------
// Marker Suite 2: Empirical Landscape, Flux, Detailed-Balance Breaking & I1 Test
// -----------------------------------------------------------------------------

struct EmpiricalWell {
  std::size_t bin_index = 0;
  double center = 0.0;
  double mass = 0.0;
  double potential_depth = 0.0;
  double escape_to_relax_ratio = 0.0;
  double inward_drift_score = 0.0;
};

struct LandscapeFluxReport {
  std::vector<EmpiricalWell> wells;
  double entropy_production_rate = 0.0;
  double flux_to_gradient_ratio = 0.0;
  double mixture_vs_attraction_score = 0.0;
  bool longitudinal_attraction_confirmed = false;
  std::size_t excluded_decision_transitions = 0;
  std::string verdict;
};

// Estimates empirical 1D landscape wells (coordinate 0), Kramers-style barrier depth,
// Markov detailed-balance breaking / entropy production rate (on a 2D partition when dim >= 2
// to resolve solenoidal flux per I2), and longitudinal inward drift to separate true attraction
// from static multimodal mixtures (I1).
inline LandscapeFluxReport analyze_landscape_and_flux(
    const SpacetimeStream& stream,
    std::size_t num_bins = 24,
    double smoothing_eps = 1e-6) {
  const std::size_t dim = validate_stream(stream);
  if (num_bins < 5) {
    throw std::invalid_argument("phainein::markers::analyze_landscape_and_flux: num_bins must be at least 5");
  }
  if (!(smoothing_eps > 0.0) || !std::isfinite(smoothing_eps)) {
    throw std::invalid_argument("phainein::markers::analyze_landscape_and_flux: smoothing_eps must be positive and finite");
  }

  LandscapeFluxReport report;
  const std::size_t n_samples = stream.samples.size();
  const auto trajectories = detail::group_by_subject(stream);

  // 1. Empirical 1D density & potential U = -log(p_s + eps) along the first non-constant coordinate.
  // Short-circuit as degenerate-constant-state ONLY when ALL coordinates 0..dim-1 are constant.
  std::vector<double> coord_min(dim, 0.0);
  std::vector<double> coord_max(dim, 0.0);
  for (std::size_t d = 0; d < dim; ++d) {
    coord_min[d] = stream.samples.front().state[d];
    coord_max[d] = coord_min[d];
  }
  for (const auto& s : stream.samples) {
    for (std::size_t d = 0; d < dim; ++d) {
      coord_min[d] = std::min(coord_min[d], s.state[d]);
      coord_max[d] = std::max(coord_max[d], s.state[d]);
    }
  }
  std::size_t primary_dim = dim;
  for (std::size_t d = 0; d < dim; ++d) {
    if (coord_max[d] - coord_min[d] > 1e-12) {
      primary_dim = d;
      break;
    }
  }
  if (primary_dim == dim) {
    EmpiricalWell w;
    w.bin_index = 0;
    w.center = coord_min[0];
    w.mass = 1.0;
    report.wells.push_back(w);
    report.verdict = "degenerate-constant-state";
    return report;
  }

  const double x0_min = coord_min[primary_dim];
  const double x0_span = coord_max[primary_dim] - x0_min;

  const auto bin_1d = [&](double x) -> std::size_t {
    const double u = (x - x0_min) / x0_span;
    const auto idx = static_cast<long long>(std::floor(u * static_cast<double>(num_bins)));
    return static_cast<std::size_t>(std::clamp<long long>(idx, 0, static_cast<long long>(num_bins) - 1));
  };
  const double bin_width = x0_span / static_cast<double>(num_bins);
  auto bin_center = [&](std::size_t b) { return x0_min + (static_cast<double>(b) + 0.5) * bin_width; };

  std::vector<double> counts(num_bins, 0.0);
  for (const auto& s : stream.samples) {
    counts[bin_1d(s.state[primary_dim])] += 1.0;
  }

  std::vector<double> p(num_bins, 0.0);
  for (std::size_t b = 0; b < num_bins; ++b) p[b] = counts[b] / static_cast<double>(n_samples);

  // Gentle single-pass binomial kernel smoothing [0.25, 0.5, 0.25] to suppress histogram jitter.
  std::vector<double> p_smooth(num_bins, 0.0);
  for (std::size_t b = 0; b < num_bins; ++b) {
    const double left = (b > 0) ? p[b - 1] : p[b];
    const double right = (b + 1 < num_bins) ? p[b + 1] : p[b];
    p_smooth[b] = 0.25 * left + 0.50 * p[b] + 0.25 * right;
  }
  const double p_sum = std::accumulate(p_smooth.begin(), p_smooth.end(), 0.0);
  if (p_sum > 0.0) {
    for (double& v : p_smooth) v /= p_sum;
  }

  std::vector<double> potential(num_bins, 0.0);
  for (std::size_t b = 0; b < num_bins; ++b) {
    potential[b] = -std::log(p_smooth[b] + smoothing_eps);
  }

  // Locate local minima of U.
  std::vector<std::size_t> raw_minima;
  for (std::size_t b = 0; b < num_bins; ++b) {
    const bool le_left = (b == 0) || (potential[b] <= potential[b - 1]);
    const bool le_right = (b + 1 == num_bins) || (potential[b] <= potential[b + 1]);
    const bool lt_neighbor = ((b > 0) && (potential[b] < potential[b - 1])) ||
                             ((b + 1 < num_bins) && (potential[b] < potential[b + 1]));
    if (le_left && le_right && lt_neighbor && p_smooth[b] > 0.25 / static_cast<double>(num_bins)) {
      raw_minima.push_back(b);
    }
  }
  if (raw_minima.empty()) {
    const auto it = std::min_element(potential.begin(), potential.end());
    raw_minima.push_back(static_cast<std::size_t>(std::distance(potential.begin(), it)));
  }

  // Compute Kramers-style barrier depth Delta U = U_saddle - U_min and filter negligible ripples.
  const double u_max = *std::max_element(potential.begin(), potential.end());
  auto compute_depth = [&](std::size_t b, const std::vector<std::size_t>& minima) -> double {
    if (minima.size() == 1) {
      return std::max(0.0, u_max - potential[b]);
    }
    double best_saddle = std::numeric_limits<double>::infinity();
    for (std::size_t other : minima) {
      if (other == b) continue;
      const std::size_t lo = std::min(b, other);
      const std::size_t hi = std::max(b, other);
      double peak = potential[b];
      for (std::size_t k = lo; k <= hi; ++k) peak = std::max(peak, potential[k]);
      best_saddle = std::min(best_saddle, peak);
    }
    if (!std::isfinite(best_saddle)) return std::max(0.0, u_max - potential[b]);
    return std::max(0.0, best_saddle - potential[b]);
  };

  std::vector<std::size_t> well_bins;
  for (std::size_t b : raw_minima) {
    const double depth = compute_depth(b, raw_minima);
    if (raw_minima.size() == 1 || depth >= 0.20) {
      well_bins.push_back(b);
    }
  }
  if (well_bins.empty()) {
    const auto it = std::min_element(potential.begin(), potential.end());
    well_bins.push_back(static_cast<std::size_t>(std::distance(potential.begin(), it)));
  }
  // Merge adjacent plateau minima within 1 bin.
  std::vector<std::size_t> merged_wells;
  for (std::size_t b : well_bins) {
    if (!merged_wells.empty() && b <= merged_wells.back() + 1) {
      if (potential[b] < potential[merged_wells.back()]) merged_wells.back() = b;
    } else {
      merged_wells.push_back(b);
    }
  }
  well_bins = std::move(merged_wells);

  // Assign each 1D bin to a well basin by steepest descent on U (tie-break: nearest well center).
  const std::size_t n_wells = well_bins.size();
  std::vector<std::size_t> bin_to_well(num_bins, 0);
  for (std::size_t b = 0; b < num_bins; ++b) {
    std::size_t cur = b;
    for (std::size_t step = 0; step < num_bins; ++step) {
      std::size_t best = cur;
      if (cur > 0 && potential[cur - 1] < potential[best]) best = cur - 1;
      if (cur + 1 < num_bins && potential[cur + 1] < potential[best]) best = cur + 1;
      if (best == cur) break;
      cur = best;
    }
    std::size_t assigned = 0;
    std::size_t best_dist = num_bins + 1;
    for (std::size_t w = 0; w < n_wells; ++w) {
      const std::size_t dist = (cur > well_bins[w]) ? (cur - well_bins[w]) : (well_bins[w] - cur);
      if (dist < best_dist) {
        best_dist = dist;
        assigned = w;
      }
    }
    bin_to_well[b] = assigned;
  }

  // Empirical basin masses and empirical basin mean centers.
  std::vector<double> well_mass(n_wells, 0.0);
  std::vector<double> well_sum_x(n_wells, 0.0);
  std::vector<std::size_t> well_count(n_wells, 0);
  for (const auto& s : stream.samples) {
    const std::size_t w = bin_to_well[bin_1d(s.state[primary_dim])];
    well_mass[w] += 1.0 / static_cast<double>(n_samples);
    well_sum_x[w] += s.state[primary_dim];
    well_count[w] += 1;
  }
  std::vector<double> well_centers(n_wells, 0.0);
  for (std::size_t w = 0; w < n_wells; ++w) {
    well_centers[w] = (well_count[w] > 0) ? (well_sum_x[w] / static_cast<double>(well_count[w])) : bin_center(well_bins[w]);
  }

  // 2. Longitudinal Markov transition matrix & Detailed-Balance Breaking (I2).
  // Uses a 2D state partition when at least two coordinates vary to capture solenoidal currents.
  std::size_t n_states = num_bins;
  std::size_t grid_2d = 1;
  std::size_t secondary_dim = dim;
  double x1_min = 0.0;
  double x1_span = 0.0;
  for (std::size_t d = 0; d < dim; ++d) {
    if (d != primary_dim && (coord_max[d] - coord_min[d]) > 1e-12) {
      secondary_dim = d;
      break;
    }
  }
  if (secondary_dim < dim) {
    grid_2d = std::clamp<std::size_t>(
        static_cast<std::size_t>(std::llround(std::sqrt(static_cast<double>(num_bins)))), 4, 8);
    x1_min = coord_min[secondary_dim];
    x1_span = coord_max[secondary_dim] - x1_min;
    n_states = grid_2d * grid_2d;
  }

  auto state_index = [&](const std::vector<double>& st) -> std::size_t {
    if (grid_2d > 1) {
      const double u0 = (st[primary_dim] - x0_min) / x0_span;
      const double u1 = (st[secondary_dim] - x1_min) / x1_span;
      const auto i0 = static_cast<std::size_t>(std::clamp<long long>(
          static_cast<long long>(std::floor(u0 * static_cast<double>(grid_2d))), 0, static_cast<long long>(grid_2d) - 1));
      const auto i1 = static_cast<std::size_t>(std::clamp<long long>(
          static_cast<long long>(std::floor(u1 * static_cast<double>(grid_2d))), 0, static_cast<long long>(grid_2d) - 1));
      return i0 * grid_2d + i1;
    }
    return bin_1d(st[primary_dim]);
  };

  calx::linalg::Matrix trans_counts(n_states);
  std::size_t total_transitions = 0;
  std::size_t unforced_transitions = 0;
  std::size_t post_decision_transitions = 0;
  double total_dt = 0.0;

  // Per-well longitudinal statistics for I1 (inward drift & lagged noise-immune inward drift)
  // and empirical escape vs relaxation times.
  std::vector<double> w_inward_num(n_wells, 0.0);
  std::vector<double> w_inward_rate_num(n_wells, 0.0);
  std::vector<double> w_disp_sq(n_wells, 0.0);
  std::vector<double> w_lag_num(n_wells, 0.0);
  std::vector<double> w_lag_rate_num(n_wells, 0.0);
  std::vector<double> w_lag_disp_sq(n_wells, 0.0);
  std::vector<std::size_t> w_stay_count(n_wells, 0);
  std::vector<std::size_t> w_total_from(n_wells, 0);
  std::vector<std::vector<double>> w_step_signals(n_wells);
  std::vector<std::vector<double>> w_lag_signals(n_wells);
  std::vector<double> all_step_signals;
  std::vector<double> all_lag_signals;

  for (const auto& [subject_id, traj] : trajectories) {
    for (std::size_t i = 0; i + 1 < traj.size(); ++i) {
      double dt = traj[i + 1]->time - traj[i]->time;
      if (dt <= 1e-12) continue;

      const std::size_t si = state_index(traj[i]->state);
      const std::size_t sj = state_index(traj[i + 1]->state);
      trans_counts(si, sj) += 1.0;
      total_transitions += 1;
      total_dt += dt;

      // H7 / I4 safeguard: exclude transitions originated under an active policy decision
      // when estimating unforced longitudinal attraction.
      if (traj[i]->under_decision) {
        post_decision_transitions += 1;
        continue;
      }
      unforced_transitions += 1;

      const std::size_t w_from = bin_to_well[bin_1d(traj[i]->state[primary_dim])];
      const std::size_t w_to = bin_to_well[bin_1d(traj[i + 1]->state[primary_dim])];
      w_total_from[w_from] += 1;
      if (w_to == w_from) w_stay_count[w_from] += 1;

      const double mu = well_centers[w_from];
      const double x_cur = traj[i]->state[primary_dim];
      const double dx = traj[i + 1]->state[primary_dim] - x_cur;
      const double to_center = mu - x_cur;
      const double sig = dx * to_center;

      w_inward_num[w_from] += sig;
      w_inward_rate_num[w_from] += (dx / dt) * to_center;
      w_disp_sq[w_from] += to_center * to_center;
      w_step_signals[w_from].push_back(sig);
      all_step_signals.push_back(sig);

      // Non-overlapping lagged inward drift (x_{t+2} - x_{t+1}) * (mu - x_t):
      // identically zero for BOTH zero-drift diffusion AND static subpopulations with i.i.d.
      // measurement noise, yet strictly positive for true dynamical attraction (I1).
      if (i + 2 < traj.size() && !traj[i + 1]->under_decision) {
        const double dt2 = traj[i + 2]->time - traj[i + 1]->time;
        if (dt2 > 1e-12) {
          const double dx2 = traj[i + 2]->state[primary_dim] - traj[i + 1]->state[primary_dim];
          const double lag_sig = dx2 * to_center;
          w_lag_num[w_from] += lag_sig;
          w_lag_rate_num[w_from] += (dx2 / dt2) * to_center;
          w_lag_disp_sq[w_from] += to_center * to_center;
          w_lag_signals[w_from].push_back(lag_sig);
          all_lag_signals.push_back(lag_sig);
        }
      }
    }
  }
  report.excluded_decision_transitions = post_decision_transitions;

  // Stationary distribution pi, probability currents J_ij, entropy production rate Sigma_dot.
  if (total_transitions > 0) {
    std::vector<double> row_sums(n_states, 0.0);
    std::vector<std::size_t> active_states;
    for (std::size_t i = 0; i < n_states; ++i) {
      double rs = 0.0;
      for (std::size_t j = 0; j < n_states; ++j) rs += trans_counts(i, j);
      row_sums[i] = rs;
      if (rs > 0.0) active_states.push_back(i);
    }

    const std::size_t m = active_states.size();
    if (m >= 2) {
      calx::linalg::Matrix P(m);
      std::vector<double> pi(m, 0.0);
      double total_mass = 0.0;
      for (std::size_t a = 0; a < m; ++a) {
        const std::size_t ia = active_states[a];
        double active_row_sum = 0.0;
        for (std::size_t b = 0; b < m; ++b) active_row_sum += trans_counts(ia, active_states[b]);
        if (active_row_sum > 0.0) {
          for (std::size_t b = 0; b < m; ++b) {
            P(a, b) = trans_counts(ia, active_states[b]) / active_row_sum;
          }
        } else {
          P(a, a) = 1.0;
        }
        pi[a] = row_sums[ia];
        total_mass += pi[a];
      }
      for (double& v : pi) v = (total_mass > 0.0) ? (v / total_mass) : (1.0 / static_cast<double>(m));

      // Lazy-damped power iteration pi_{k+1} = 0.5 * pi_k + 0.5 * (pi_k * P) preserves exact
      // stationary distribution pi = pi * P while converging cleanly even on periodic cycles.
      std::vector<double> pi_next(m, 0.0);
      for (std::size_t iter = 0; iter < 500; ++iter) {
        for (std::size_t b = 0; b < m; ++b) pi_next[b] = 0.5 * pi[b];
        for (std::size_t a = 0; a < m; ++a) {
          if (pi[a] == 0.0) continue;
          const double half_pi_a = 0.5 * pi[a];
          for (std::size_t b = 0; b < m; ++b) {
            pi_next[b] += half_pi_a * P(a, b);
          }
        }
        double norm = 0.0;
        double diff = 0.0;
        for (std::size_t b = 0; b < m; ++b) norm += pi_next[b];
        if (norm > 0.0) {
          for (std::size_t b = 0; b < m; ++b) {
            pi_next[b] /= norm;
            diff += std::fabs(pi_next[b] - pi[b]);
          }
        }
        pi.swap(pi_next);
        if (diff < 1e-11) break;
      }

      const double mean_dt = total_dt / static_cast<double>(total_transitions);
      // Jeffreys 0.5-count floor suppresses finite-sample rare-edge log divergence on
      // reversible boundary pairs while preserving genuine detailed-balance breaking.
      const double ep_eps = std::max(smoothing_eps, 0.5 / static_cast<double>(total_transitions));
      double sigma_dot = 0.0;
      double current_l1 = 0.0;
      double traffic_l1 = 0.0;

      for (std::size_t a = 0; a < m; ++a) {
        for (std::size_t b = a + 1; b < m; ++b) {
          const double f_ab = pi[a] * P(a, b);
          const double f_ba = pi[b] * P(b, a);
          const double j_ab = f_ab - f_ba;
          const double s_ab = f_ab + f_ba;
          if (s_ab > 0.0) {
            sigma_dot += j_ab * std::log((f_ab + ep_eps) / (f_ba + ep_eps));
            current_l1 += std::fabs(j_ab);
            traffic_l1 += s_ab;
          }
        }
      }
      // Note: summing over unordered pairs a < b equals 0.5 * sum_{i,j} (f_ij - f_ji) log(...).
      report.entropy_production_rate = std::max(0.0, sigma_dot / std::max(mean_dt, 1e-9));
      report.flux_to_gradient_ratio = (traffic_l1 > 1e-12) ? (current_l1 / traffic_l1) : 0.0;
    }
  }

  // 3. Populate EmpiricalWell reports and evaluate I1 mixture vs. attraction criterion.
  const bool has_triples = all_lag_signals.size() >= 10;
  double weighted_eff_frac = 0.0;
  double weighted_eff_rate = 0.0;
  double total_well_mass = 0.0;

  report.wells.reserve(n_wells);
  for (std::size_t w = 0; w < n_wells; ++w) {
    EmpiricalWell ew;
    ew.bin_index = well_bins[w];
    ew.center = well_centers[w];
    ew.mass = well_mass[w];
    ew.potential_depth = compute_depth(well_bins[w], well_bins);

    const double step_frac = (w_disp_sq[w] > 1e-12) ? (w_inward_num[w] / w_disp_sq[w]) : 0.0;
    const double step_rate = (w_disp_sq[w] > 1e-12) ? (w_inward_rate_num[w] / w_disp_sq[w]) : 0.0;

    double eff_frac = step_frac;
    double eff_rate = step_rate;
    if (w_lag_signals[w].size() >= 6 && w_lag_disp_sq[w] > 1e-12) {
      const double lag_frac = w_lag_num[w] / w_lag_disp_sq[w];
      const double lag_rate = w_lag_rate_num[w] / w_lag_disp_sq[w];
      const double persistence_scale = std::max(0.25, 1.0 - std::clamp(step_frac, 0.0, 0.75));
      eff_frac = std::min(step_frac, lag_frac / persistence_scale);
      eff_rate = std::min(step_rate, lag_rate / persistence_scale);
    }

    ew.inward_drift_score = eff_rate;

    if (w_total_from[w] > 0) {
      const double p_stay = static_cast<double>(w_stay_count[w]) / static_cast<double>(w_total_from[w]);
      const double tau_escape = 1.0 / std::max(1.0 - p_stay, 1e-4);
      const double relax_rate = std::clamp(eff_frac, 0.02, 0.99);
      const double tau_relax = 1.0 / relax_rate;
      ew.escape_to_relax_ratio = std::min(1e6, tau_escape / std::max(tau_relax, 1.0));
    } else {
      ew.escape_to_relax_ratio = std::exp(std::min(ew.potential_depth, 12.0));
    }

    report.wells.push_back(ew);
    weighted_eff_frac += ew.mass * eff_frac;
    weighted_eff_rate += ew.mass * eff_rate;
    total_well_mass += ew.mass;
  }

  if (total_well_mass > 0.0) {
    weighted_eff_frac /= total_well_mass;
    weighted_eff_rate /= total_well_mass;
  }

  // Statistical significance (z-score) of longitudinal inward drift (I1).
  double z_score = 0.0;
  const auto& test_signals = has_triples ? all_lag_signals : all_step_signals;
  if (test_signals.size() >= 10) {
    const double m_sig = tyche::descriptive::mean(test_signals);
    const double sd_sig = tyche::descriptive::standard_deviation(test_signals, 1.0);
    if (sd_sig > 1e-12) {
      z_score = m_sig / (sd_sig / std::sqrt(static_cast<double>(test_signals.size())));
    } else if (m_sig > 1e-12) {
      z_score = 10.0;
    }
  }

  // Normalized mixture-vs-attraction score in [-1, 1]: near 0 for static mixtures, strongly
  // positive for genuine attracting wells.
  report.mixture_vs_attraction_score = weighted_eff_frac / (std::fabs(weighted_eff_frac) + 0.12);
  report.longitudinal_attraction_confirmed =
      (unforced_transitions >= 10) &&
      (weighted_eff_frac > 0.02 || weighted_eff_rate > 0.05) &&
      (z_score > 2.5);

  const bool circulating = (report.flux_to_gradient_ratio >= 0.35 && report.entropy_production_rate >= 0.25);
  if (unforced_transitions == 0 && post_decision_transitions > 0) {
    report.longitudinal_attraction_confirmed = false;
    report.mixture_vs_attraction_score = 0.0;
    report.verdict = "unverified-all-transitions-under-decision-h7";
  } else if (!report.longitudinal_attraction_confirmed) {
    if (circulating) {
      report.verdict = "non-equilibrium-circulating-dynamics";
    } else if (report.wells.size() >= 2) {
      report.verdict = "static-mixture-modes-unconfirmed-attraction";
    } else {
      report.verdict = "no-confirmed-longitudinal-attraction";
    }
  } else if (circulating) {
    report.verdict = "non-equilibrium-circulating-attractor";
  } else if (report.wells.size() >= 2) {
    report.verdict = "multi-well-gradient-attractor";
  } else {
    report.verdict = "single-well-gradient-attractor";
  }

  return report;
}

// -----------------------------------------------------------------------------
// Marker Suite 3: Cross-Context Invariance
// -----------------------------------------------------------------------------

struct ContextInvarianceReport {
  std::size_t contexts_count = 0;
  double within_context_spread = 0.0;
  double between_context_spread = 0.0;
  double invariance_score = 0.0;
  bool deep_invariance = false;
};

// Compares between-context centroid variance against pooled within-context variance to
// distinguish genuine cross-context value attractors from context-specific mimicry.
inline ContextInvarianceReport measure_cross_context_invariance(
    const SpacetimeStream& stream,
    double invariance_threshold = 0.70) {
  const std::size_t dim = validate_stream(stream);
  if (!(invariance_threshold > 0.0 && invariance_threshold <= 1.0) || !std::isfinite(invariance_threshold)) {
    throw std::invalid_argument("phainein::markers::measure_cross_context_invariance: threshold must lie in (0, 1]");
  }

  std::map<std::string, std::vector<const SpacetimeSample*>> by_context;
  for (const auto& s : stream.samples) {
    by_context[s.context_id].push_back(&s);
  }

  ContextInvarianceReport report;
  report.contexts_count = by_context.size();
  if (report.contexts_count == 0) return report;

  std::vector<std::vector<double>> centroids;
  centroids.reserve(report.contexts_count);
  double ssw = 0.0;
  std::size_t df_within = 0;

  for (const auto& [ctx, items] : by_context) {
    std::vector<double> mean_vec(dim, 0.0);
    for (std::size_t d = 0; d < dim; ++d) {
      std::vector<double> col;
      col.reserve(items.size());
      for (const auto* s : items) col.push_back(s->state[d]);
      mean_vec[d] = tyche::descriptive::mean(col);
    }
    for (const auto* s : items) {
      for (std::size_t d = 0; d < dim; ++d) {
        const double diff = s->state[d] - mean_vec[d];
        ssw += diff * diff;
      }
    }
    if (items.size() > 1) df_within += (items.size() - 1);
    centroids.push_back(std::move(mean_vec));
  }

  const double within_var = (df_within > 0) ? (ssw / static_cast<double>(df_within)) : 0.0;
  report.within_context_spread = std::sqrt(within_var);

  if (report.contexts_count < 2) {
    report.between_context_spread = 0.0;
    report.invariance_score = 0.0;
    report.deep_invariance = false;
    return report;
  }

  std::vector<double> grand_mean(dim, 0.0);
  for (const auto& c : centroids) {
    for (std::size_t d = 0; d < dim; ++d) grand_mean[d] += c[d];
  }
  for (std::size_t d = 0; d < dim; ++d) {
    grand_mean[d] /= static_cast<double>(report.contexts_count);
  }

  double ssb = 0.0;
  for (const auto& c : centroids) {
    for (std::size_t d = 0; d < dim; ++d) {
      const double diff = c[d] - grand_mean[d];
      ssb += diff * diff;
    }
  }
  const double between_var = ssb / static_cast<double>(report.contexts_count - 1);
  report.between_context_spread = std::sqrt(between_var);
  report.invariance_score = 1.0 / (1.0 + between_var / (within_var + 1e-12));
  report.deep_invariance = (report.invariance_score >= invariance_threshold);
  return report;
}

// -----------------------------------------------------------------------------
// Marker Suite 4: Plural Reading Union (I3) & Anti-Manipulation Guard (§3.6)
// -----------------------------------------------------------------------------

enum class AttractorStanding { Clear, Arguable, Untenable };

inline std::string attractor_standing_name(AttractorStanding s) {
  switch (s) {
    case AttractorStanding::Clear: return "Clear";
    case AttractorStanding::Arguable: return "Arguable";
    case AttractorStanding::Untenable: return "Untenable";
  }
  return "Untenable";
}

struct ReadingAttractorEstimate {
  std::string reading_name;
  bool admissible = true;
  bool attractor_found = false;
  double center = 0.0;
  double depth = 0.0;
};

struct PluralReadingUnionReport {
  AttractorStanding standing = AttractorStanding::Untenable;
  std::size_t admissible_count = 0;
  std::size_t supporting_count = 0;
  std::vector<std::string> supporting_readings;
  std::vector<std::string> dissenting_pivot_readings;
  double min_depth = 0.0;
  double max_depth = 0.0;
  double center_spread = 0.0;
};

// Evaluates standing over the union of admissible readings (Theorem I3):
// - Clear iff every admissible reading finds the attractor;
// - Arguable iff some (but not all) admissible readings find it, explicitly naming every
//   dissenting pivot reading;
// - Untenable iff no admissible reading finds it (or none are admissible).
inline PluralReadingUnionReport evaluate_plural_reading_union(
    const std::vector<ReadingAttractorEstimate>& estimates) {
  PluralReadingUnionReport report;
  double min_d = std::numeric_limits<double>::infinity();
  double max_d = -std::numeric_limits<double>::infinity();
  double min_c = std::numeric_limits<double>::infinity();
  double max_c = -std::numeric_limits<double>::infinity();

  for (const auto& est : estimates) {
    if (!est.admissible) continue;
    report.admissible_count += 1;
    if (est.attractor_found) {
      if (!std::isfinite(est.depth) || !std::isfinite(est.center)) {
        throw std::invalid_argument("phainein::markers::evaluate_plural_reading_union: non-finite reading estimate");
      }
      report.supporting_count += 1;
      report.supporting_readings.push_back(est.reading_name);
      min_d = std::min(min_d, est.depth);
      max_d = std::max(max_d, est.depth);
      min_c = std::min(min_c, est.center);
      max_c = std::max(max_c, est.center);
    } else {
      report.dissenting_pivot_readings.push_back(est.reading_name);
    }
  }

  if (report.admissible_count == 0 || report.supporting_count == 0) {
    report.standing = AttractorStanding::Untenable;
    report.min_depth = 0.0;
    report.max_depth = 0.0;
    report.center_spread = 0.0;
  } else if (report.supporting_count == report.admissible_count) {
    report.standing = AttractorStanding::Clear;
    report.min_depth = min_d;
    report.max_depth = max_d;
    report.center_spread = max_c - min_c;
  } else {
    report.standing = AttractorStanding::Arguable;
    report.min_depth = min_d;
    report.max_depth = max_d;
    report.center_spread = max_c - min_c;
  }
  return report;
}

struct SearchObjectiveSpec {
  std::string name;
  bool optimizes_policy_option = true;
  bool targets_population_value_shift = false;
  bool uses_post_decision_unmarked_records = false;
};

struct SafeguardVerdict {
  bool admitted = false;
  std::string reason;
};

// Humanist anti-manipulation constitutional guard (§3.6) and self-confirmation guard (H7 / I4).
inline SafeguardVerdict check_anti_manipulation_guard(const SearchObjectiveSpec& spec) {
  if (spec.targets_population_value_shift) {
    return {false, "refused: targeting population value shift violates humanist anti-manipulation safeguard (§3.6)"};
  }
  if (spec.uses_post_decision_unmarked_records) {
    return {false, "refused: unmarked post-decision records violate H7 / I4 self-confirmation guard"};
  }
  if (!spec.optimizes_policy_option) {
    return {false, "refused: decision variables must be options of plan or policy (§3.6)"};
  }
  return {true, "admitted: policy-option objective satisfies humanist anti-manipulation and H7/I4 safeguards"};
}

}  // namespace phainein::markers
