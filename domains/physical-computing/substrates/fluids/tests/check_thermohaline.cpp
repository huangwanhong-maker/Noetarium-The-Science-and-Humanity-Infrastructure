// Checks of the thermohaline boxes and of double diffusion (thermohaline.hpp).
//
// - The monograph's EC3 values at μ² = 6.2 (ch. 20, the theorem on the Cessi–Stommel envelope): y_tip = 0.427193,
//   y_rec = 0.906140, p₊ = 1.296218, p₋ = 0.955634, width 0.340585 (absolute 1e−6, its six decimals); the width's
//   closed form equals p₊ − p₋ (1e−13); the folds meet at the cusp (2/3, 8/9) as μ² → 3 (1e−4 at μ² = 3.000001).
// - Equilibria: three between the folds and one outside (1e−6 inside p₊ and outside it), each on the curve
//   P(y) = p (1e−12).
// - Critical slowing down: P′ at the thermal mode over the asymptote √(4μ² s (p₊ − p)), extrapolated from 1e−6 and
//   4e−6 below p₊, is 1 (1e−4); the barrier over (4√2/3)|P″|^{−1/2}(p₊ − p)^{3/2}, extrapolated from 1e−4 and 4e−4,
//   is 1 (1e−3).
// - Noise at 0.99 p₊ (σ = 0.003, step 0.01, 4e4 units of time): the variance of the record is the scheme's
//   linearised σ²/(2λ(1 − λh/2)) (relative 4e−2: three standard errors and the cubic's correction, of order
//   (σ P″/λ)²/(2λ) ≈ 3e−3) and its autocorrelation at lag 1 is (1 − λh)^{1/h} (absolute 2e−2).
// - Kramers: mapped onto the Coandă flip-flop's quartic (y = z + 2/3: γ = μ², a = μ²/3 − 1, a bias p − P(2/3)),
//   the exact mean first-passage time from the thermal mode to a point midway between the saddle and the haline
//   mode, times the collapse rate, extrapolated in σ² from 2ΔU/σ² = 20 and 40, is 1 (absolute 2e−3). (To the
//   saddle itself the product tends to 1/2 only as √σ², since the saddle is not symmetric.)
// - The ramp: a ramp of p at rate 1e−5 passes p₊ by z₁ (r²/K)^{1/3} (relative 2e−2), and the overshoot falls as
//   r^{2/3} between 1e−5 and 1e−6 (order to 1e−2).
// - Memory: at p = 1.1, a pulse to 1.5 writes the haline mode, which holds; a pulse to 0.8 writes the thermal mode.
// - Double diffusion: the cubic's roots are the eigenvalues of the linearised Boussinesq system for (w, T, S)
//   written apart (relative 1e−10); fingers grow from Λ_c = Pr τ/(R_ρ⁻¹ − τ) at R_ρ = 2 (a root crosses zero at
//   Λ_c to 1e−12; 0.99 Λ_c stable, 1.01 Λ_c a growing real root) and at no Λ for R_ρ = 1.01/τ; the diffusive column
//   at R_ρ = 0.95 is overstable from its Routh–Hurwitz onset (0.99 stable, 1.01 a growing complex pair) and at no Λ
//   for R_ρ = 0.85; the monograph's bound (Pr + 1)/(Pr + τ) = 1.1412 at Pr = 7, τ = 0.01.

#include <physical_computing/fluids/thermohaline.hpp>

#include <physical_computing/fluids/coanda.hpp>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <vector>

using physical_computing::fluids::CoandaFlipFlop;
using physical_computing::fluids::ThermohalineBoxes;

namespace {

ThermohalineBoxes boxes(double mu2, double noise = 0, double step = 0.01) {
  ThermohalineBoxes::Parameters p;
  p.coupling = mu2, p.noise = noise, p.step = step;
  return ThermohalineBoxes(p);
}

// The roots sorted by real part, then imaginary.
std::vector<std::complex<double>> sorted(std::vector<std::complex<double>> z) {
  std::sort(z.begin(), z.end(), [](auto a, auto b) { return a.real() != b.real() ? a.real() < b.real() : a.imag() < b.imag(); });
  return z;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto ec3 = boxes(6.2);

  {  // The monograph's values.
    const double got[5] = {ec3.tipping_state(), ec3.recovery_state(), ec3.tipping_forcing(), ec3.recovery_forcing(), ec3.hysteresis_width()};
    const double printed[5] = {0.427193, 0.906140, 1.296218, 0.955634, 0.340585};
    double worst = 0;
    for (int i = 0; i < 5; i++) worst = std::max(worst, std::fabs(got[i] - printed[i]));
    std::printf("  EC3: y_tip %.9f, y_rec %.9f, p+ %.9f, p- %.9f, width %.9f\n", got[0], got[1], got[2], got[3], got[4]);
    s.check("folds: the monograph's y_tip, y_rec, p₊, p₋ and width at μ² = 6.2 (absolute)", worst, 1e-6);
    s.check("folds: (4μ²/27)(1 − 3/μ²)^{3/2} = p₊ − p₋ (absolute)", ec3.hysteresis_width() - (ec3.tipping_forcing() - ec3.recovery_forcing()), 1e-13);
    const auto cusp = boxes(3.000001);
    s.require("folds: they meet at the cusp (2/3, 8/9) as μ² → 3, and μ² = 3 is not bistable",
              std::fabs(cusp.tipping_state() - 2.0 / 3) < 1e-3 && std::fabs(cusp.recovery_state() - 2.0 / 3) < 1e-3 &&
                  std::fabs(cusp.tipping_forcing() - 8.0 / 9) < 1e-4 && std::fabs(cusp.recovery_forcing() - 8.0 / 9) < 1e-4 && !boxes(3.0).bistable());
  }

  {  // Equilibria.
    const double pp = ec3.tipping_forcing(), pm = ec3.recovery_forcing();
    const auto in = ec3.equilibria(pp * (1 - 1e-6)), in2 = ec3.equilibria(pm * (1 + 1e-6)), out = ec3.equilibria(pp * (1 + 1e-6)), out2 = ec3.equilibria(pm * (1 - 1e-6));
    double worst = 0;
    for (double y : in) worst = std::max(worst, std::fabs(ec3.equilibrium_forcing(y) - pp * (1 - 1e-6)));
    for (double y : out) worst = std::max(worst, std::fabs(ec3.equilibrium_forcing(y) - pp * (1 + 1e-6)));
    s.require("equilibria: three just inside each fold, one just outside", in.size() == 3 && in2.size() == 3 && out.size() == 1 && out2.size() == 1);
    s.check("equilibria: each lies on the curve P(y) = p (absolute)", worst, 1e-12);
  }

  {  // Critical slowing down and the barrier, near p₊.
    const double pp = ec3.tipping_forcing();
    auto ratio = [&](double eps) { return ec3.relaxation_rate(ec3.thermal_mode(pp - eps)) / ec3.slowing_asymptote(pp - eps); };
    s.check("slowing: P′(y_eq)/√(4μ² s (p₊ − p)) → 1 (extrapolated)", 2 * ratio(1e-6) - ratio(4e-6) - 1, 1e-4);
    auto bratio = [&](double eps) { return ec3.barrier(pp - eps) / ec3.barrier_asymptote(pp - eps); };
    s.check("barrier: ΔU/((4√2/3)|P″|^{−1/2}(p₊ − p)^{3/2}) → 1 (extrapolated)", 2 * bratio(1e-4) - bratio(4e-4) - 1, 1e-3);
    std::printf("  relaxation rate at p/p+ = 0.50, 0.75, 0.90, 0.97, 0.99:");
    for (double f : {0.50, 0.75, 0.90, 0.97, 0.99}) std::printf(" %.6f", ec3.relaxation_rate(ec3.thermal_mode(f * pp)));
    std::printf("\n");
  }

  {  // Noise at 0.99 p₊.
    auto b = boxes(6.2, 0.003, 0.01);
    const double p = 0.99 * b.tipping_forcing(), y0 = b.thermal_mode(p), lam = b.relaxation_rate(y0);
    b.set_state(y0);
    b.run(p, 50);
    const auto rec = b.record(p, 40000, 100);  // every unit of time
    double m = 0;
    for (double y : rec) m += y;
    m /= static_cast<double>(rec.size());
    double v = 0, c1 = 0;
    for (std::size_t k = 0; k < rec.size(); k++) {
      v += (rec[k] - m) * (rec[k] - m);
      if (k + 1 < rec.size()) c1 += (rec[k] - m) * (rec[k + 1] - m);
    }
    c1 /= v;
    v /= static_cast<double>(rec.size());
    s.check("noise: the variance near the fold is the scheme's σ²/(2λ(1 − λh/2)) (relative)", v / b.stationary_variance_scheme(p) - 1, 4e-2);
    s.check("noise: the autocorrelation at lag 1 is (1 − λh)^{1/h} (absolute)", c1 - std::pow(1 - lam * 0.01, 100), 2e-2);
  }

  {  // Kramers, against the exact mean first-passage time of the same quartic.
    const double mu2 = 6.2, p = 1.2;
    auto pair = [&](double ratio, double& tk) {
      auto quiet = boxes(mu2);
      const double dU = quiet.barrier(p), sigma = std::sqrt(2 * dU / ratio);
      auto b = boxes(mu2, sigma);
      CoandaFlipFlop::Parameters c;
      c.reynolds = 121, c.critical_reynolds = 120, c.growth_per_reynolds = mu2 / 3 - 1, c.saturation = mu2;
      c.bias = p - b.equilibrium_forcing(2.0 / 3), c.noise = sigma * sigma / 2;
      const CoandaFlipFlop q(c);
      const auto e = b.equilibria(p);
      tk = q.mean_passage_time(e[0] - 2.0 / 3, 0.5 * (e[1] + e[2]) - 2.0 / 3) * b.collapse_rate(p);
    };
    double t20, t40;
    pair(20, t20), pair(40, t40);
    s.check("Kramers: T(thermal → past the saddle) × collapse rate → 1 (extrapolated from 2ΔU/σ² = 20, 40)", 2 * t40 - t20 - 1, 2e-3);
  }

  {  // The ramp past the fold.
    auto b = boxes(6.2);
    const double pp = b.tipping_forcing();
    auto overshoot = [&](double rate, double below) {
      b.set_state(b.thermal_mode(pp - below));
      return b.sweep(pp - below, pp + 0.05, rate) - pp;
    };
    const double d1 = overshoot(1e-5, 0.01), d2 = overshoot(1e-6, 0.003);
    s.check("ramp: the overshoot at r = 1e−5 is z₁ (r²/K)^{1/3} (relative)", d1 / b.sweep_overshoot(1e-5) - 1, 2e-2);
    s.check("ramp: the overshoot falls as r^{2/3} (order between 1e−5 and 1e−6)", calx::verification::order(d1, d2, 10) - 2.0 / 3, 1e-2);
  }

  {  // Writing and holding a bit.
    auto b = boxes(6.2);
    b.set_state(b.thermal_mode(1.1));
    b.run(1.5, 30);
    b.run(1.1, 100);
    const bool haline = b.state() > b.recovery_state();
    b.run(0.8, 30);
    b.run(1.1, 100);
    s.require("memory: at p = 1.1 a pulse to 1.5 writes the haline mode and a pulse to 0.8 the thermal mode, each held", haline && b.state() < b.tipping_state());
  }

  {  // Double diffusion.
    const ThermohalineBoxes::DoubleDiffusion dd;
    const double Pr = dd.prandtl, tau = dd.diffusivity_ratio;
    // The linearised Boussinesq system in σ̂ units: w, T and S scaled so that its matrix is
    // [[−Pr, a, −b], [−c, −1, 0], [−d, 0, −τ]] with a c = Λ and b d = Λ/R_ρ.
    double worst = 0;
    for (double lam : {-500.0, -3.0, 0.7, 40.0, 2e4})
      for (double R : {0.9, 1.5, 7.0, 150.0}) {
        calx::linalg::Matrix m(3);
        m(0, 0) = -Pr, m(0, 1) = 1, m(0, 2) = -1;
        m(1, 0) = -lam, m(1, 1) = -1;
        m(2, 0) = -lam / R, m(2, 2) = -tau;
        const auto a = sorted(calx::linalg::eigenvalues(m)), b = sorted(dd.growth(lam, R));
        for (int i = 0; i < 3; i++) worst = std::max(worst, std::abs(a[i] - b[i]) / (1 + std::abs(a[i])));
      }
    s.check("double diffusion: the cubic's roots are the Boussinesq system's eigenvalues (relative)", worst, 1e-10);

    const double lc = dd.finger_onset(2.0);
    s.check("fingers: a root crosses zero at Λ_c = Pr τ/(R_ρ⁻¹ − τ), R_ρ = 2 (absolute)", dd.largest_real_part(lc, 2.0), 1e-12);
    auto growing_real = [&](double lam, double R) {
      for (auto z : dd.growth(lam, R))
        if (z.real() > 0 && std::fabs(z.imag()) < 1e-12) return true;
      return false;
    };
    s.require("fingers: stable at 0.99 Λ_c, a growing real root at 1.01 Λ_c", dd.largest_real_part(0.99 * lc, 2.0) < 0 && growing_real(1.01 * lc, 2.0));
    bool none = std::isinf(dd.finger_onset(1.01 / tau)), none_d = std::isinf(dd.diffusive_onset(0.85));
    for (double lam = 1e-3; lam < 1e10; lam *= 1.5) {
      none = none && dd.largest_real_part(lam, 1.01 / tau) < 0;
      none_d = none_d && dd.largest_real_part(-lam, 0.85) < 0;
    }
    s.require("fingers: no growth at any Λ for R_ρ = 1.01/τ (outside 1 < R_ρ < 1/τ)", none);

    const double ld = dd.diffusive_onset(0.95);
    bool pair_grows = false;
    for (auto z : dd.growth(-1.01 * ld, 0.95)) pair_grows = pair_grows || (z.real() > 0 && std::fabs(z.imag()) > 0);
    s.check("diffusive: the complex pair crosses the axis at the Routh–Hurwitz onset, R_ρ = 0.95 (absolute)", dd.largest_real_part(-ld, 0.95), 1e-10);
    s.require("diffusive: stable at 0.99 of the onset, a growing complex pair at 1.01", dd.largest_real_part(-0.99 * ld, 0.95) < 0 && pair_grows);
    s.require("diffusive: no growth at any Λ for R_ρ = 0.85 (outside (Pr + τ)/(Pr + 1) < R_ρ < 1)", none_d);
    s.check("diffusive: the monograph's bound (Pr + 1)/(Pr + τ) = 1.1412 at Pr = 7, τ = 0.01 (absolute)", 1 / dd.diffusive_window_lower() - 1.1412, 5e-5);
  }

  return s.done();
}
