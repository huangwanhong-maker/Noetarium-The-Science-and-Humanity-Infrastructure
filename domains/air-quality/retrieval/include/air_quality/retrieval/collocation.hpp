// Apply one satellite column operator to a time-varying gridded model.
// Interpolate amounts *after* remapping each snapshot to the target
// pressure grid. Retain the rows on the original grids for uncertainty.
#pragma once

#include "footprints.hpp"

#include <map>

namespace air_quality::retrieval {

struct Snapshot {
  std::size_t cell; // same spatial support at both ends of a time bracket
  std::int64_t instant;
  Grid pressure;
};
struct Field {
  std::span<const Snapshot> snapshots;
  std::span<const Values> partial; // partial columns for each snapshot
};
struct Piece {
  std::size_t before, after; // indices in the field, identical for exact time
  double area;               // disjoint model-cell intersection with the full footprint
};

// An affine form on a fixed set of uniquely indexed model snapshots.
// Keep time, pressure and geometry unchanged when reusing this operator.
struct ModelColumn {
  double offset = 0.;
  std::map<std::size_t, Values> rows;

  double response(std::span<const Values> perturbation) const {
    detail::require(!rows.empty(), "retrieval: missing model sensitivities");
    long double value = 0;
    for (const auto& [index, row] : rows) {
      detail::require(index < perturbation.size(), "retrieval: unknown model snapshot");
      value += detail::dot(row, perturbation[index]);
    }
    return detail::number(value);
  }
  double operator()(std::span<const Values> partial) const {
    return detail::number(static_cast<long double>(offset) + response(partial));
  }
  // Independent across snapshots. Patterns within an Errors object
  // are local to that snapshot. Use response(mode)^2 for a mode shared
  // across snapshots, adding the variance once for that entire mode.
  double variance(std::span<const Errors> local) const {
    detail::require(!rows.empty(), "retrieval: missing model sensitivities");
    long double value = 0;
    for (const auto& [index, row] : rows) {
      detail::require(index < local.size(), "retrieval: missing model uncertainty");
      value += local[index].variance(row);
    }
    return detail::number(value);
  }
};
struct Matchup {
  Values partial, added; // averaged profile and its fixed fill contribution
  double omitted = 0.;   // weighted source amount outside target pressure support
  double prediction = 0.;
  ModelColumn op;
};

namespace detail {
inline void accumulate(Values& total, View portion, long double weight) {
  if (total.empty()) total.resize(portion.size());
  check(portion, total.size());
  for (std::size_t j = 0; j < total.size(); ++j)
    total[j] = number(total[j] + weight * portion[j]);
}
inline std::uint64_t age(std::int64_t later, std::int64_t earlier) {
  // Unsigned subtraction also covers a bracket crossing t=0.
  return static_cast<std::uint64_t>(later) - static_cast<std::uint64_t>(earlier);
}
} // namespace detail

// The instrument samples the full footprint even when the reporting
// region clips it. All snapshots must bracket the acquisition within
// max_age seconds. No horizontal renormalization over missing support.
inline Matchup collocate(const Footprint& footprint, const Grid& target, const Column& op, Field field,
                         std::span<const Piece> pieces, std::int64_t max_age, View background = {}) {
  detail::require(detail::positive(footprint.area) && max_age >= 0 && !pieces.empty() &&
                      field.snapshots.size() == field.partial.size(),
                  "retrieval: invalid model collocation");
  detail::check(op.row, target.layers());
  long double area = 0;
  for (const auto& p : pieces) {
    detail::require(detail::positive(p.area) && p.before < field.snapshots.size() && p.after < field.snapshots.size(),
                    "retrieval: invalid model intersection");
    area += p.area;
  }
  detail::require(std::abs(area - footprint.area) <= 1.e-10L * footprint.area,
                  "retrieval: model must cover the full footprint");
  std::map<std::size_t, long double> weights;
  const auto t = footprint.instant;
  for (const auto& p : pieces) {
    const auto& a = field.snapshots[p.before];
    const auto& b = field.snapshots[p.after];
    const auto fraction = p.area / area;
    if (p.before == p.after) {
      detail::require(a.instant == t, "retrieval: single snapshot must coincide with observation");
      weights[p.before] += fraction;
    } else {
      detail::require(a.cell == b.cell && a.instant < t && t < b.instant, "retrieval: invalid time bracket for cell");
      const auto u = detail::age(t, a.instant), v = detail::age(b.instant, t);
      detail::require(std::max(u, v) <= static_cast<std::uint64_t>(max_age), "retrieval: model times too distant");
      const auto length = static_cast<long double>(u) + v;
      weights[p.before] += fraction * v / length;
      weights[p.after] += fraction * u / length;
    }
  }
  Matchup out;
  long double omitted = 0;
  for (const auto& [i, w] : weights) {
    const Overlap map(field.snapshots[i].pressure, target);
    const auto matched = map.apply(field.partial[i], background);
    detail::accumulate(out.partial, matched.partial, w);
    detail::accumulate(out.added, matched.added, w);
    omitted += w * matched.omitted;
    detail::accumulate(out.op.rows[i], map.pullback(op.row), w);
  }
  out.omitted = detail::number(omitted);
  out.prediction = op(out.partial);
  out.op.offset = op(out.added);
  return out;
}

// General linear combination, including signed differences. For a mean
// pass normalized weights such as those from screen(). Merge each shared
// snapshot before propagating any errors.
inline ModelColumn combine(std::span<const Matchup> matches, View weights) {
  detail::check(weights, matches.size());
  ModelColumn out;
  long double offset = 0;
  for (std::size_t i = 0; i < matches.size(); ++i) {
    const auto& op = matches[i].op;
    detail::require(!op.rows.empty(), "retrieval: missing matchup");
    const auto w = static_cast<long double>(weights[i]);
    offset += w * op.offset;
    for (const auto& [j, row] : op.rows)
      detail::accumulate(out.rows[j], row, w);
  }
  out.offset = detail::number(offset);
  return out;
}
} // namespace air_quality::retrieval
