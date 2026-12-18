// LakeSP Version D quality screening and track-aware gauge calibration.
// All heights are in m, areas in km², timestamps in UTC seconds since 1970.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::altimetry {
namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline double checked(long double value) {
  if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max())
    throw std::overflow_error("altimetry: nonfinite result");
  return static_cast<double>(value);
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }
} // namespace detail

struct Observation {
  std::int64_t time;
  int track; // caller's unique repeat-track identifier within this product
  double height, height_sd, area, area_sd;
};
struct Flags {
  int quality, crossover, ice, partial;
};
struct Pair {
  Observation lake;
  std::int64_t gauge_time;
  double stage; // stable local datum
};
struct Match {
  Pair pair;
  Flags flags;
};
struct Policy {
  std::int64_t maximum_gap = 3600;
  bool accept_suspect = false;
  bool accept_partial = false; // level-only analysis
};
enum class Status { kept, duplicate, invalid, time_gap, quality, crossover, ice, partial };
struct Audit {
  std::vector<Status> status; // input order
  std::vector<Pair> selected; // chronological
  std::size_t count(Status s) const { return std::count(status.begin(), status.end(), s); }
};
namespace detail {
inline bool valid(const Observation& x) {
  return x.time >= 0 && x.track >= 0 && std::isfinite(x.height) && positive(x.height_sd) && positive(x.area) &&
         nonnegative(x.area_sd);
}
inline bool valid(const Pair& p) { return valid(p.lake) && p.gauge_time >= 0 && std::isfinite(p.stage); }
inline std::int64_t gap(const Pair& p) { return std::abs(p.lake.time - p.gauge_time); }
inline auto key(const Observation& x) { return std::pair{x.time, x.track}; }
} // namespace detail

// Input must refer to ONE lake, one gauge and one product version. Omit all
// copies of a repeated overflight, including conflicts in the paired stage.
inline Audit screen(std::span<const Match> rows, Policy policy = {}) {
  detail::require(policy.maximum_gap >= 0, "altimetry: negative pairing window");
  std::map<std::pair<std::int64_t, int>, std::size_t> copies;
  for (const auto& row : rows)
    ++copies[detail::key(row.pair.lake)];
  Audit out;
  for (const auto& row : rows) {
    const auto& p = row.pair;
    auto f = row.flags;
    Status s = Status::kept;
    if (copies.at(detail::key(p.lake)) != 1)
      s = Status::duplicate;
    else if (!detail::valid(p))
      s = Status::invalid;
    else if (detail::gap(p) > policy.maximum_gap)
      s = Status::time_gap;
    else if (f.quality != 0 && !(policy.accept_suspect && f.quality == 1))
      s = Status::quality;
    else if (f.crossover != 0)
      s = Status::crossover;
    else if (f.ice != 0)
      s = Status::ice;
    else if (f.partial != 0 && !(policy.accept_partial && f.partial == 1))
      s = Status::partial;
    out.status.push_back(s);
    if (s == Status::kept) out.selected.push_back(p);
  }
  std::sort(out.selected.begin(), out.selected.end(),
            [](const Pair& a, const Pair& b) { return detail::key(a.lake) < detail::key(b.lake); });
  return out;
}

struct Noise {
  double floor;           // independent per-overflight scatter, m
  double track_sd;        // SD of repeat-track effect, m. Zero gives a shared offset.
  double huber;           // standardized clipping threshold, +infinity for GLS
  double timing_rate = 0; // SD per day of timestamp mismatch
};
struct Effect {
  double shift;     // additional track offset
  double remaining; // sensitivity of total correction to shared offset
  double variance;  // conditional on shared offset
};
struct Calibration {
  Noise noise;
  std::int64_t last_time; // latest input, satellite or gauge
  double offset, variance;
  std::map<int, Effect> tracks;
  std::size_t clipped;
  Effect effect(int track) const {
    detail::require(track >= 0, "altimetry: invalid track");
    auto i = tracks.find(track);
    return i == tracks.end() ? Effect{0, 1, detail::checked(noise.track_sd * noise.track_sd)} : i->second;
  }
  double bias(int track) const { return detail::checked(offset + effect(track).shift); }
  double covariance(int i, int j) const {
    const auto a = effect(i), b = effect(j);
    return detail::checked(a.remaining * b.remaining * variance + (i == j ? a.variance : 0.));
  }
};
namespace detail {
inline void verify(Noise model) {
  require(nonnegative(model.floor) && nonnegative(model.track_sd) && model.huber > 0 && nonnegative(model.timing_rate),
          "altimetry: invalid calibration noise");
}
inline double sigma(Noise n, double sd, double seconds) {
  return checked(std::hypot(sd, n.floor, n.timing_rate * (seconds / 86400.)));
}
struct Residual {
  long double difference, sd;
};
struct Profile {
  long double bias, score;
};
// Conditional on the shared intercept, each track has a monotone score
// equation b = tau² sum psi((d-a-b)/sd)/sd with a finite root bracket.
inline Profile track_profile(std::span<const Residual> data, long double intercept, long double tau2, long double clip) {
  long double lo = 0, hi = 0;
  for (auto r : data) {
    lo = std::min(lo, r.difference - intercept);
    hi = std::max(hi, r.difference - intercept);
  }
  auto score = [&](long double b) {
    long double value = 0;
    for (auto r : data)
      value += std::clamp((r.difference - intercept - b) / r.sd, -clip, clip) / r.sd;
    return value;
  };
  const auto at_zero = score(0);
  if (tau2 == 0 || at_zero == 0) return {0, at_zero};
  if (std::isinf(clip)) {
    long double precision = 0;
    for (auto r : data)
      precision += 1.L / r.sd / r.sd;
    const auto value = at_zero / (1 + tau2 * precision);
    return {tau2 * value, value};
  }
  // Bound the root using monotonicity, including a near-zero prior SD.
  if (at_zero > 0) {
    lo = 0;
    hi = std::min(hi, tau2 * at_zero);
  } else {
    lo = std::max(lo, tau2 * at_zero);
    hi = 0;
  }
  while (lo < hi) {
    auto mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) break;
    const auto grad = score(mid) - mid / tau2;
    if (grad == 0) return {mid, mid / tau2};
    if (grad > 0)
      lo = mid;
    else
      hi = mid;
  }
  const auto b = std::midpoint(lo, hi);
  return {b, b / tau2};
}
} // namespace detail

// Minimize the sum of standardized Huber losses plus the Gaussian track
// penalty. Freeze robust weights at the solution for a working covariance.
inline Calibration calibrate(std::span<const Pair> training, Noise model) {
  detail::verify(model);
  detail::require(!training.empty(), "altimetry: empty calibration");
  std::map<int, std::vector<detail::Residual>> groups;
  std::set<std::pair<std::int64_t, int>> keys;
  std::int64_t latest = 0;
  for (const auto& pair : training) {
    const auto& x = pair.lake;
    detail::require(detail::valid(pair) && keys.insert(detail::key(x)).second, "altimetry: invalid or duplicate match");
    latest = std::max({latest, x.time, pair.gauge_time});
    groups[x.track].push_back({detail::checked(static_cast<long double>(x.height) - pair.stage),
                               detail::sigma(model, x.height_sd, detail::gap(pair))});
  }
  long double lo = groups.begin()->second.front().difference, hi = lo;
  for (const auto& group : groups)
    for (auto r : group.second) {
      lo = std::min(lo, r.difference);
      hi = std::max(hi, r.difference);
    }
  const long double tau2 = static_cast<long double>(model.track_sd) * model.track_sd;
  detail::checked(tau2);
  // Stop at adjacent representable values. A fixed iteration count
  // can fail when a single gross outlier spans many orders of magnitude.
  while (lo < hi) {
    const auto mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) break;
    long double score = 0;
    for (const auto& group : groups)
      score += detail::track_profile(group.second, mid, tau2, model.huber).score;
    if (score == 0) {
      lo = hi = mid;
      break;
    }
    if (score > 0)
      lo = mid;
    else
      hi = mid;
  }
  const auto a = std::midpoint(lo, hi);
  Calibration out{model, latest, detail::checked(a), 0, {}, 0};
  long double precision = 0;
  std::size_t interior = 0;
  for (const auto& [id, data] : groups) {
    const auto b = detail::track_profile(data, a, tau2, model.huber).bias;
    long double total = 0;
    for (auto r : data) {
      const auto u = std::abs((r.difference - a - b) / r.sd);
      const auto w = u > model.huber ? model.huber / u : 1.L;
      total += w / r.sd / r.sd;
      out.clipped += u > model.huber;
      interior += u < model.huber;
    }
    const auto remain = 1 / (1 + total * tau2);
    precision += total * remain;
    out.tracks.emplace(id, Effect{detail::checked(b), detail::checked(remain), detail::checked(tau2 * remain)});
  }
  detail::require(interior > 0 && precision > 0, "altimetry: no strictly quadratic residual identifies the shared offset");
  out.variance = detail::checked(1 / precision);
  return out;
}

struct Prediction {
  double stage, sd;
};
// Predicted gauge-equivalent height at a later overflight. Include time
// mismatch only for comparisons with an observation at another instant.
inline Prediction predict(const Calibration& fit, const Observation& x, double mismatch_seconds = 0) {
  detail::verify(fit.noise);
  detail::require(detail::valid(x) && x.time > fit.last_time && detail::nonnegative(mismatch_seconds),
                  "altimetry: invalid or overlapping prediction");
  const auto var = fit.covariance(x.track, x.track);
  detail::require(detail::nonnegative(var), "altimetry: invalid working covariance");
  const auto sigma = detail::sigma(fit.noise, x.height_sd, mismatch_seconds);
  return {detail::checked(x.height - fit.bias(x.track)), detail::checked(std::hypot(sigma, std::sqrt(var)))};
}

struct Validation {
  std::size_t observations = 0, unseen = 0, covered = 0;
  double rmse = 0, mae = 0, bias = 0;
};
inline Validation evaluate(const Calibration& fit, std::span<const Pair> later, double multiple = 1.96) {
  detail::require(!later.empty() && detail::positive(multiple), "altimetry: invalid validation sample");
  std::set<std::pair<std::int64_t, int>> unique;
  Validation out;
  long double sum = 0, squares = 0, absolute = 0;
  for (const auto& p : later) {
    detail::require(detail::valid(p) && p.gauge_time > fit.last_time && unique.insert(detail::key(p.lake)).second,
                    "altimetry: overlapping, invalid or duplicate gauge pair");
    auto level = predict(fit, p.lake, detail::gap(p));
    const long double error = static_cast<long double>(level.stage) - p.stage;
    sum += error;
    squares += error * error;
    absolute += std::abs(error);
    out.covered += std::abs(error) <= multiple * level.sd;
    out.unseen += !fit.tracks.contains(p.lake.track);
    ++out.observations;
  }
  out.rmse = detail::checked(std::sqrt(squares / out.observations));
  out.mae = detail::checked(absolute / out.observations);
  out.bias = detail::checked(sum / out.observations);
  return out;
}

// One row per independent lake, both models tested at the same overpasses.
struct LakeScores {
  std::size_t observations;
  double baseline_rmse, candidate_rmse;
};
enum class Weight { overpass, lake };
struct Comparison {
  double baseline, candidate, difference, jackknife_se;
  std::size_t improved;
};
inline Comparison compare(std::span<const LakeScores> lakes, Weight by = Weight::overpass) {
  detail::require(lakes.size() >= 2 && (by == Weight::overpass || by == Weight::lake), "altimetry: need multiple lakes");
  struct Sums {
    long double mass = 0, a = 0, b = 0;
    Sums operator+(const Sums& other) const { return {mass + other.mass, a + other.a, b + other.b}; }
  };
  auto contribution = [by](LakeScores s) {
    const long double w = by == Weight::overpass ? s.observations : 1;
    return Sums{w, w * s.baseline_rmse * s.baseline_rmse, w * s.candidate_rmse * s.candidate_rmse};
  };
  // Prefix and suffix sums keep the leave-one-out result accurate even
  // if one group accounts for nearly all of the squared error.
  std::vector<Sums> suffix(lakes.size() + 1);
  std::size_t improved = 0;
  for (std::size_t j = lakes.size(); j-- > 0;) {
    auto x = lakes[j];
    detail::require(x.observations > 0 && detail::nonnegative(x.baseline_rmse) && detail::nonnegative(x.candidate_rmse),
                    "altimetry: invalid paired scores");
    suffix[j] = suffix[j + 1] + contribution(x);
    improved += x.candidate_rmse < x.baseline_rmse;
  }
  const auto a = std::sqrt(suffix[0].a / suffix[0].mass), b = std::sqrt(suffix[0].b / suffix[0].mass);
  Sums prefix;
  long double mean = 0, ss = 0;
  for (std::size_t j = 0; j < lakes.size(); ++j) {
    auto s = prefix + suffix[j + 1];
    const auto value = std::sqrt(s.b / s.mass) - std::sqrt(s.a / s.mass);
    const auto d = value - mean;
    mean += d / (j + 1);
    ss += d * (value - mean);
    prefix = prefix + contribution(lakes[j]);
  }
  return {detail::checked(a), detail::checked(b), detail::checked(b - a),
          detail::checked(std::sqrt(ss * (lakes.size() - 1) / lakes.size())), improved};
}
} // namespace geography::altimetry
