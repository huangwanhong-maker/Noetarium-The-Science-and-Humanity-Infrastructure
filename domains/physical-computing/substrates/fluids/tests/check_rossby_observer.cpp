// Checks of the Rossby-wave co-computer under sparse observation (rossby_observer.hpp).
//
// - EC3's dispersion values: ω(2) = 1.490909 and ω(4) = 4.228571 at U = 1.2, β = 2.5, k_d² = 1.5 (absolute 5e−7,
//   the ledger's six decimals).
// - The baseline: periodic linear interpolation is exact at the stations (1e−15), and for a single cosine mode its
//   mean square error is (1/2m) Σ_t |(1 − s) + s e^{iθ} − e^{isθ}|², s = t/m, θ = 2πkm/n, whenever 2km/n is not an
//   integer (relative 1e−12 at n = 64, m = 8, k = 3).
// - The truth's step: the classical Runge–Kutta factor damps mode 7 at the physical r (relative 1e−3, from its
//   closed form), where the monograph engine's semi-implicit step (1 + h(r + iω))⁻¹ damps it at ln|1 + h(r + iω)|/h
//   (printed).
// - Full observation (a station at every point, h = 0.002, EC3's truth): the observer's error decays at r + G
//   (relative 1e−3; the time interpolation of the observations leaves an O(h²) floor far below).
// - Unobservability: with β = U = 0 every alias shares one frequency, so an error cos 2x − cos 6x, which vanishes at
//   stations every 16 points, decays at r alone (relative 1e−9), and twin_decay_rate() is r (relative 1e−9).
// - EC3's sweep (4, 8, 16, 32 stations of 64): in the identical twin the observer beats interpolation at every
//   coverage, and its ratio grows with the averaging window; with the model's β 10% off and sensor noise of a tenth
//   of the truth's RMS, the observer still beats interpolation at every coverage, but its advantage at 50% coverage
//   falls below its advantage at 6.25%. The ratios, the twin's rates and the components of the error are printed.

#include <physical_computing/fluids/rossby_observer.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <vector>

using physical_computing::fluids::RossbyObserver;

namespace {

RossbyObserver observer(std::size_t stride, double beta_error = 0, double noise = 0) {
  RossbyObserver::Parameters p;
  p.stride = stride, p.beta_error = beta_error, p.sensor_noise = noise, p.seed = 202612;
  return RossbyObserver(p);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  using C = std::complex<double>;
  const double pi = std::numbers::pi;

  {  // EC3's dispersion values.
    const RossbyObserver::Model m(RossbyObserver::Parameters{}.truth);
    s.check("EC3: ω(2) = 1.490909 (absolute)", m.frequency(2, 0) - 1.490909, 5e-7);
    s.check("EC3: ω(4) = 4.228571 (absolute)", m.frequency(4, 0) - 4.228571, 5e-7);
  }

  {  // The baseline.
    const std::size_t n = 64, m = 8, k = 3;
    std::vector<double> q(n), at;
    for (std::size_t j = 0; j < n; j++) q[j] = std::cos(2 * pi * static_cast<double>(k * j) / static_cast<double>(n));
    for (std::size_t j = 0; j < n; j += m) at.push_back(q[j]);
    const auto qi = RossbyObserver::interpolate(at, m, n);
    double worst = 0, mse = 0;
    for (std::size_t j = 0; j < n; j += m) worst = std::max(worst, std::fabs(qi[j] - q[j]));
    for (std::size_t j = 0; j < n; j++) mse += (qi[j] - q[j]) * (qi[j] - q[j]) / static_cast<double>(n);
    const double theta = 2 * pi * static_cast<double>(k * m) / static_cast<double>(n);
    double closed = 0;
    for (std::size_t t = 0; t < m; t++) {
      const double sv = static_cast<double>(t) / static_cast<double>(m);
      closed += std::norm((1 - sv) + sv * std::polar(1.0, theta) - std::polar(1.0, sv * theta)) / (2.0 * static_cast<double>(m));
    }
    s.check("interpolation: exact at the stations (absolute)", worst, 1e-15);
    s.check("interpolation: a cosine's mean square error is the closed form, n = 64, m = 8, k = 3 (relative)", mse / closed - 1, 1e-12);
  }

  {  // The truth's step against the engine's.
    const RossbyObserver::Parameters p;
    const RossbyObserver::Model m(p.truth);
    const double h = p.truth.step, r = p.truth.damping;
    auto rk4_rate = [&](double k) {
      const C z = -h * C(r, m.frequency(k, 0));
      return -std::log(std::abs(1.0 + z + z * z / 2.0 + z * z * z / 6.0 + z * z * z * z / 24.0)) / h;
    };
    auto implicit_rate = [&](double k) { return std::log(std::abs(1.0 + h * C(r, m.frequency(k, 0)))) / h; };
    s.check("truth: the Runge–Kutta step damps mode 7 at the physical r (relative)", rk4_rate(7) / r - 1, 1e-3);
    for (double k : {2.0, 4.0, 7.0})
      std::printf("  mode %.0f: damping per unit time, physical %.4f, Runge-Kutta %.5f, the engine's semi-implicit step %.4f "
                  "(by t = 3 it keeps %.3f of its amplitude, against %.3f physically)\n",
                  k, r, rk4_rate(k), implicit_rate(k), std::exp(-3 * implicit_rate(k)), std::exp(-3 * r));
  }

  {  // Full observation: the error decays at r + G.
    RossbyObserver::Parameters p;
    p.stride = 1, p.truth.step = 0.002;
    const RossbyObserver o(p);
    const auto run = o.run(251, 0, RossbyObserver::ec3_truth(), RossbyObserver::ec3_first_guess());
    const double rate = -std::log(run.observer_error[250] / run.observer_error[0]) / (250 * p.truth.step);
    s.check("full observation: the error decays at r + G (relative)", rate / (p.truth.damping + p.gain) - 1, 1e-3);
    std::printf("  full observation at h = 0.002: rate %.6f against r + G = %.2f; error %.3e after t = 0.5\n", rate, p.truth.damping + p.gain,
                run.observer_error[250]);
  }

  {  // Unobservability: aliases that share a frequency.
    RossbyObserver::Parameters p;
    p.truth.beta = 0, p.truth.U = 0, p.stride = 16;
    const RossbyObserver o(p);
    const std::vector<double> zero(64, 0.0);
    const auto e0 = RossbyObserver::modes(64, {{2, C(1, 0)}, {6, C(-1, 0)}});
    const auto run = o.run(501, 0, zero, e0);
    const double rate = -std::log(run.observer_error[500] / run.observer_error[0]) / (500 * p.truth.step);
    s.check("unobservable: an error invisible to the stations decays at r alone (relative)", rate / p.truth.damping - 1, 1e-9);
    s.check("unobservable: twin_decay_rate() is r when every alias shares a frequency (relative)", o.twin_decay_rate() / p.truth.damping - 1, 1e-9);
  }

  {  // EC3's sweep.
    const std::size_t strides[] = {16, 8, 4, 2};
    const double truth_rms = observer(16).run_ec3().truth_rms, sigma = 0.1 * truth_rms;
    std::printf("  EC3's sweep, errors averaged over steps [150, 300) (the monograph's ledger: ratios 8.97, 21.26, 267.15, 67874.18);\n"
                "  the truth's RMS over the window %.5f, so the sensor noise sigma = %.5f\n", truth_rms, sigma);
    bool twin_wins = true, both_win = true;
    double both_first = 0, both_last = 0, twin8 = 0, twin8_long = 0;
    for (std::size_t st : strides) {
      const auto twin = observer(st).run_ec3(), beta = observer(st, 0.1).run_ec3(), noise = observer(st, 0, sigma).run_ec3(),
                 both = observer(st, 0.1, sigma).run_ec3();
      twin_wins = twin_wins && twin.ratio() > 1, both_win = both_win && both.ratio() > 1;
      if (st == 16) both_first = both.ratio();
      if (st == 2) both_last = both.ratio();
      if (st == 8) twin8 = twin.ratio(), twin8_long = observer(st).run_ec3(600, 300).ratio();
      std::printf("  %2zu stations: interpolation %.4f | twin %.3e (ratio %8.2f, slowest twin rate %.4f) | beta 10%% off %.4f (%.2f) | "
                  "noise %.4f (%.2f) | both %.4f (%.2f)\n",
                  64 / st, twin.interpolation, twin.observer, twin.ratio(), observer(st).twin_decay_rate(), beta.observer, beta.ratio(),
                  noise.observer, noise.ratio(), both.observer, both.ratio());
    }
    s.require("EC3: in the identical twin the observer beats interpolation at every coverage", twin_wins);
    char detail[160];
    std::snprintf(detail, sizeof detail, "8 stations: ratio %.2f over [150, 300), %.2f over [300, 600)", twin8, twin8_long);
    s.require("EC3: the twin's ratio grows with the averaging window", twin8_long > twin8, detail);
    s.require("EC3: with β 10% off and sensor noise the observer still beats interpolation at every coverage", both_win);
    std::snprintf(detail, sizeof detail, "ratio %.2f at 4 stations, %.2f at 32", both_first, both_last);
    s.require("EC3: with β 10% off and sensor noise the advantage at 50% coverage is below that at 6.25%", both_last < both_first, detail);

    // The twin's error relaxes at a spread of rates near the slowest: measured from a zero truth over t in [10, 30].
    const auto o = observer(16);
    const auto run = o.run(1501, 500, std::vector<double>(64, 0.0), RossbyObserver::ec3_truth());
    std::printf("  the twin's error at 4 stations, from a zero truth, relaxes at %.4f over t in [10, 30]; the slowest alias block's rate is "
                "%.4f, and r + G/16 = %.4f\n",
                -std::log(run.observer_error[1500] / run.observer_error[500]) / 20.0, o.twin_decay_rate(), 0.08 + 8.0 / 16);
  }

  return s.done();
}
