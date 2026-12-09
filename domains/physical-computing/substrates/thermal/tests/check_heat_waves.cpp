// Checks of the Cattaneo–Vernotte waveguide and the pulse junction (heat_waves.hpp), on the monograph's bulk
// silicon (α = 8.8e−5 m²/s, τ = 40 ps; ch14).
//
// - The monograph's closed forms: v = √(α/τ) = 1483.24 m/s (its "1,480"), ℓ_att = 2√(ατ) = 118.66 nm (its
//   "118.7 nm"), 1 mm / ℓ_att = 8427 (its "e^{−8400}"), L_max = 2ℓ_att, vℓ_att = 2α, Ve = 0.593 at 100 nm and 0.0059
//   at 10 µm.
// - Arrival and attenuation (physis's characteristics, 2500 intervals on 2.5ℓ): the nodes at ℓ and 2ℓ stay exactly at
//   the initial temperature until t = x/v, then take the front at e^{−1} and e^{−2} of the wall's step within
//   1.1(Δt/(4τ) + tΔt/(8τ²)), the scheme's error.
// - Where Fourier forbids a front: Fourier's law (physis's slab at τ = 0, Crank–Nicolson) reproduces
//   ΔT erfc(x/(2√(αt))) at x = 100 nm, t = x/(2v) (relative 1e−5), so a fraction 0.194 of the step is there before a
//   Cattaneo signal could be.
// - Phase and group velocity: the frequency measured from the zero crossings of a standing mode in the
//   characteristics solver gives Ω/k = v√(1 − (k_c/k)²) at k = 2k_c and 4k_c (relative 1e−5, the scheme's (Δt/τ)²),
//   and the measured dΩ/dk gives v²k/Ω = 1.1547v at 2k_c (relative 5e−4, the central difference's): the monograph's group velocity, above v, while no front is ever
//   ahead of x = vt.
// - The star on two arms is physis's line: every node to 1e−11 K over 1500 steps, heats through the ends equal
//   (relative 1e−12); on three arms the enthalpy C dx(Σ T + (N/2)T_J) changes by the heat through the ends alone
//   (relative 1e−9 of the heat in).
// - A front arriving on one arm raises the junction by exactly (2/N) times the discrete front law, for N = 2, 3, 4
//   (relative 1e−12), and the junction is exactly at rest one step before.
// - The coincidence gate on a line (two arms of 50 nm, pulses of 1 K and 0.05τ): rises 0, 0.6595, 0.6595, 1.3190 K;
//   (1,1) is exactly twice (1,0) (linearity, relative 1e−12); at the monograph's threshold 1.5ΔT e^{−L/ℓ} the gate is
//   AND.
// - On a T with an outlet arm (N = 3) the rises are two thirds of the line's, (1,1) = 0.879 K below the monograph's
//   threshold 0.984 K: the corollary's gate never fires (a finding); the threshold 1.5·(2/N)ΔT e^{−L/ℓ} restores AND.
// - The monograph's EIT second law: on a periodic medium the energy Σ (Cθ²/2 + τq²/(2κ)) dx never rises (to
//   rounding), and its fall over 8τ equals ∫ Σ q²/κ dx dt by the trapezoid rule (relative 2e−5, near (Δt/τ)² = 1.6e−5).
// - Dual phase lag: the closed-form band agrees with a scan of the dispersion's discriminant (10⁴ points) for
//   τ_T/τ_q = 0, 0.2, 0.9 and is empty, as the scan, for τ_T/τ_q = 1 and 2; at τ_T = 0 its lower edge is k_c.

#include <physical_computing/thermal/heat_waves.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

using namespace physical_computing::thermal;
using physis::continuum::CattaneoCharacteristics;
using physis::continuum::CattaneoMedium;
using physis::continuum::CattaneoSlab;

namespace {

std::string text(const char* format, double a, double b = 0, double c = 0, double d = 0) {
  char buffer[256];
  std::snprintf(buffer, sizeof buffer, format, a, b, c, d);
  return buffer;
}

// Ω from the zero crossings of T(0, t) for the standing mode T = cos kx, q = 0 (spaced exactly π/Ω).
double measured_frequency(const CattaneoMedium& m, double k) {
  const std::size_t n = 2000;
  CattaneoCharacteristics ch(m, 2 * std::numbers::pi / k, n, 0, CattaneoCharacteristics::Left::periodic, {}, CattaneoCharacteristics::Right::periodic);
  std::vector<double> T(n), q(n, 0.0);
  for (std::size_t j = 0; j < n; j++) T[j] = std::cos(k * ch.node(j));
  ch.set_state(T, q);
  std::vector<double> zeros;
  double previous = ch.temperature(0), t_previous = 0;
  while (zeros.size() < 7) {
    ch.step();
    const double now = ch.temperature(0);
    if ((previous > 0) != (now > 0)) zeros.push_back(t_previous + (ch.time() - t_previous) * previous / (previous - now));
    previous = now, t_previous = ch.time();
  }
  return std::numbers::pi * static_cast<double>(zeros.size() - 1) / (zeros.back() - zeros.front());
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto g = HeatWaveguide::silicon_monograph();
  const auto& m = g.medium;
  const double tau = m.relaxation_time, ell = g.attenuation_length(), v = g.speed(), alpha = m.diffusivity();

  s.require("closed forms: v rounds to 1,480 m/s, ℓ_att to 118.7 nm, 1 mm/ℓ_att to 8.4e3, L_max = 2ℓ_att, vℓ_att = 2α, Ve(100 nm) = 0.593, Ve(10 µm) = 0.0059",
            std::fabs(v - 1480) < 5 && std::fabs(ell - 118.7e-9) < 0.05e-9 && std::fabs(1e-3 / ell / 8400 - 1) < 0.005 &&
                std::fabs(g.unrepeatered_length(std::exp(-2.0)) / (4 * std::sqrt(alpha * tau)) - 1) < 1e-15 && std::fabs(v * ell / (2 * alpha) - 1) < 1e-15 &&
                std::fabs(g.vernotte(1e-7) - 0.593) < 5e-4 && std::fabs(g.vernotte(1e-5) - 0.0059) < 5e-5,
            text("v = %.4f m/s, ℓ = %.4f nm, 1 mm/ℓ = %.1f, Ve(100 nm) = %.5f", v, ell * 1e9, 1e-3 / ell, g.vernotte(1e-7)));

  {
    const std::size_t n = 2500;
    CattaneoCharacteristics ch(m, 2.5 * ell, n, 300, CattaneoCharacteristics::Left::temperature, [](double) { return 301.0; }, CattaneoCharacteristics::Right::transparent);
    const double dt = ch.time_step();
    double worst = 0, ahead = 0;
    for (std::size_t step = 1; step <= 2000; step++) {
      ch.step();
      for (std::size_t target : {std::size_t{1000}, std::size_t{2000}}) {
        if (step < target) ahead = std::fmax(ahead, std::fabs(ch.temperature(target) - 300));
        if (step == target) {
          const double t = ch.time(), defect = std::fabs((ch.temperature(target) - 300) / g.front_amplitude(ch.node(target)) - 1);
          worst = std::fmax(worst, defect / (1.1 * (dt / (4 * tau) + t * dt / (8 * tau * tau))));
        }
      }
    }
    s.check("arrival at x = ℓ and 2ℓ exactly at x/v with e^{−1}, e^{−2} of the step: defect ÷ the scheme's bound (∞ if any node moved early)", ahead == 0 ? worst : INFINITY, 1.0);
  }

  {
    const CattaneoMedium fourier{m.conductivity, m.heat_capacity, 0};
    const double x = 1e-7, t = x / (2 * v);
    CattaneoSlab slab(fourier, 1e-6, 2000, CattaneoSlab::Ends::wall, 0, [](double) { return 1.0; });
    slab.run(t, 1e-15);
    const double at_x = 0.5 * (slab.temperature(199) + slab.temperature(200));  // centres at 99.75 and 100.25 nm
    s.check(text("Fourier's law puts erfc(x/(2√(αt))) = %.4f of the step at 100 nm by x/(2v), where no Cattaneo signal can be (relative)", g.fourier_fraction(x, t)),
            at_x / g.fourier_fraction(x, t) - 1, 1e-5);
  }

  {
    const double kc = m.critical_wavenumber();
    double phase = 0;
    for (double k : {2 * kc, 4 * kc}) phase = std::fmax(phase, std::fabs(measured_frequency(m, k) / k / g.phase_velocity(k) - 1));
    const double h = 0.01 * 2 * kc, group = (measured_frequency(m, 2 * kc + h) - measured_frequency(m, 2 * kc - h)) / (2 * h);
    s.require("measured phase velocity v√(1 − (k_c/k)²) at 2k_c, 4k_c (relative 1e−5) and group velocity dΩ/dk = v²k/Ω = 1.1547v > v at 2k_c (relative 5e−4)",
              phase < 1e-5 && std::fabs(group / g.group_velocity(2 * kc) - 1) < 5e-4 && group > 1.15 * v,
              text("phase defect %.2e, group %.6f v (closed form %.6f v)", phase, group / v, g.group_velocity(2 * kc) / v));
  }

  {
    PulseJunction star(m, 2, 1, 5e-8, 500, 300);
    const double w = 30 * star.time_step();
    star.launch({1}, 1, w);
    CattaneoCharacteristics line(m, 1e-7, 1000, 300, CattaneoCharacteristics::Left::temperature, [w](double t) { return 300 + (t < w ? 1.0 : 0.0); }, CattaneoCharacteristics::Right::transparent);
    double worst = 0;
    for (int k = 0; k < 1500; k++) {
      star.step(), line.step();
      worst = std::fmax(worst, std::fabs(star.junction_temperature() - line.temperature(500)));
      for (std::size_t j = 0; j < 500; j++) worst = std::fmax(worst, std::fmax(std::fabs(star.temperature(0, j) - line.temperature(j)), std::fabs(star.temperature(1, j) - line.temperature(1000 - j))));
    }
    const double heats = std::fmax(std::fabs(star.heat_in() / line.heat_through_left() - 1), std::fabs(star.heat_out() / line.heat_through_right() - 1));
    PulseJunction tee(m, 3, 2, 5e-8, 500, 300);
    tee.launch({1, 1}, 1, w);
    const double e0 = tee.energy_per_area();
    for (int k = 0; k < 2000; k++) tee.step();
    const double drift = std::fabs((tee.energy_per_area() - e0) - (tee.heat_in() - tee.heat_out())) / tee.heat_in();
    s.require("two arms are physis's line (nodes 1e−11 K, heats 1e−12); three arms keep C dx(ΣT + (N/2)T_J) to the heat through the ends (1e−9)", worst < 1e-11 && heats < 1e-12 && drift < 1e-9,
              text("nodes %.2e K, heats %.2e, enthalpy drift %.2e", worst, heats, drift));
  }

  {
    double worst = 0, early = 0;
    for (std::size_t N : {2, 3, 4}) {
      PulseJunction J(m, N, 1, 5e-8, 500, 300);
      J.launch({1}, 1, INFINITY);
      for (std::size_t k = 1; k < 500; k++) J.step();
      early = std::fmax(early, std::fabs(J.junction_temperature() - 300));
      J.step();
      const double dt = J.time_step(), law = ((1 + std::exp(-dt / (2 * tau))) / 2) * std::pow((1 + std::exp(-dt / tau)) / 2, 499.0);
      worst = std::fmax(worst, std::fabs((J.junction_temperature() - 300) / (2.0 / static_cast<double>(N) * law) - 1));
    }
    s.check("a front raises the junction by (2/N) times the discrete front law, N = 2, 3, 4 (relative; ∞ if it moved a step early)", early == 0 ? worst : INFINITY, 1e-12);
  }

  const double L = 5e-8, edge = g.front_amplitude(L);
  auto table = [&](std::size_t arms, double& ratio) {
    PulseJunction J(m, arms, 2, L, 500, 300);
    const double w = 30 * J.time_step();
    std::vector<double> rise;
    for (std::vector<int> bits : {std::vector<int>{0, 0}, {1, 0}, {0, 1}, {1, 1}}) rise.push_back(J.peak_rise(bits, 1, w, 2 * w));
    ratio = rise[3] / rise[1] - 2;
    return rise;
  };
  {
    double ratio = 0;
    const auto rise = table(2, ratio);
    const double threshold = 1.5 * edge;
    s.require("line: rises 0, ΔT e^{−L/ℓ}(1 + 0.5%) twice, then exactly twice that (1e−12); the monograph's threshold 1.5ΔT e^{−L/ℓ} makes AND",
              std::fabs(ratio) < 1e-12 && rise[0] < threshold && rise[1] < threshold && rise[2] < threshold && rise[3] > threshold && std::fabs(rise[1] / edge - 1) < 0.01,
              text("rises %.4f %.4f %.4f K, threshold %.4f K", rise[0], rise[1], rise[3], threshold));
  }
  {
    double ratio = 0;
    const auto rise = table(3, ratio);
    const double theirs = 1.5 * edge, ours = 1.5 * (2.0 / 3.0) * edge;
    const bool never = rise[0] < theirs && rise[1] < theirs && rise[2] < theirs && rise[3] < theirs;
    const bool gate = rise[0] < ours && rise[1] < ours && rise[2] < ours && rise[3] > ours;
    s.require("finding: on a three-arm T the rises are 2/3 of the line's and the monograph's threshold never fires; 1.5·(2/N)ΔT e^{−L/ℓ} makes AND",
              never && gate && std::fabs(ratio) < 1e-12 && std::fabs(rise[3] / (2.0 / 3.0 * 2 * edge) - 1) < 0.01,
              text("(1,1) %.4f K, (1,0) %.4f K against the monograph's %.4f K and %.4f K", rise[3], rise[1], theirs, ours));
  }

  {
    const std::size_t n = 2000;
    CattaneoCharacteristics ch(m, 4 * ell, n, 300, CattaneoCharacteristics::Left::periodic, {}, CattaneoCharacteristics::Right::periodic);
    std::vector<double> T(n), q(n, 0.0);
    for (std::size_t j = 0; j < n; j++) T[j] = 300 + std::exp(-std::pow((ch.node(j) - 2 * ell) / (0.3 * ell), 2));
    ch.set_state(T, q);
    auto energy = [&] {
      double e = 0;
      for (std::size_t j = 0; j < n; j++) e += 0.5 * m.heat_capacity * std::pow(ch.temperature(j) - 300, 2) + 0.5 * tau / m.conductivity * std::pow(ch.flux(j), 2);
      return e * ch.spacing();
    };
    auto dissipation = [&] {
      double d = 0;
      for (std::size_t j = 0; j < n; j++) d += std::pow(ch.flux(j), 2) / m.conductivity;
      return d * ch.spacing();
    };
    const double e0 = energy();
    double e = e0, rise = 0, integral = 0, d = dissipation();
    for (int k = 0; k < 2000; k++) {
      ch.step();
      const double en = energy(), dn = dissipation();
      rise = std::fmax(rise, en - e);
      integral += 0.5 * ch.time_step() * (d + dn);
      e = en, d = dn;
    }
    s.require("EIT: Σ(Cθ²/2 + τq²/2κ)dx never rises (1e−14 of its start) and falls by ∫Σq²/κ dx dt over 8τ (relative 2e−5)", rise <= 1e-14 * e0 && std::fabs((e0 - e) / integral - 1) < 2e-5,
              text("largest rise %.2e of the start, fall/∫ − 1 = %.2e, fall %.3f of the start", rise / e0, (e0 - e) / integral - 1, (e0 - e) / e0));
  }

  {
    const double a = 1e-5, tq = 1e-9;
    int disagreements = 0;
    double edges = 0;
    for (double ratio : {0.0, 0.2, 0.9, 1.0, 2.0}) {
      const DualPhaseLag dpl{a, tq, ratio * tq};
      const auto band = dpl.band();
      const double kc = 1 / (2 * std::sqrt(a * tq));
      for (int i = 0; i < 10000; i++) {
        const double k = kc * std::pow(10.0, -3 + 6 * (i + 0.5) / 10000.0);
        const bool inside = band && k > band->first && k < band->second;
        if (inside != dpl.propagates(k)) disagreements++;
      }
      if (band) {
        for (double k : {band->first, band->second}) {
          if (!std::isfinite(k)) continue;
          const double u = a * k * k, b = 1 + ratio * tq * u;
          edges = std::fmax(edges, std::fabs(4 * tq * u / (b * b) - 1));
        }
        if (ratio == 0) edges = std::fmax(edges, std::fabs(band->first / kc - 1) + (std::isinf(band->second) ? 0 : 1));
      } else if (ratio < 1) {
        disagreements++;
      }
    }
    s.require("dual phase lag: the band agrees with a scan of the discriminant for τ_T/τ_q = 0, 0.2, 0.9, empty at 1 and 2; edges are its roots (1e−12), k_min = k_c at τ_T = 0",
              disagreements == 0 && edges < 1e-12, text("disagreements %.0f, worst edge %.2e", disagreements, edges));
  }

  return s.done();
}
