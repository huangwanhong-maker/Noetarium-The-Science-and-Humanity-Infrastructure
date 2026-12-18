// Proper image subtraction with known PSFs on a complete periodic tile.
// All arrays are row-major. See README.md for the finite-tile assumptions.
#pragma once

#include "forced.hpp"
#include <calx/transforms/fft_nd.hpp>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::photometry {

namespace detail {
inline std::size_t minus_mod(std::size_t a, std::size_t b, std::size_t length) {
  return a >= b ? a - b : length - (b - a);
}
inline std::size_t lag(Shape shape, std::size_t i, Pixel origin) {
  return minus_mod(i / shape.width, origin.y, shape.height) * shape.width +
         minus_mod(i % shape.width, origin.x, shape.width);
}
inline Image translated(Shape shape, View at_zero, Pixel position) {
  shape.index(position);
  Image out(shape.size());
  for (std::size_t i = 0; i < out.size(); ++i)
    out[i] = at_zero[lag(shape, i, position)];
  return out;
}
} // namespace detail

// Inputs are spatial samples centered at (width/2,height/2), normalized
// internally. The scale converts unit source flux to integrated image signal.
struct Beam {
  View psf;
  double scale, background_variance;
};

struct Difference {
  Image image;                     // Whitened on the retained frequencies under nominal noise.
  Image flux, error, significance; // Single-source science minus reference.
};

struct SubtractionOptions {
  bool remove_constant = true;
  double relative_floor = 1e-10;
};

// A common unit-variance nuisance amplitude multiplies both of these
// signed input-image changes. Different amplitudes must be independent.
struct Perturbation {
  View reference, science;
};

class ProperDifference {
  using Complex = calx::transforms::Complex;
  using Spectrum = std::vector<Complex>;
  struct Filter {
    double variance = 0;
    Spectrum multiplier;
    Image weights; // Flux estimator's input coefficients in lag order.
    Spectrum variance_multiplier;
  };
  Shape shape_;
  Filter ref_, sci_;
  Spectrum response_;
  Image at_zero_, correlation_;
  std::size_t retained_ = 0;
  double information_ = 0;

public:
  ProperDifference(Shape shape, Beam reference, Beam science, SubtractionOptions options = {}) : shape_(shape) {
    const auto n = shape.size();
    if (!(options.relative_floor >= 1e-14 && options.relative_floor < 1) || n > Spectrum().max_size())
      throw std::invalid_argument("photometry: invalid frequency floor or tile size");
    const auto r = transfer(reference), s = transfer(science);
    ref_.variance = detail::positive(reference.background_variance);
    sci_.variance = detail::positive(science.background_variance);
    const double br = std::sqrt(ref_.variance), bs = std::sqrt(sci_.variance);
    const double dc = detail::positive(std::hypot(reference.scale * bs, science.scale * br));
    ref_.multiplier.resize(n);
    sci_.multiplier.resize(n);
    response_.resize(n);
    long double energy = 0;
    bool observable = false;
    constexpr double floor = 64 * std::numeric_limits<double>::epsilon();
    for (std::size_t i = 0; i < n; ++i) {
      const double q = std::hypot(std::abs(r[i]) * bs, std::abs(s[i]) * br);
      if ((i == 0 && options.remove_constant) || q <= dc * options.relative_floor) continue;
      // A channel can carry noise but no source information. Roundoff in
      // its FFT must not be the only apparent overlap of the two passbands.
      if (std::abs(r[i]) > floor * reference.scale && std::abs(s[i]) > floor * science.scale) observable = true;
      sci_.multiplier[i] = r[i] / q;
      ref_.multiplier[i] = -s[i] / q;
      response_[i] = s[i] * sci_.multiplier[i];
      energy += std::norm(response_[i]);
      ++retained_;
    }
    information_ = double(energy / n);
    if (!observable || !(information_ > 0 && std::isfinite(information_) && std::isfinite(1 / information_)))
      throw std::domain_error("photometry: no measurable difference-flux modes");
    at_zero_ = inverse(response_);
    Spectrum corr(n);
    for (std::size_t i = 0; i < n; ++i)
      corr[i] = std::norm(response_[i]) / information_;
    correlation_ = inverse(std::move(corr));
    prepare(ref_);
    prepare(sci_);
  }

  Shape shape() const { return shape_; }
  std::size_t retained_modes() const { return retained_; }
  double nominal_error() const { return 1 / std::sqrt(information_); }
  // Unit differential source on the science image. Positions are integer centers.
  Image response(Pixel position) const { return detail::translated(shape_, at_zero_, position); }
  // Correlation of neighboring flux estimates for nominal white noise.
  double correlation(Pixel a, Pixel b) const {
    shape_.index(b);
    return correlation_[detail::lag(shape_, shape_.index(a), b)];
  }

  // Reproduce the normalized input point source anywhere on the periodic tile.
  static Image point(Shape shape, Beam beam, Pixel position) {
    auto image = normalize(shape, beam);
    return detail::translated(shape, image, position);
  }

  Difference subtract(Pixels reference, Pixels science, std::span<const Perturbation> modes = {}) const {
    const auto n = shape_.size();
    auto d = forward(reference.signal), s = forward(science.signal);
    Spectrum flux(n);
    for (std::size_t i = 0; i < n; ++i) {
      d[i] = sci_.multiplier[i] * s[i] + ref_.multiplier[i] * d[i];
      flux[i] = std::conj(response_[i]) * d[i] / information_;
    }
    Difference out{inverse(std::move(d)), inverse(std::move(flux)), Image(n, nominal_error()), Image(n)};
    if (!science.variance.empty() || !reference.variance.empty()) {
      Spectrum sum(n);
      add_variance(sum, ref_, reference.variance);
      add_variance(sum, sci_, science.variance);
      const auto variance = inverse(std::move(sum));
      for (std::size_t i = 0; i < n; ++i)
        out.error[i] = std::sqrt(detail::positive(variance[i]));
    }
    for (const auto& mode : modes) {
      auto r = forward(mode.reference), s_mode = forward(mode.science);
      for (std::size_t i = 0; i < n; ++i) {
        const auto delta = ref_.multiplier[i] * r[i] + sci_.multiplier[i] * s_mode[i];
        r[i] = std::conj(response_[i]) * delta / information_;
      }
      const auto change = inverse(std::move(r));
      for (std::size_t i = 0; i < n; ++i)
        out.error[i] = std::hypot(out.error[i], change[i]);
    }
    detail::check(out.error, n);
    for (std::size_t i = 0; i < n; ++i)
      out.significance[i] = out.flux[i] / out.error[i];
    detail::check(out.significance, n);
    return out;
  }

  // Fit all specified changes simultaneously. For nonuniform input noise
  // propagate the original two sets of linear weights through the joint fit.
  Estimates deblend(Pixels reference, Pixels science, std::span<const Pixel> positions,
                    std::span<const Perturbation> modes = {}, double rank_tolerance = 1e-10) const {
    const auto n = shape_.size(), k = positions.size();
    if (!k || k > retained_) throw std::invalid_argument("photometry: invalid source count");
    detail::allocation(n, k);
    auto maps = subtract(reference, science);
    std::vector<Image> profiles;
    profiles.reserve(k);
    for (auto p : positions)
      profiles.push_back(response(p));
    const Image unit(n, 1.);
    auto fit = fit_scene(shape_, {maps.image, unit}, profiles, Sky::none, nullptr, rank_tolerance);
    if (reference.variance.empty() && science.variance.empty() && modes.empty()) return fit.parameters;
    for (const auto& mode : modes) {
      detail::check(mode.reference, n);
      detail::check(mode.science, n);
    }
    // Multiply the single-source estimator weights by the inverse normalized
    // Gram matrix. Accumulating outer products avoids subtracting large
    // nearly equal entries of a covariance when positions nearly coincide.
    auto mix = fit.parameters.covariance;
    for (auto& x : mix.a)
      x *= information_;
    Matrix covariance(k);
    Image ref_weight(k), sci_weight(k);
    std::vector<Image> changes(modes.size(), Image(k));
    auto outer = [&](View v, double variance) {
      for (std::size_t i = 0; i < k; ++i)
        for (std::size_t j = 0; j <= i; ++j)
          covariance(i, j) += v[i] * v[j] * variance;
    };
    for (std::size_t m = 0; m < n; ++m) {
      const Pixel input{m % shape_.width, m / shape_.width};
      std::fill(ref_weight.begin(), ref_weight.end(), 0.);
      std::fill(sci_weight.begin(), sci_weight.end(), 0.);
      for (std::size_t j = 0; j < k; ++j) {
        const auto lag = detail::lag(shape_, shape_.index(positions[j]), input);
        for (std::size_t i = 0; i < k; ++i) {
          ref_weight[i] += mix(i, j) * ref_.weights[lag];
          sci_weight[i] += mix(i, j) * sci_.weights[lag];
        }
      }
      outer(ref_weight, reference.variance.empty() ? ref_.variance : reference.variance[m]);
      outer(sci_weight, science.variance.empty() ? sci_.variance : science.variance[m]);
      for (std::size_t j = 0; j < modes.size(); ++j)
        for (std::size_t i = 0; i < k; ++i)
          changes[j][i] += ref_weight[i] * modes[j].reference[m] + sci_weight[i] * modes[j].science[m];
    }
    for (const auto& change : changes)
      outer(change, 1.);
    detail::check(covariance.a, k * k);
    for (std::size_t i = 0; i < k; ++i) {
      detail::positive(covariance(i, i));
      for (std::size_t j = 0; j < i; ++j)
        covariance(j, i) = covariance(i, j);
    }
    fit.parameters.covariance = std::move(covariance);
    return fit.parameters;
  }

private:
  static Image normalize(Shape shape, Beam beam) {
    const auto n = shape.size();
    detail::positive(beam.scale);
    detail::check(beam.psf, n);
    long double sum = 0;
    for (double x : beam.psf) {
      if (x < 0) throw std::invalid_argument("photometry: negative PSF response");
      sum += x;
    }
    if (!(sum > 0 && std::isfinite(sum))) throw std::invalid_argument("photometry: invalid PSF normalization");
    const auto center = shape.center();
    Image zero(n);
    for (std::size_t i = 0; i < n; ++i)
      zero[detail::lag(shape, i, center)] = double(beam.psf[i] / sum * beam.scale);
    return zero;
  }
  Spectrum transfer(Beam beam) const {
    const auto values = normalize(shape_, beam);
    return forward(values);
  }
  Spectrum forward(View values) const {
    detail::check(values, shape_.size());
    Spectrum a(values.begin(), values.end());
    calx::transforms::fft_nd(a, {shape_.height, shape_.width});
    // Enforce Hermitian pairs before any mode selection or division.
    for (std::size_t i = 0; i < a.size(); ++i) {
      const auto j = detail::lag(shape_, 0, {i % shape_.width, i / shape_.width});
      if (i > j) continue;
      a[i] = .5 * a[i] + .5 * std::conj(a[j]);
      a[j] = std::conj(a[i]);
      if (!std::isfinite(std::abs(a[i]))) throw std::overflow_error("photometry: nonfinite Fourier mode");
    }
    return a;
  }
  Image inverse(Spectrum x) const {
    calx::transforms::fft_nd(x, {shape_.height, shape_.width}, true);
    Image result(x.size());
    for (std::size_t i = 0; i < x.size(); ++i)
      result[i] = x[i].real();
    detail::check(result, x.size());
    return result;
  }
  void prepare(Filter& filter) const {
    const auto n = shape_.size();
    Spectrum k(n);
    for (std::size_t i = 0; i < n; ++i)
      k[i] = std::conj(response_[i]) * filter.multiplier[i] / information_;
    filter.weights = inverse(std::move(k));
    auto squared = filter.weights;
    for (auto& x : squared)
      x *= x;
    filter.variance_multiplier = forward(squared);
  }
  void add_variance(Spectrum& sum, const Filter& filter, View variance) const {
    if (variance.empty()) {
      sum[0] += filter.variance_multiplier[0] * (filter.variance * shape_.size());
      return;
    }
    for (double v : variance)
      detail::positive(v);
    auto x = forward(variance);
    for (std::size_t i = 0; i < sum.size(); ++i)
      sum[i] += x[i] * filter.variance_multiplier[i];
  }
};

} // namespace astronomy::photometry
