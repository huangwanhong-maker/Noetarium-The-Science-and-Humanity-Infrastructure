// Column observation operators and DOAS air mass factor changes.
// Keep all slant, vertical and partial amounts in the same units.
#pragma once

#include "pressure.hpp"

namespace air_quality::retrieval {

// Independent errors plus optional shared error patterns. Pattern values
// are signed one-standard-deviation changes for independent latent modes.
struct Errors {
  Values independent_sd;
  std::vector<Values> shared = {};
  double variance(View weights) const {
    detail::check(independent_sd, weights.size());
    detail::check(weights, independent_sd.size());
    long double result = 0;
    for (std::size_t i = 0; i < weights.size(); ++i) {
      detail::require(independent_sd[i] >= 0, "retrieval: negative uncertainty");
      const auto term = static_cast<long double>(weights[i]) * independent_sd[i];
      result += term * term;
    }
    for (const auto& mode : shared) {
      const auto v = static_cast<long double>(detail::dot(mode, weights));
      result += v * v;
    }
    return detail::number(result);
  }
};

// A linearized column retrieval, y(x)=prior_column + a.(x-prior).
// Include pressure weights in the row when the state is a mixing ratio.
struct Column {
  Values row;
  double offset = 0.;
  static Column affine(double prior_column, View prior, View sensitivity) {
    return {{sensitivity.begin(), sensitivity.end()},
            detail::number(static_cast<long double>(prior_column) - detail::dot(sensitivity, prior))};
  }
  double operator()(View profile) const {
    return detail::number(static_cast<long double>(offset) + detail::dot(row, profile));
  }
  // Compose with a vertical remapping. A fixed background adds an offset.
  Column on_source(const Overlap& map, View background = {}) const {
    const auto blank = map.apply(Values(map.source_fraction().size()), background);
    return {map.pullback(row), (*this)(blank.partial)};
  }
};

// Subtract the fitted across-track stripe and the stratospheric slant.
// Keep negative noisy vertical estimates, including during aggregation.
inline double separate(double fitted_slant, double stripe, double stratospheric_vertical, double stratospheric_amf,
                       double tropospheric_amf) {
  detail::require(detail::positive(stratospheric_amf) && detail::positive(tropospheric_amf),
                  "retrieval: invalid air mass factor");
  return detail::number((static_cast<long double>(fitted_slant) - stripe -
                         static_cast<long double>(stratospheric_vertical) * stratospheric_amf) /
                        tropospheric_amf);
}

struct Replacement {
  double air_mass_factor = 0.;
  double factor = 0.; // multiply the original observation by this factor
  double vertical = 0.;
};
inline Replacement replace_amf(double vertical, double original, double replacement) {
  detail::require(std::isfinite(vertical) && detail::positive(original) && detail::positive(replacement),
                  "retrieval: invalid column or air mass factor");
  const auto factor = detail::number(static_cast<long double>(original) / replacement);
  detail::require(factor > 0, "retrieval: air mass ratio underflow");
  return {replacement, factor, detail::number(static_cast<long double>(vertical) * factor)};
}

struct Comparison {
  double model = 0.;     // tropospheric sum without the kernel
  double simulated = 0.; // model seen by the original retrieval
  Replacement adjusted;
  Values gradient; // d(adjusted vertical)/d(model partial), original kernel fixed
};

class Troposphere {
  Column op_;
  double amf_;
  std::size_t top_;

public:
  // The highest tropospheric layer is a zero-based inclusive index,
  // counting from the surface. The supplied row is for the total column.
  Troposphere(View total_kernel, double total_amf, double tropospheric_amf, std::size_t highest)
      : amf_(tropospheric_amf), top_(highest) {
    detail::check(total_kernel, total_kernel.size());
    detail::require(top_ < total_kernel.size() && detail::positive(total_amf) && detail::positive(amf_),
                    "retrieval: invalid tropopause or air mass factor");
    op_.row.resize(total_kernel.size());
    for (std::size_t i = 0; i <= top_; ++i)
      op_.row[i] = detail::number(static_cast<long double>(total_kernel[i]) * total_amf / amf_);
  }
  const Column& observation() const { return op_; }
  std::size_t highest() const { return top_; }

  // Replace only the assumed profile shape. The residual slant column,
  // geometry, stratosphere and optical properties are unchanged.
  Comparison compare(double retrieved, View partial) const {
    detail::check(partial, op_.row.size());
    for (double v : partial)
      detail::require(v >= 0, "retrieval: a physical prior requires nonnegative partial columns");
    Comparison out;
    out.model = detail::sum(partial.first(top_ + 1));
    out.simulated = op_(partial);
    detail::require(out.model > 0 && out.simulated > 0, "retrieval: profile cannot define a positive air mass factor");
    const auto next = detail::number(static_cast<long double>(amf_) * out.simulated / out.model);
    out.adjusted = replace_amf(retrieved, amf_, next);
    out.gradient.resize(partial.size());
    for (std::size_t i = 0; i <= top_; ++i)
      out.gradient[i] =
          detail::number((retrieved - static_cast<long double>(out.adjusted.vertical) * op_.row[i]) / out.simulated);
    return out;
  }
};
} // namespace air_quality::retrieval
