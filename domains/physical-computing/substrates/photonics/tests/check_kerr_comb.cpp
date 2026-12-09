// Checks of the Kerr comb (kerr_comb.hpp): the continuous-wave branch and its bistability, Bogoliubov's growth rates
// and the threshold I₀ > 1, the bright soliton against the monograph's approximate profile, phase and detuning
// ceiling (Theorem ch31_lle_soliton), its power balance, and what its comb offers a wavelength-parallel computer.
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

#include <calx/verification/check.hpp>

#include <physis/optics/detection.hpp>

#include <physical_computing/photonics/kerr_comb.hpp>

namespace ph = physical_computing::photonics;
using ph::Complex;

static ph::KerrComb uniform_run(double alpha, double f, Complex start, double duration, double h = 1e-2) {
  ph::KerrResonator r;
  r.detuning = alpha, r.pump = f, r.modes = 8, r.step = h;
  ph::KerrComb c(r);
  c.set_uniform(start);
  c.advance(duration);
  return c;
}
// The growth rate of mode k from a seeded continuous-wave state, between τ = 10 and τ = 20.
static double growth(double alpha, double intensity, double d2, int k, double h = 1e-3) {
  const double f = std::sqrt(ph::cw_pump_squared(intensity, alpha));
  ph::KerrResonator r;
  r.detuning = alpha, r.pump = f, r.dispersion = d2, r.modes = 64, r.step = h;
  ph::KerrComb c(r);
  const Complex psi0 = ph::cw_field(intensity, alpha, f);
  std::vector<Complex> init(64);
  for (std::size_t j = 0; j < 64; j++) init[j] = psi0 + 1e-10 * std::cos(k * c.angle(j));
  c.set_field(init);
  auto amp = [&] {
    const auto s = c.spectrum();
    return std::abs(s[static_cast<std::size_t>(k)]);
  };
  c.advance(10);
  const double a = amp();
  c.advance(10);
  return std::log(amp() / a) / 10;
}

int main() {
  calx::verification::Suite s;

  // 1. The continuous-wave branch, monostable at α = 1.5: from vacuum to the one root of the cubic.
  {
    const double alpha = 1.5, f = 1.2;
    const auto roots = ph::cw_intensities(f, alpha);
    const auto c = uniform_run(alpha, f, 0, 80, 1e-3);
    s.require("CW: one intensity on the branch for alpha < sqrt 3", roots.size() == 1);
    s.check("CW: the steady intensity against f^2 = I[1 + (alpha - I)^2]", c.mean_intensity() / roots[0] - 1, 1e-6);
  }
  // 2. Bistability at α = 3: inside the window the lower and upper states coexist; just past the turning points
  //    I± = (2α ± √(α² − 3))/3 the lower state jumps up (f² above F(I−)) and the upper falls (f² below F(I+)).
  {
    const double alpha = 3, im = ph::cw_turning_point(alpha, -1), ip = ph::cw_turning_point(alpha, +1);
    const double fm = ph::cw_pump_squared(im, alpha), fp = ph::cw_pump_squared(ip, alpha);
    const double mid = std::sqrt(0.5 * (fm + fp));
    const auto roots = ph::cw_intensities(mid, alpha);
    const auto lo = uniform_run(alpha, mid, 0, 200), hi = uniform_run(alpha, mid, ph::cw_field(roots[2], alpha, mid), 200);
    std::printf("  bistability at alpha = 3: I- = %.6f, I+ = %.6f (f^2 window %.4f to %.4f); at f^2 = %.4f the states %.6f and %.6f\n", im, ip, fp, fm, mid * mid, lo.mean_intensity(), hi.mean_intensity());
    s.require("bistability: three intensities inside the window", roots.size() == 3);
    s.check("bistability: the lower state", lo.mean_intensity() / roots[0] - 1, 1e-4);
    s.check("bistability: the upper state", hi.mean_intensity() / roots[2] - 1, 1e-4);
    // Each run starts on its branch a little inside the window (at 0.96 F(I−), or 1.04 F(I+)) and the pump is then set
    // 2% to either side of the turning point.
    const double f_lo = std::sqrt(0.96 * fm), f_hi = std::sqrt(1.04 * fp);
    const Complex on_lower = ph::cw_field(ph::cw_intensities(f_lo, alpha).front(), alpha, f_lo), on_upper = ph::cw_field(ph::cw_intensities(f_hi, alpha).back(), alpha, f_hi);
    const auto up_below = uniform_run(alpha, std::sqrt(0.98 * fm), on_lower, 400), up_above = uniform_run(alpha, std::sqrt(1.02 * fm), on_lower, 400);
    const auto dn_above = uniform_run(alpha, std::sqrt(1.02 * fp), on_upper, 400), dn_below = uniform_run(alpha, std::sqrt(0.98 * fp), on_upper, 400);
    const auto r_above = ph::cw_intensities(std::sqrt(0.98 * fp), alpha);
    std::printf("  turning points: from the lower branch %.4f at 0.98 F(I-), %.4f at 1.02 F(I-); from the upper branch %.4f at 1.02 F(I+), %.4f at 0.98 F(I+)\n",
                up_below.mean_intensity(), up_above.mean_intensity(), dn_above.mean_intensity(), dn_below.mean_intensity());
    s.require("bistability: the lower state holds 2% below F(I-) and jumps 2% above it",
              up_below.mean_intensity() < im && up_above.mean_intensity() > ip);
    s.require("bistability: the upper state holds 2% above F(I+) and falls 2% below it",
              dn_above.mean_intensity() > ip * 0.99 && dn_below.mean_intensity() < im && r_above.size() == 1);
  }
  // 3. Bogoliubov: at α = 2, I₀ = 1.3, d₂ = 1.2/9 the fastest mode is k = 3 with λ₊ = I₀ − 1 = 0.3; k = 1 grows at
  //    λ₊(1); below threshold (α = 1.5, I₀ = 0.95, d₂ = 0.2) the fastest mode k = 2 decays at I₀ − 1. The splitting's
  //    error in a rate is O(h²): it falls by about four when h is halved.
  {
    const double d2 = 1.2 / 9;
    const double e3 = growth(2, 1.3, d2, 3) - ph::bogoliubov_rate(1.3, 2, d2, 3), e3h = growth(2, 1.3, d2, 3, 5e-4) - ph::bogoliubov_rate(1.3, 2, d2, 3);
    const double e1 = growth(2, 1.3, d2, 1) - ph::bogoliubov_rate(1.3, 2, d2, 1), eb = growth(1.5, 0.95, 0.2, 2) - ph::bogoliubov_rate(0.95, 1.5, 0.2, 2);
    std::printf("  Bogoliubov: errors in the rates at h = 1e-3: k = 3 %.2e (%.2e at h = 5e-4), k = 1 %.2e, below threshold k = 2 %.2e\n", e3, e3h, e1, eb);
    s.check("Bogoliubov: the fastest mode's rate 0.3 (h = 1e-3)", e3, 1e-4);
    s.check("Bogoliubov: mode k = 1", e1, 1e-4);
    s.check("Bogoliubov: below I0 = 1 the fastest mode decays at I0 - 1", eb, 1e-4);
    s.require("Bogoliubov: the error is second order in the step (ratio above 3 when h is halved)", std::fabs(e3) > 3 * std::fabs(e3h));
  }
  // 4. The bright soliton at α = 8, cos φ = 0.8 (f = √(8α)/(0.8π)), d₂ = 0.1: from the ansatz to its steady state,
  //    compared with the monograph's approximate profile and phase (printed; they are leading-order forms).
  const double alpha = 8, f = std::sqrt(8 * alpha) / (0.8 * std::numbers::pi), d2 = 0.1;
  ph::KerrResonator res;
  res.detuning = alpha, res.pump = f, res.dispersion = d2, res.modes = 512, res.step = 2e-3;
  ph::KerrComb sol(res);
  {
    sol.set_soliton_ansatz();
    sol.advance(29);
    const auto before = sol.field();
    sol.advance(1);
    const auto& psi = sol.field();
    double change = 0, norm = 0;
    for (std::size_t j = 0; j < psi.size(); j++) change = std::max(change, std::abs(psi[j] - before[j])), norm = std::max(norm, std::abs(psi[j]));
    std::size_t at = 0;
    for (std::size_t j = 0; j < psi.size(); j++)
      if (std::norm(psi[j]) > std::norm(psi[at])) at = j;
    const Complex bg = psi[(at + psi.size() / 2) % psi.size()];
    const double peak = std::norm(psi[at] - bg);
    double half_width = 0;  // FWHM of |ψ − ψ_bg|², by linear interpolation
    for (int side : {-1, 1}) {
      for (std::size_t m = 1; m < psi.size() / 2; m++) {
        const std::size_t j = (at + psi.size() + side * static_cast<long>(m)) % psi.size(), jp = (at + psi.size() + side * static_cast<long>(m - 1)) % psi.size();
        const double v = std::norm(psi[j] - bg), vp = std::norm(psi[jp] - bg);
        if (v < 0.5 * peak) {
          half_width += (static_cast<double>(m - 1) + (vp - 0.5 * peak) / (vp - v)) * 2 * std::numbers::pi / static_cast<double>(psi.size());
          break;
        }
      }
    }
    const double b = std::sqrt(2 * alpha / d2), fwhm_pred = 2 * std::acosh(std::sqrt(2.0)) / b;
    const double phase = std::arg(psi[at] - bg), phase_pred = std::acos(ph::soliton_cos_phase(alpha, f));
    double re = 0;
    for (const auto& v : psi) re += v.real() / static_cast<double>(psi.size());
    std::printf("  soliton at alpha = 8, f = %.4f: peak above background %.3f against 2 alpha = %.0f (%+.1f%%), FWHM %.5f against %.5f (%+.1f%%), phase %.4f against %.4f (%+.1f%%)\n",
                f, peak, 2 * alpha, 100 * (peak / (2 * alpha) - 1), half_width, fwhm_pred, 100 * (half_width / fwhm_pred - 1), phase, phase_pred, 100 * (phase / phase_pred - 1));
    s.check("soliton: stationary (largest change over the last unit of time, relative)", change / norm, 1e-6);
    // The balance holds exactly for the equation; the splitting's steady state misses it by O(h²) (2.7e-6 at h = 1e-3).
    s.check("soliton: power balance <|psi|^2> = f <Re psi> at the steady state (h = 2e-3)", sol.mean_intensity() / (f * re) - 1, 3e-5);
  }
  // 5. The detuning ceiling α_max = π²f²/8 (eq. ch31_alpha_max): a soliton from the ansatz survives τ = 40 at 0.97 of it
  //    and relaxes to the continuous wave at 1.03 of it.
  {
    auto survives = [&](double a) {
      ph::KerrResonator q = res;
      q.detuning = a;
      ph::KerrComb c(q);
      c.set_soliton_ansatz();
      c.advance(40);
      return c.peak_intensity() > 4 * c.mean_intensity() + 1;
    };
    const double amax = ph::soliton_detuning_ceiling(f);
    const bool below = survives(0.97 * amax), above = survives(1.03 * amax);
    std::printf("  detuning ceiling at f = %.4f: pi^2 f^2/8 = %.3f; a soliton at 0.97 of it: %s, at 1.03: %s\n", f, amax, below ? "yes" : "no", above ? "yes" : "no");
    s.require("ceiling: a soliton survives at 0.97 alpha_max and none at 1.03 alpha_max", below && !above);
  }
  // 6. What the comb offers: lines within 10 dB of the strongest, the spectral slope against π/(2B), the power converted
  //    at critical coupling, and the bits of the weakest of those lines at 10 GHz for a declared pump of 75 mW (ch. 31:
  //    50–100 mW), shot-limited with a perfect detector.
  {
    const auto sp = sol.spectrum();
    const std::size_t lines = sol.comb_lines(10);
    const double slope = (std::log(std::abs(sp[40])) - std::log(std::abs(sp[20]))) / 20, b = std::sqrt(2 * alpha / d2);
    const double eta = sol.conversion_efficiency(0.5);
    double weakest = 1e9, top = 0, side = 0;
    for (std::size_t j = 1; j < sp.size(); j++) top = std::max(top, std::norm(sp[j])), side += std::norm(sp[j]);
    for (std::size_t j = 1; j < sp.size(); j++)
      if (std::norm(sp[j]) >= 0.1 * top) weakest = std::min(weakest, std::norm(sp[j]));
    const double p_in = 75e-3, line = 4 * 0.25 * weakest / (f * f) * p_in;
    const double photons = line / physis::optics::photon_energy(1.55e-6) / 10e9;
    std::printf("  comb: %zu lines within 10 dB; spectral slope %.5f against -pi/(2B) = %.5f (%+.1f%%); %.2f%% of the pump converted; weakest line %.2f uW, %.0f photons per 0.1 ns, %.2f bits\n",
                lines, slope, -std::numbers::pi / (2 * b), 100 * (slope / (-std::numbers::pi / (2 * b)) - 1), 100 * eta, 1e6 * line, photons, physis::optics::effective_bits(photons));
    s.check("comb: conversion efficiency = sum over k != 0 of |psi_k|^2 / f^2 at critical coupling", eta / (side / (f * f)) - 1, 1e-14);
  }
  s.require("materials: silicon metal and phosphorus are critical", sol.describe().materials.critical().size() == 2);
  return s.done();
}
