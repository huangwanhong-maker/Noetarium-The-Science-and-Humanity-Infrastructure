#pragma once
// physical_computing::spintronics: spin-wave logic, a waveguide carrying spin waves and the majority gate built on
// it (magnonics, the monograph's ch. 35).
//
// The substrate. A magnetic waveguide magnetised along a bias field; a transducer (an antenna) at a source excites
// a spin wave at frequency ω whose phase carries a bit (0 or π); waves from several sources superpose, and the
// phase of their sum at an output is the majority of the inputs when they arrive with equal amplitudes and phases
// (the inline majority gate; Khitun and Wang 2005, Fischer et al. 2017). A source moved by half a wavelength
// inverts its input.
//
// The model. The waveguide is physis's chain of exchange-coupled macrospin cells (electromagnetism: SpinChain)
// under the Landau–Lifshitz–Gilbert equation, magnetised along the bias field (z) with no anisotropy; its linear
// waves obey the discrete dispersion ω(k) = γ [B + (4A/(M_s a²))(1 − cos ka)] (physis), and the decay length is the
// exact |Im k|⁻¹ (physis chain_decay_length), which tends to v_g/(α ω) at small α. Each source is a transverse
// field b₀ cos(ωt + φ) on one cell, raised by a sin² ramp; the response at a cell is read by lock-in over whole
// periods, Z = (1/T) ∫ (m_x + i m_y) e^{−iωt} dt. The ends are absorbing: the damping rises quadratically to a
// declared value over a declared number of cells at each end.
// - Energy: for waves at one frequency on the dispersion relation, the magnetic energy (Zeeman and exchange) above
//   the uniform state is Σ_cells (M_s V ω/(2γ)) θ², θ the cone angle, to second order (the energy of a magnon
//   being ħω); the power a wave of cone angle θ carries is P = (M_s S ω/(2γ)) θ² v_g, S the cross-section.
// State: one unit vector per cell, the time. Parameters (WaveguideParameters): the material defaults are the
// monograph's table (ch. 35: YIG, M_s = 140 kA/m, A = 3.7 pJ/m, α = 5·10⁻⁵); the bias, the cell, the
// cross-section, the wavelength in cells and the absorbers are declared.
// Noise: none (the gate at zero temperature); thermal fields could be switched on through physis.
// Integrator: Heun's method by rotations (physis), the step 0.2/ω_max rounded to a whole number of steps per period;
// the drive is sampled at each step's midpoint (second order).
// Limits: exchange only (the dipolar terms of Kalinikos and Slavin's dispersion are left out, so the model is the
// short-wavelength, narrow-waveguide limit); one dimension (no width modes); linear regime by the choice of b₀; the
// transducers' energy and conversion are not modelled; ideal absorbers only approximately (their reflection is
// measured by the checks).
// Checks: tests/check_magnonic.cpp.

#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include "physical_computing/runtime/backend.hpp"
#include "physis/electromagnetism/magnetisation.hpp"

namespace physical_computing::spintronics {

struct WaveguideParameters {
  double saturation_magnetisation = 1.4e5;  // A/m, YIG (monograph ch. 35)
  double exchange_stiffness = 3.7e-12;      // J/m, YIG (monograph ch. 35)
  double damping = 5e-5;                    // YIG (monograph ch. 35)
  double field = 0.1;                       // bias along the magnetisation, T, declared
  double cell_size = 10e-9;                 // m, declared
  double width = 50e-9, thickness = 20e-9;  // cross-section, m, declared
  std::size_t cells_per_wavelength = 10;    // the operating wavelength, declared
  std::size_t absorber = 60;                // cells of each absorbing end, declared
  double absorber_damping = 0.5;            // the damping reached at each end, declared
  double gyromagnetic_ratio = physis::electromagnetism::si::electron_gyromagnetic_ratio;
};

struct WaveSource {
  std::size_t site = 0;   // the active cell driven
  double phase = 0;       // φ, rad
  double amplitude = 0;   // b₀, T
};

struct WaveResponse {
  std::vector<std::complex<double>> lock_in;  // Z at each output
  double wave_energy = 0;     // magnetic energy above the uniform state in the energy window at the end, J
  double magnon_energy = 0;   // Σ (M_s V ω/(2γ)) θ² over the same window, J
};

class SpinWaveWaveguide {
 public:
  explicit SpinWaveWaveguide(WaveguideParameters p = {}, std::size_t active = 120) : p_(p), active_(active) {
    if (!(p_.saturation_magnetisation > 0 && p_.exchange_stiffness > 0 && p_.damping >= 0 && p_.field > 0 && p_.cell_size > 0 &&
          p_.cells_per_wavelength >= 4 && active_ > 0))
      throw std::invalid_argument("physical_computing::spintronics::SpinWaveWaveguide: positive material, field and cell, and at least 4 cells a wavelength");
    chain_.cells = active_ + 2 * p_.absorber;
    chain_.cell_size = p_.cell_size, chain_.exchange_stiffness = p_.exchange_stiffness;
    chain_.material.saturation_magnetisation = p_.saturation_magnetisation, chain_.material.damping = p_.damping;
    chain_.material.gyromagnetic_ratio = p_.gyromagnetic_ratio, chain_.material.anisotropy_field = 0;
    chain_.material.volume = p_.cell_size * p_.width * p_.thickness, chain_.material.applied_field = {0, 0, p_.field};
    chain_.damping.assign(chain_.cells, p_.damping);
    for (std::size_t i = 0; i < p_.absorber; i++) {
      const double x = static_cast<double>(p_.absorber - i) / p_.absorber;  // 1 at the end, → 0 inwards
      const double a = p_.damping + (p_.absorber_damping - p_.damping) * x * x;
      chain_.damping[i] = a, chain_.damping[chain_.cells - 1 - i] = a;
    }
    chain_.drive.assign(chain_.cells, {0, 0, 0});
    k_ = 2 * std::numbers::pi / (p_.cells_per_wavelength * p_.cell_size);
    omega_ = physis::electromagnetism::chain_dispersion(chain_, p_.field, k_);
    const double dt = physis::electromagnetism::chain_stable_step(chain_, p_.field);
    per_period_ = static_cast<long>(std::ceil(2 * std::numbers::pi / (omega_ * dt)));
    dt_ = 2 * std::numbers::pi / (omega_ * per_period_);
  }

  const WaveguideParameters& parameters() const { return p_; }
  std::size_t active() const { return active_; }
  double wavenumber() const { return k_; }
  double frequency() const { return omega_; }  // rad/s
  double period() const { return 2 * std::numbers::pi / omega_; }
  double step_size() const { return dt_; }
  double group_velocity() const { return physis::electromagnetism::chain_group_velocity(chain_, k_); }
  double decay_length() const { return physis::electromagnetism::chain_decay_length(chain_, p_.field, omega_); }
  // The power a wave of cone angle θ carries, W.
  double wave_power(double theta) const {
    return p_.saturation_magnetisation * p_.width * p_.thickness * omega_ / (2 * p_.gyromagnetic_ratio) * theta * theta * group_velocity();
  }

  // Drives the sources from rest: the ramp and the settling in periods, then a lock-in over `window` periods at the
  // outputs (active cells). The energy window [e0, e1) of active cells is read at the end.
  WaveResponse drive(const std::vector<WaveSource>& sources, const std::vector<std::size_t>& outputs, double ramp_periods, double settle_periods,
                     double window_periods, std::size_t e0 = 0, std::size_t e1 = 0) {
    for (const auto& s : sources)
      if (s.site >= active_) throw std::invalid_argument("physical_computing::spintronics::SpinWaveWaveguide::drive: a source outside the active cells");
    for (auto o : outputs)
      if (o >= active_) throw std::invalid_argument("physical_computing::spintronics::SpinWaveWaveguide::drive: an output outside the active cells");
    std::vector<physis::electromagnetism::Vec3> m(chain_.cells, {0, 0, 1});
    const long n_ramp = std::lround(ramp_periods * per_period_), n_settle = std::lround(settle_periods * per_period_);
    const long n_win = std::lround(window_periods * per_period_), total = n_ramp + n_settle + n_win;
    const double tr = n_ramp * dt_;
    WaveResponse r;
    r.lock_in.assign(outputs.size(), {0, 0});
    auto sample = [&](double t, double w) {
      const std::complex<double> ref = std::polar(1.0, -omega_ * t);
      for (std::size_t j = 0; j < outputs.size(); j++) {
        const auto& v = m[p_.absorber + outputs[j]];
        r.lock_in[j] += w * std::complex<double>(v[0], v[1]) * ref;
      }
    };
    for (long k = 0; k < total; k++) {
      const double tm = (k + 0.5) * dt_;
      const double env = tm < tr ? std::pow(std::sin(0.5 * std::numbers::pi * tm / tr), 2) : 1.0;
      for (const auto& s : sources) chain_.drive[p_.absorber + s.site] = {s.amplitude * env * std::cos(omega_ * tm + s.phase), 0, 0};
      if (k >= n_ramp + n_settle) sample(k * dt_, k == n_ramp + n_settle ? 0.5 : 1.0);
      physis::electromagnetism::step(chain_, m, dt_);
      if (k == total - 1) sample(total * dt_, 0.5);
    }
    for (auto& z : r.lock_in) z /= static_cast<double>(n_win);
    for (auto& d : chain_.drive) d = {0, 0, 0};
    // Energy in the window, above the uniform state.
    const std::size_t a0 = p_.absorber + e0, a1 = p_.absorber + e1;
    const auto& mat = chain_.material;
    const double e_uniform = physis::electromagnetism::energy(mat, {0, 0, 1});
    const double bond = p_.exchange_stiffness * mat.volume / (p_.cell_size * p_.cell_size);
    for (std::size_t i = a0; i < a1; i++) {
      r.wave_energy += physis::electromagnetism::energy(mat, m[i]) - e_uniform;
      const double dx = m[i][0] - m[i + 1][0], dy = m[i][1] - m[i + 1][1], dz = m[i][2] - m[i + 1][2];
      r.wave_energy += bond * (dx * dx + dy * dy + dz * dz);
      r.magnon_energy += mat.saturation_magnetisation * mat.volume * omega_ / (2 * p_.gyromagnetic_ratio) * (m[i][0] * m[i][0] + m[i][1] * m[i][1]);
    }
    return r;
  }

  // The materials of a YIG waveguide on GGG with its antennas.
  static computer::Marks materials() {
    computer::Marks mk;
    mk.materials = {{"heavy rare earth elements", "yttrium of the YIG film and gadolinium of the GGG substrate"},
                    {"gallium", "gadolinium gallium garnet (GGG) substrate"}, {"copper", "microstrip antennas"}};
    mk.reuse = computer::Reuse::reusable;
    return mk;
  }

 private:
  WaveguideParameters p_;
  std::size_t active_;
  physis::electromagnetism::SpinChain chain_;
  double k_ = 0, omega_ = 0, dt_ = 0;
  long per_period_ = 0;
};

// The inline majority gate: three sources one wavelength apart and an output a whole number of wavelengths beyond;
// bit 0 is phase 0, bit 1 is phase π; the output's bit is that of the lock-in's sign against the response to
// (0, 0, 0).
class MajorityGate {
 public:
  explicit MajorityGate(WaveguideParameters p = {}, double drive = 2e-4, std::size_t first_source = 20, std::size_t output_wavelengths = 4)
      : guide_(p, first_source + (2 + output_wavelengths) * p.cells_per_wavelength + 20), b0_(drive) {
    const std::size_t n = p.cells_per_wavelength;
    sources_ = {first_source, first_source + n, first_source + 2 * n};
    output_ = first_source + (2 + output_wavelengths) * n;
  }
  SpinWaveWaveguide& guide() { return guide_; }
  const std::vector<std::size_t>& sources() const { return sources_; }
  std::size_t output() const { return output_; }
  // The lock-in at the output for three input phases (the default settling covers the transit from the first source).
  std::complex<double> respond(double phi1, double phi2, double phi3, double ramp = 8, double settle = 0, double window = 8) {
    if (settle == 0) settle = std::ceil(2 * (output_ - sources_[0]) * guide_.parameters().cell_size / guide_.group_velocity() / guide_.period()) + 4;
    const auto r = guide_.drive({{sources_[0], phi1, b0_}, {sources_[1], phi2, b0_}, {sources_[2], phi3, b0_}}, {output_}, ramp, settle, window);
    return r.lock_in[0];
  }
  // The gate's bit for three input bits, given the reference response to (0, 0, 0).
  static bool bit(std::complex<double> z, std::complex<double> reference) { return std::real(z / reference) < 0; }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "spintronics", d.substrate = "spin-wave majority gate";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"phase 1", "rad"}, {"phase 2", "rad"}, {"phase 3", "rad"}};
    d.outputs = {{"lock-in amplitude", "1"}};
    d.time_scale = guide_.period();
    d.materials = SpinWaveWaveguide::materials();
    d.model = "exchange spin waves on physis's LLG chain; inline majority by superposition (Khitun and Wang 2005; Fischer et al. 2017)";
    d.limits = {"exchange only, no dipolar dispersion", "one dimension", "linear regime", "transducers not modelled"};
    return d;
  }

 private:
  SpinWaveWaveguide guide_;
  double b0_;
  std::vector<std::size_t> sources_;
  std::size_t output_ = 0;
};

}  // namespace physical_computing::spintronics
