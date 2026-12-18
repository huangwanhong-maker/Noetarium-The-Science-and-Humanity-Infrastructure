// Geometric/time support and diagnostics for aggregating satellite
// observations. Supply footprint intersections in common area units.
#pragma once

#include "columns.hpp"

#include <cstdint>
#include <optional>

namespace air_quality::retrieval {
struct Footprint {
  std::int64_t instant = 0;       // seconds on a common timeline
  double area = 0., overlap = 0.; // full area and area inside the study polygon
  std::optional<double> quality;  // unpacked, [0,1]
  bool complete = true;           // valid required fields and retrieval flags
};
struct Screen {
  std::int64_t begin = 0, end = 0;
  double above = 0.;            // strict lower bound on quality
  double minimum_fraction = 0.; // minimum fraction of footprint in polygon
};
struct Selection {
  std::size_t in_window = 0, intersecting = 0, sufficient = 0, quality_pass = 0;
  double available_area = 0., used_area = 0.; // sampled areas with multiplicity
  std::vector<std::size_t> indices;
  Values weights; // normalized overlap among selected footprints
  std::optional<double> retained_fraction() const {
    if (available_area == 0) return {};
    return used_area / available_area;
  }
  double effective_count() const { return 1. / detail::dot(weights, weights); }
};

inline Selection screen(std::span<const Footprint> observations, Screen filter) {
  detail::require(filter.begin < filter.end && filter.above >= 0 && filter.above <= 1 && filter.minimum_fraction >= 0 &&
                      filter.minimum_fraction <= 1,
                  "retrieval: invalid screen");
  Selection out;
  long double available = 0, used = 0;
  for (std::size_t i = 0; i < observations.size(); ++i) {
    const auto& f = observations[i];
    detail::require(detail::positive(f.area) && f.overlap >= 0 && f.overlap <= f.area &&
                        (!f.quality || (*f.quality >= 0 && *f.quality <= 1)),
                    "retrieval: malformed footprint");
    if (f.instant < filter.begin || f.instant >= filter.end) continue;
    ++out.in_window;
    if (f.overlap == 0) continue;
    ++out.intersecting;
    available += f.overlap;
    if (f.overlap / f.area < filter.minimum_fraction) continue;
    ++out.sufficient;
    if (!f.quality || *f.quality <= filter.above) continue;
    ++out.quality_pass;
    if (!f.complete) continue;
    out.indices.push_back(i);
    out.weights.push_back(f.overlap);
    used += f.overlap;
  }
  out.available_area = detail::number(available);
  out.used_area = detail::number(used);
  for (auto& w : out.weights)
    w = detail::number(w / used);
  return out;
}

struct Pair {
  Column op;
  Values model;
};
struct Aggregation {
  Column mean_operator;
  Values mean_model;
  double mean_prediction = 0.;    // apply each operator to its own profile first
  double prediction_of_mean = 0.; // apply mean operator to the mean profile
  Values covariance;              // weighted population covariance by layer
};

// Map every pair to one common state representation before calling.
// Both the prior-dependent offsets and the sensitivities can differ.
inline Aggregation aggregate(std::span<const Pair> pairs, View weights) {
  detail::check(weights, pairs.size());
  const auto n = pairs.front().model.size();
  const auto total = detail::sum(weights);
  detail::require(total > 0, "retrieval: positive total weight required");
  std::vector<long double> kernel(n), model(n), cov(n);
  long double offset = 0, prediction = 0;
  for (std::size_t i = 0; i < pairs.size(); ++i) {
    detail::require(weights[i] >= 0, "retrieval: negative weight");
    const auto w = static_cast<long double>(weights[i]) / total;
    const auto& pair = pairs[i];
    detail::check(pair.model, n);
    prediction += w * pair.op(pair.model);
    offset += w * pair.op.offset;
    for (std::size_t j = 0; j < n; ++j) {
      kernel[j] += w * pair.op.row[j];
      model[j] += w * pair.model[j];
    }
  }
  for (std::size_t i = 0; i < pairs.size(); ++i) {
    const auto w = static_cast<long double>(weights[i]) / total;
    for (std::size_t j = 0; j < n; ++j)
      cov[j] += w * (pairs[i].op.row[j] - kernel[j]) * (pairs[i].model[j] - model[j]);
  }
  Aggregation result;
  result.mean_operator.offset = detail::number(offset);
  for (std::size_t j = 0; j < n; ++j) {
    result.mean_operator.row.push_back(detail::number(kernel[j]));
    result.mean_model.push_back(detail::number(model[j]));
    result.covariance.push_back(detail::number(cov[j]));
  }
  result.mean_prediction = detail::number(prediction);
  result.prediction_of_mean = result.mean_operator(result.mean_model);
  return result;
}
} // namespace air_quality::retrieval
