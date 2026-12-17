// Restricted TaylorF2 inspiral. Detector-frame solar masses, Hz and Mpc.
// See tides.md for the conventions, literature, cut and independent validation.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>

#include <astronomy/gravitational_waves/coalescence.hpp>

namespace astronomy::gravitational_waves {

// The 2025 correction changes the coefficient of v^14 only.
enum class TidalSeries { leading_5pn, through_6pn, corrected_75pn, lalsuite_8_0_2 };

class TaylorF2 {
 public:
  // lambda_i is dimensionless. Q_i = -kappa_i m_i^3 spin_i^2 in G = c = 1.
  // kappa defaults to Kerr. Supply the stellar value separately for spinning stars.
  TaylorF2(double m1, double m2, double spin1 = 0, double spin2 = 0,
           double lambda1 = 0, double lambda2 = 0, double kappa1 = 1, double kappa2 = 1,
           TidalSeries tides = TidalSeries::corrected_75pn)
      : waves_{m1 * solar_second, m2 * solar_second, spin1, spin2} {
    using std::numbers::pi;
    const auto positive = [](double x) { return x > 0 && std::isfinite(x); };
    if (!positive(waves_.m1) || !positive(waves_.m2) || !positive(waves_.ratio()) ||
        !positive(waves_.chirp()) || !positive(waves_.last_stable_frequency()))
      throw std::domain_error("TaylorF2 requires positive, representable masses");
    if (!(std::abs(spin1) < 1 && std::abs(spin2) < 1))
      throw std::domain_error("TaylorF2 requires aligned spin magnitudes below one");
    if (!(lambda1 >= 0 && lambda2 >= 0 && std::isfinite(lambda1) && std::isfinite(lambda2)) ||
        !positive(kappa1) || !positive(kappa2))
      throw std::domain_error("TaylorF2 requires finite nonnegative tides and positive quadrupole constants");

    const double a = waves_.m1 / waves_.total(), b = waves_.m2 / waves_.total();
    const double eta = waves_.ratio(), eta2 = eta * eta;
    cutoff_ = waves_.last_stable_frequency();
    normalization_ = 3 / (128 * eta);
    amplitude_ = waves_.height(1, megaparsec_second);
    waves_.tides = physis::gravitation::combined_tides(a, b, lambda1, lambda2);
    series_ = waves_.series();  // 3.5PN nonspinning, 1.5PN spin-orbit, 2PN Kerr spin-squared

    // Higher spin-orbit terms in the independent sums Σ X_i χ_i and Σ X_i² χ_i.
    spin_ = a * spin1 + b * spin2;
    const double weighted = a * a * spin1 + b * b * spin2;
    const double so5 = -(13915.0 / 84 - 10.0 / 3 * eta) * spin_
                       - (12760.0 / 81 + 170.0 / 9 * eta) * weighted;
    series_.plain[5] += so5;
    series_.log[5] += 3 * so5;
    series_.plain[6] += pi * (1490.0 / 3 * spin_ + 260 * weighted);
    series_.plain[7] += (-170978035.0 / 48384 + 2876425.0 / 672 * eta + 4735.0 / 144 * eta2) * spin_
                        + (-7189233785.0 / 1524096 + 458555.0 / 3024 * eta - 5345.0 / 72 * eta2) * weighted;

    // The 2PN quadrupole correction to the Kerr baseline and all 3PN spin pairs.
    series_.plain[6] += eta * (32675.0 / 112 + 5575.0 / 18 * eta) * spin1 * spin2;
    const auto add_body = [&](double x, double spin, double kappa, double lambda) {
      const double x2 = x * x, x3 = x * x2, x4 = x2 * x2, s2 = x2 * spin * spin;
      series_.plain[4] -= 50 * s2 * (kappa - 1);
      series_.plain[6] += s2 * (-410825.0 / 672 - 1085.0 / 12 * x + 1255.0 / 36 * x2
                               + kappa * (47035.0 / 84 + 2935.0 / 6 * x - 120 * x2));

      // Mass quadrupole tides, Narikawa et al. (arXiv:2106.09193v5), Eq. (4).
      const double weight = lambda * x4;
      if (tides == TidalSeries::leading_5pn) return;
      tidal_[2] -= weight * (5.0 / 28) * (3179 - 919 * x - 2286 * x2 + 260 * x3);
      if (tides == TidalSeries::through_6pn) return;
      if (tides != TidalSeries::corrected_75pn && tides != TidalSeries::lalsuite_8_0_2)
        throw std::domain_error("Unknown TaylorF2 tidal series");
      const double c1 = tides == TidalSeries::corrected_75pn ? 13060861 : 14415613;
      const double c2 = tides == TidalSeries::corrected_75pn ? 59203 : 57859;
      tidal_[4] -= 5 * weight * (193986935.0 / 571536 - c1 / 381024 * x - c2 / 378 * x2
                                - 209495.0 / 1512 * x3 + 965.0 / 54 * x4 - 4 * x4 * x);
      tidal_[5] += weight * (pi / 28) * (27719 - 22415 * x + 7598 * x2 - 10520 * x3);
    };
    add_body(a, spin1, kappa1, lambda1);
    add_body(b, spin2, kappa2, lambda2);
    tidal_[0] = -19.5 * waves_.tides;
    if (tides == TidalSeries::corrected_75pn || tides == TidalSeries::lalsuite_8_0_2)
      tidal_[3] = -pi * tidal_[0];
    if (!positive(amplitude_) || !positive(normalization_) ||
        !std::isfinite(series_.plain[4]) || !std::isfinite(series_.plain[6]))
      throw std::domain_error("Unrepresentable TaylorF2 scale or spin quadrupole");
    for (double c : tidal_)
      if (!std::isfinite(c)) throw std::domain_error("Unrepresentable TaylorF2 tidal coefficient");
  }

  const physis::gravitation::BinaryWaves& inspiral() const { return waves_; }
  double last_frequency() const { return cutoff_; }
  double effective_spin() const { return spin_; }

  // Intrinsic phase without coalescence time, phase or the stationary phase offset.
  double phase(double f) const {
    const double v = velocity(f), logv = std::log(v);
    double polynomial = series_.plain[7];
    for (int i = 6; i >= 0; --i) {
      const auto k = static_cast<std::size_t>(i);
      polynomial = polynomial * v + (series_.plain[k] + logv * series_.log[k]);
    }
    const double v5 = v * v * v * v * v;
    return normalization_ * (polynomial / v5 + v5 * tidal_polynomial(v));
  }

  // Evaluate small phase shifts directly, avoiding subtraction of two long chirps.
  double tidal_phase(double f) const {
    const double v = velocity(f);
    return normalization_ * v * v * v * v * v * tidal_polynomial(v);
  }

  // Face-on Fourier amplitude, in 1/Hz. The spectrum has one-sided support.
  double height(double f, double distance = 1) const {
    if (!std::isfinite(f) || !std::isfinite(distance) || distance <= 0)
      throw std::domain_error("TaylorF2 requires finite frequency and positive finite distance");
    if (f <= 0 || f >= cutoff_) return 0;
    return amplitude_ * std::pow(f, -7.0 / 6) / distance;
  }

  std::complex<double> operator()(double f, double distance = 1) const {
    const double h = height(f, distance);
    return h == 0 ? 0 : std::polar(h, -phase(f));
  }

 private:
  double velocity(double f) const {
    if (!(f > 0 && std::isfinite(f))) throw std::domain_error("TaylorF2 phase requires positive finite frequency");
    return waves_.speed(f);
  }
  double tidal_polynomial(double v) const {
    return tidal_[0] + v * v * (tidal_[2] + v * (tidal_[3] + v * (tidal_[4] + v * tidal_[5])));
  }

  physis::gravitation::BinaryWaves waves_;
  physis::gravitation::BinaryWaves::Series series_;
  std::array<double, 6> tidal_{};  // coefficients of v^(10+k)
  double cutoff_, normalization_, amplitude_, spin_;
};

}  // namespace astronomy::gravitational_waves
