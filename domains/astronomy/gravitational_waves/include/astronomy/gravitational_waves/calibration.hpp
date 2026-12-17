// Frequency-dependent response in the coordinates of the nominal detector data.
// See calibration.md for sign conventions, the GW170817 example and marginalization.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::gravitational_waves {

class Calibration {
 public:
  Calibration() = default;

  // A positive relative clock delay shifts the detector waveform later.
  explicit Calibration(double clock_seconds) : delay_(clock_seconds) {
    if (!std::isfinite(delay_)) throw std::invalid_argument("invalid detector clock offset");
  }

  Calibration(std::vector<double> hz, std::vector<double> fractional_amplitude,
              std::vector<double> phase_radians, double clock_seconds = 0)
      : Calibration(clock_seconds) {
    for (auto& a : fractional_amplitude) a += 1;
    set_curve(std::move(hz), std::move(fractional_amplitude), std::move(phase_radians));
  }

  // A response ratio R_true/R_nominal corrects measured data. Its reciprocal
  // belongs on the template. Invert the complex response after interpolation.
  static Calibration from_data_correction(std::vector<double> hz, std::vector<double> magnitude,
                                           std::vector<double> phase_radians, double clock_seconds = 0) {
    Calibration out(clock_seconds);
    out.inverse_ = true;
    out.set_curve(std::move(hz), std::move(magnitude), std::move(phase_radians));
    return out;
  }

  // Piecewise linear in log frequency, independently for gain and unwrapped
  // phase. Keeping the delay out of the interpolant preserves its exact slope.
  std::complex<double> operator()(double hz) const {
    if (!(hz >= 0 && std::isfinite(hz))) throw std::invalid_argument("invalid calibration frequency");
    double gain = 1, phase = 0;
    if (!log_hz_.empty()) {
      if (hz < lo_ || hz > hi_) throw std::out_of_range("frequency outside the calibration band");
      const auto x = std::log(hz);
      const auto upper = std::lower_bound(log_hz_.begin() + 1, log_hz_.end(), x);
      const std::size_t j = static_cast<std::size_t>(upper - log_hz_.begin());
      const auto t = (x - log_hz_[j - 1]) / (log_hz_[j] - log_hz_[j - 1]);
      gain = std::lerp(gain_[j - 1], gain_[j], t);
      phase = std::lerp(phase_[j - 1], phase_[j], t);
      if (inverse_) {
        gain = 1 / gain;
        phase = -phase;
      }
    }
    phase = std::fma(-2 * std::numbers::pi, hz * delay_, phase);
    if (!std::isfinite(phase)) throw std::domain_error("nonfinite calibration phase");
    return std::polar(gain, phase);
  }

 private:
  void set_curve(std::vector<double> hz, std::vector<double> gain, std::vector<double> phase) {
    if (hz.size() < 2 || gain.size() != hz.size() || phase.size() != hz.size())
      throw std::invalid_argument("expected at least two matched calibration knots");
    lo_ = hz.front();
    hi_ = hz.back();
    for (std::size_t i = 0; i < hz.size(); ++i) {
      if (!(hz[i] > 0 && std::isfinite(hz[i]) && std::isfinite(phase[i]) &&
            gain[i] > 0 && std::isfinite(gain[i]) && (!inverse_ || std::isfinite(1 / gain[i]))))
        throw std::invalid_argument("expected positive frequency and gain and finite response");
      hz[i] = std::log(hz[i]);
      if (i && !(hz[i] > hz[i - 1])) throw std::invalid_argument("calibration knots must increase in log frequency");
    }
    log_hz_ = std::move(hz);
    gain_ = std::move(gain);
    phase_ = std::move(phase);
  }

  double delay_ = 0, lo_ = 0, hi_ = 0;
  bool inverse_ = false;
  std::vector<double> log_hz_, gain_, phase_;
};

namespace detail {
inline double calibration_weight_scale(std::span<const double> weights) {
  double largest = 0;
  for (double w : weights) {
    if (!(w >= 0 && std::isfinite(w))) throw std::invalid_argument("invalid calibration weight");
    largest = std::max(largest, w);
  }
  if (!(largest > 0)) throw std::invalid_argument("zero calibration prior mass");
  return largest;
}
}  // namespace detail

// One log likelihood per complete response draw. Each draw can describe an
// entire network, preserving correlations between its detectors. Missing
// weights mean equally probable draws. Work in log space even for tiny weights.
inline double calibration_log_marginal(std::span<const double> log_likelihoods,
                                        std::span<const double> weights = {}) {
  if (log_likelihoods.empty() || (!weights.empty() && weights.size() != log_likelihoods.size()))
    throw std::invalid_argument("expected one log likelihood per calibration draw");
  const double scale = weights.empty() ? 1 : detail::calibration_weight_scale(weights);
  const double lower = -std::numeric_limits<double>::infinity();
  double mass = 0, peak = lower, sum = 0;
  for (std::size_t i = 0; i < log_likelihoods.size(); ++i) {
    const double w = weights.empty() ? 1 : weights[i];
    if (w == 0) continue;
    const double value = log_likelihoods[i];
    if (!(std::isfinite(value) || value == lower)) throw std::invalid_argument("invalid calibration log likelihood");
    mass += w / scale;
    if (value == lower) continue;
    const double term = value + (std::log(w) - std::log(scale));
    if (term > peak) {
      sum = sum * std::exp(peak - term) + 1;
      peak = term;
    } else {
      sum += std::exp(term - peak);
    }
  }
  return peak == lower ? lower : peak + std::log(sum / mass);
}

class CalibrationEnsemble {
 public:
  explicit CalibrationEnsemble(std::vector<Calibration> curves, std::vector<double> weights = {})
      : curves_(std::move(curves)), raw_(std::move(weights)) {
    if (curves_.empty() || (!raw_.empty() && raw_.size() != curves_.size()))
      throw std::invalid_argument("expected a nonempty ensemble with one weight per calibration curve");
    if (raw_.empty()) raw_.assign(curves_.size(), 1);
    const double scale = detail::calibration_weight_scale(raw_);
    double mass = 0;
    for (double w : raw_) mass += w / scale;
    for (double w : raw_) weights_.push_back((w / scale) / mass);
  }
  std::span<const Calibration> curves() const { return curves_; }
  std::span<const double> weights() const { return weights_; }

  template <class LogLikelihood>
  double log_marginal(LogLikelihood&& evaluate) const {
    std::vector<double> values(curves_.size());
    for (std::size_t i = 0; i < curves_.size(); ++i)
      if (raw_[i] > 0) values[i] = evaluate(curves_[i]);
    return calibration_log_marginal(values, raw_);
  }

 private:
  std::vector<Calibration> curves_;
  std::vector<double> raw_, weights_;
};

}  // namespace astronomy::gravitational_waves
