// Checks of physical_computing::spintronics::SpinWaveWaveguide and MajorityGate (magnonic.hpp).
//
// - One source: downstream of it the lock-in over one wavelength is fitted by a forward and a backward wave of the
//   discrete dispersion's wavenumber at the driven ω; the fit's residual is below 10⁻³ of the forward wave (the
//   wave is the dispersion's), and the backward wave, the absorber's reflection, below 1% of it.
// - Superposition: the response to three sources together equals the sum of their responses alone (relative 10⁻⁴;
//   the regime is linear to O(θ²) with θ near 10⁻³).
// - Majority: all eight inputs give the majority's bit; each output is ideal superposition, ±1 or ±1/3 of the
//   response to (0, 0, 0), within 2% in modulus and 0.02 rad in phase (the sources' unequal arrival from the
//   absorbers' reflection and the attenuation).
// - Inverter: a source moved by half a wavelength responds with the opposite sign (modulus and phase within 1% and
//   0.02 rad).
// - Energy: the magnetic energy above the uniform state downstream of the sources equals Σ (M_s V ω/(2γ)) θ² within
//   5·10⁻³ (second order in θ; the window's edges).
// Printed: the wave's frequency, wavelength, group velocity, the exact decay length against v_g/(αω), and the
// energy a wave of cone angle 0.05 carries in 1 ns at the declared cross-section.

#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>

#include "calx/verification/check.hpp"
#include "physical_computing/spintronics/magnonic.hpp"

using namespace physical_computing;
using cd = std::complex<double>;

int main() {
  calx::verification::Suite s;
  spintronics::MajorityGate gate;
  auto& g = gate.guide();
  const auto& p = g.parameters();
  const std::size_t n = p.cells_per_wavelength;
  const double b0 = 2e-4, k = g.wavenumber(), a = p.cell_size;
  std::printf("      YIG waveguide: f = %.4f GHz, λ = %.0f nm, v_g = %.1f m/s, decay length %.4e m (v_g/(αω) = %.4e m), step %.3e s\n",
              g.frequency() / (2 * std::numbers::pi) * 1e-9, n * a * 1e9, g.group_velocity(), g.decay_length(),
              g.group_velocity() / (p.damping * g.frequency()), g.step_size());
  const auto src = gate.sources();
  const std::size_t out = gate.output();
  const double settle = std::ceil(2 * (out - src[0]) * a / g.group_velocity() / g.period()) + 4;
  // One source: fit downstream.
  std::vector<cd> single(3);
  {
    std::vector<std::size_t> sites;
    for (std::size_t j = 0; j <= n; j++) sites.push_back(out - n / 2 + j);
    const auto r = g.drive({{src[0], 0, b0}}, sites, 8, settle, 8);
    // least squares Z_j = F e^{−ikx_j} + R e^{ikx_j}
    cd s11 = 0, s12 = 0, s22 = 0, b1 = 0, b2 = 0;
    for (std::size_t j = 0; j < sites.size(); j++) {
      const double x = sites[j] * a;
      const cd e1 = std::polar(1.0, -k * x), e2 = std::polar(1.0, k * x);
      s11 += std::conj(e1) * e1, s12 += std::conj(e1) * e2, s22 += std::conj(e2) * e2;
      b1 += std::conj(e1) * r.lock_in[j], b2 += std::conj(e2) * r.lock_in[j];
    }
    const cd det = s11 * s22 - s12 * std::conj(s12);
    const cd F = (b1 * s22 - s12 * b2) / det, R = (s11 * b2 - std::conj(s12) * b1) / det;
    double res = 0;
    for (std::size_t j = 0; j < sites.size(); j++) {
      const double x = sites[j] * a;
      res = std::max(res, std::abs(r.lock_in[j] - F * std::polar(1.0, -k * x) - R * std::polar(1.0, k * x)));
    }
    std::printf("      one source: |F| = %.4e (cone angle), |R/F| = %.3e, residual/|F| = %.3e\n", std::abs(F), std::abs(R / F), res / std::abs(F));
    s.check("one source: the downstream wave is the dispersion's (fit residual)", res / std::abs(F), 1e-3);
    s.check("one source: reflection from the absorbing end", std::abs(R / F), 1e-2);
  }
  for (int j = 0; j < 3; j++) single[j] = g.drive({{src[j], 0, b0}}, {out}, 8, settle, 8).lock_in[0];
  // Superposition and the truth table.
  const cd z000 = gate.respond(0, 0, 0, 8, settle, 8);
  s.check("superposition: three sources against the sum of each alone", std::abs(z000 - (single[0] + single[1] + single[2])) / std::abs(z000), 1e-4);
  bool all = true;
  double worst_mod = 0, worst_phase = 0;
  for (int bits = 0; bits < 8; bits++) {
    const int b1 = bits & 1, b2 = (bits >> 1) & 1, b3 = (bits >> 2) & 1;
    const double pi = std::numbers::pi;
    const cd z = bits == 0 ? z000 : gate.respond(b1 * pi, b2 * pi, b3 * pi, 8, settle, 8);
    const int maj = (b1 + b2 + b3) >= 2;
    all = all && (spintronics::MajorityGate::bit(z, z000) == static_cast<bool>(maj));
    const cd ideal = z000 * ((b1 ? -1.0 : 1.0) + (b2 ? -1.0 : 1.0) + (b3 ? -1.0 : 1.0)) / 3.0;
    worst_mod = std::max(worst_mod, std::fabs(std::abs(z) / std::abs(ideal) - 1));
    worst_phase = std::max(worst_phase, std::fabs(std::arg(z / ideal)));
  }
  s.require("majority: all eight inputs give the majority's bit", all);
  s.check("majority: worst modulus against ideal superposition (±1, ±1/3)", worst_mod, 2e-2);
  s.check("majority: worst phase against ideal superposition", worst_phase, 2e-2, "rad");
  // Inverter.
  {
    const cd moved = g.drive({{src[0] + n / 2, 0, b0}}, {out}, 8, settle, 8).lock_in[0];
    const cd ratio = moved / single[0];
    s.check("inverter: half a wavelength reverses the sign (modulus)", std::abs(ratio) - 1, 1e-2);
    s.check("inverter: half a wavelength reverses the sign (phase from π)", std::fabs(std::fabs(std::arg(ratio)) - std::numbers::pi), 2e-2, "rad");
  }
  // Energy.
  {
    const auto r = g.drive({{src[0], 0, b0}, {src[1], 0, b0}, {src[2], 0, b0}}, {out}, 8, settle, 2, src[2] + 2, out + 10);
    std::printf("      energy downstream: %.4e J against Σ M_s V ω θ²/(2γ) = %.4e J\n", r.wave_energy, r.magnon_energy);
    s.check("energy: the wave's magnetic energy against Σ (M_s V ω/(2γ)) θ²", r.wave_energy / r.magnon_energy - 1, 5e-3);
  }
  std::printf("      a wave of cone angle 0.05 carries %.3e W, %.3e J in 1 ns (transducers excluded)\n", g.wave_power(0.05), g.wave_power(0.05) * 1e-9);
  return s.done();
}
