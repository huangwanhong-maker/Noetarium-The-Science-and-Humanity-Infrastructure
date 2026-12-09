// Heat that arrives: Cattaneo–Vernotte waveguides, their time of flight and attenuation, and a junction of equal
// arms on which pulses meet (the monograph's time-of-flight coincidence gate, ch14 §"Hyperbolic Cattaneo–Vernotte
// Heat Waves" and its corollary on second-sound pulse-collision logic).
//
// The model. A one-dimensional medium obeying C ∂ₜT + ∂ₓq = 0 and τ ∂ₜq + q = −κ ∂ₓT (physis's
// continuum/hyperbolic_heat.hpp, after Cattaneo 1948, Vernotte 1958 and Joseph and Preziosi 1989). A front travels
// at v = √(α/τ), α = κ/C, and its jump falls as e^{−t/(2τ)} = e^{−x/ℓ}, ℓ = 2vτ = 2√(ατ): this is the monograph's
// ℓ_att, and its unrepeatered length L_max = 2ℓ is where a front keeps e^{−2} of its height. Modes of wavenumber
// k > k_c = 1/ℓ oscillate at Ω = v√(k² − k_c²): phase velocity Ω/k < v, group velocity v²k/Ω > v (the monograph
// states both); no signal outruns the front, which moves at v exactly. Fourier's law (τ = 0) answers a wall step
// with ΔT erfc(x/(2√(αt))), non-zero at every x for every t > 0: no front at all.
//
// The junction. N equal arms of length L meet at one node with no heat capacity of its own; the first `inputs` arms
// are driven at their outer ends by rectangular temperature pulses (height ΔT for a width Δt_p, at t = 0) when their
// bit is 1, and held at the ambient temperature otherwise; the other arms end transparent (the medium beyond at rest
// at the ambient temperature, so nothing returns from them). Continuity of temperature and conservation of heat at
// the node give, in Riemann variables R = T + q/(Cv) moving in and L = T − q/(Cv) moving out of each arm, the
// junction temperature T_J = (1/N) Σ R_in and L_out = 2T_J − R_in (a scattering matrix (2/N)·1 − I). A front of
// height a arriving on one arm therefore raises the node by (2/N)·a: by a on a line (N = 2), by (2/3)·a on a T
// with an outlet arm (N = 3). The monograph's corollary takes the line's value, ΔT_junc = (x₁ + x₂) ΔT_p e^{−L/ℓ},
// and a threshold 1.5 ΔT_p e^{−L/ℓ}; on a three-arm T the coincidence reaches only (4/3) ΔT_p e^{−L/ℓ} and that
// threshold never fires (the check shows it, and that 1.5·(2/N) ΔT_p e^{−L/ℓ} restores the gate).
//
// The integrator. Characteristics at Courant number 1 on every arm (nodes spaced vΔt, R and L shifted one node a
// step) with the relaxation q ← q e^{−h/τ} done exactly in two half steps about the shift (Strang), as physis's
// CattaneoCharacteristics; on two arms the junction is an interior node of that solver's line, and the check holds
// the two to rounding. A front arrives exactly on time with height ΔT((1 + e^{−Δt/(2τ)})/2)((1 + e^{−Δt/τ})/2)^{n−1}
// (times 2/N at the node) against the exact ΔT e^{−nΔt/(2τ)}: a relative error near Δt/(4τ) + tΔt/(8τ²). The
// enthalpy C dx (Σ_{arms} Σ_{j<n} T_j + (N/2) T_J) changes by the heat through the outer ends alone, to rounding.
//
// Dual phase lag (Tzou's law with a gradient lag τ_T, the monograph's eq. for ω±^DPL): modes propagate in a band
// k_min < k < k_max if and only if τ_T < τ_q; DualPhaseLag::band gives it in closed form.
//
// State and parameters (SI): T in K, q in W/m², κ in W/(m K), C in J/(m³ K), τ in s, lengths in m. No noise: the
// medium is deterministic (thermal fluctuations of a nanoscale arm are left out). Limits: one dimension, a linear
// law with constant properties, a junction without capacity or contact resistance, equal arms (equal impedance
// Cv); whether bulk silicon obeys the Cattaneo law at τ = 40 ps is not established, and the monograph's τ is an
// order of magnitude; the bit-rate–distance product 2α/(πΔt_p) is reported as the monograph writes it (it is the
// identity vℓ = 2α times 1/(πΔt_p)) and not derived here. Checks: tests/check_heat_waves.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <physis/continuum/hyperbolic_heat.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::thermal {

// A Cattaneo waveguide and what its closed forms say.
struct HeatWaveguide {
  physis::continuum::CattaneoMedium medium;

  // The monograph's bulk silicon at 300 K: α = 8.8e−5 m²/s and τ ≈ 40 ps (ch14, its table of regimes and EC1's α).
  // Only α and τ enter the speeds; κ = 148 W/(m K) is from memory (to be checked) and C = κ/α.
  static HeatWaveguide silicon_monograph() { return {{148.0, 148.0 / 8.8e-5, 4e-11}}; }

  double speed() const { return medium.wave_speed(); }                       // v, m/s
  double attenuation_length() const { return medium.attenuation_length(); }  // ℓ = 2√(ατ), m
  double arrival_time(double length) const { return length / speed(); }     // s
  double front_amplitude(double length) const { return std::exp(-length / attenuation_length()); }
  // The length over which a front keeps the fraction `visibility` of its height: ℓ ln(1/visibility); 2ℓ at e^{−2}.
  double unrepeatered_length(double visibility) const {
    if (!(visibility > 0 && visibility < 1)) throw std::invalid_argument("HeatWaveguide::unrepeatered_length: a visibility in (0, 1)");
    return attenuation_length() * std::log(1 / visibility);
  }
  // Ve = √(ατ)/d = ℓ/(2d).
  double vernotte(double d) const { return std::sqrt(medium.diffusivity() * medium.relaxation_time) / d; }
  // Ω(k) = v√(k² − k_c²) for k > k_c (rad/s); 0 at or below k_c, where both modes are overdamped.
  double frequency(double k) const {
    const double kc = medium.critical_wavenumber();
    return k > kc ? speed() * std::sqrt(k * k - kc * kc) : 0.0;
  }
  double phase_velocity(double k) const { return frequency(k) / k; }
  double group_velocity(double k) const { return speed() * speed() * k / frequency(k); }
  // Fourier's law (τ = 0) answering a wall step: the fraction erfc(x/(2√(αt))) of the step at x by time t.
  double fourier_fraction(double x, double t) const { return std::erfc(x / (2 * std::sqrt(medium.diffusivity() * t))); }
  // The monograph's bit-rate–distance product 2α/(πΔt_p) (b m/s), as written.
  double bit_rate_distance(double pulse_width) const { return 2 * medium.diffusivity() / (std::numbers::pi * pulse_width); }
};

// Tzou's dual-phase-lag law τ_q ∂ₜ²T + ∂ₜT = α∇²T + ατ_T ∂ₜ∇²T: the band of wavenumbers whose modes oscillate.
struct DualPhaseLag {
  double diffusivity = 0, flux_lag = 0, gradient_lag = 0;  // α (m²/s), τ_q (s), τ_T (s)

  // Whether the mode of wavenumber k oscillates: 4ατ_q k² > (1 + ατ_T k²)².
  bool propagates(double k) const {
    const double u = diffusivity * k * k, b = 1 + gradient_lag * u;
    return 4 * flux_lag * u > b * b;
  }
  // (k_min, k_max), k_max infinite when τ_T = 0; none when τ_T ≥ τ_q. With u = αk² the condition is
  // τ_T²u² + (2τ_T − 4τ_q)u + 1 < 0, whose roots are u± = (2τ_q − τ_T ± 2√(τ_q(τ_q − τ_T)))/τ_T², u₋u₊ = 1/τ_T².
  std::optional<std::pair<double, double>> band() const {
    if (!(diffusivity > 0 && flux_lag > 0 && gradient_lag >= 0)) throw std::invalid_argument("DualPhaseLag::band: α, τ_q > 0, τ_T ≥ 0");
    if (gradient_lag >= flux_lag) return std::nullopt;
    const double s = 2 * flux_lag - gradient_lag + 2 * std::sqrt(flux_lag * (flux_lag - gradient_lag));
    const double u_low = 1 / s, u_high = gradient_lag > 0 ? s / (gradient_lag * gradient_lag) : INFINITY;
    return std::pair{std::sqrt(u_low / diffusivity), std::sqrt(u_high / diffusivity)};
  }
};

// N equal arms meeting at a node, the first `inputs` driven by temperature pulses: the coincidence gate.
class PulseJunction {
 public:
  PulseJunction(const physis::continuum::CattaneoMedium& m, std::size_t arms, std::size_t inputs, double arm_length, std::size_t intervals, double ambient)
      : m_(m), arms_(arms), inputs_(inputs), n_(intervals), ambient_(ambient) {
    m_.validate();
    if (!(m_.relaxation_time > 0)) throw std::invalid_argument("PulseJunction: τ > 0 (Fourier's law has no fronts)");
    if (arms_ < 2 || inputs_ > arms_ || n_ < 2 || !(arm_length > 0)) throw std::invalid_argument("PulseJunction: two arms or more, at most as many inputs, two intervals or more, a positive length");
    dx_ = arm_length / static_cast<double>(n_);
    dt_ = dx_ / m_.wave_speed();
    launch(std::vector<int>(inputs_, 0), 0, 0);
  }

  // Resets the arms to rest at the ambient temperature and starts the pulses: input arm a is held at
  // ambient + height for 0 ≤ t < width when bits[a] is 1, at ambient otherwise. A width of infinity is a step.
  void launch(const std::vector<int>& bits, double height, double width) {
    if (bits.size() != inputs_) throw std::invalid_argument("PulseJunction::launch: one bit an input arm");
    bits_ = bits, height_ = height, width_ = width;
    R_.assign(arms_, std::vector<double>(n_ + 1, ambient_));
    L_ = R_;
    t_ = 0, in_ = 0, out_ = 0, steps_ = 0;
    outer_ends({});
  }

  double time() const { return t_; }
  double time_step() const { return dt_; }
  double spacing() const { return dx_; }
  std::size_t steps_taken() const { return steps_; }
  std::size_t arms() const { return arms_; }
  // The temperature at node j of arm a (j = 0 the outer end, j = intervals the junction).
  double temperature(std::size_t a, std::size_t j) const { return 0.5 * (R_[a][j] + L_[a][j]); }
  double junction_temperature() const { return temperature(0, n_); }
  // C dx (Σ_{arms} Σ_{j<n} T_j + (N/2) T_J) (J/m² of cross-section), and the heat through the input ends (in) and
  // out through the transparent ends since the launch: the first changes by the difference of the others alone.
  double energy_per_area() const {
    double s = 0;
    for (std::size_t a = 0; a < arms_; a++)
      for (std::size_t j = 0; j < n_; j++) s += temperature(a, j);
    s += 0.5 * static_cast<double>(arms_) * junction_temperature();
    return m_.heat_capacity * dx_ * s;
  }
  double heat_in() const { return in_; }
  double heat_out() const { return out_; }

  void step() {
    relax(0.5 * dt_);
    std::vector<double> leaving(arms_);
    for (std::size_t a = 0; a < arms_; a++) {
      auto &R = R_[a], &L = L_[a];
      leaving[a] = L[0];
      for (std::size_t j = n_; j > 0; j--) R[j] = R[j - 1];
      for (std::size_t j = 0; j < n_; j++) L[j] = L[j + 1];
    }
    double sum = 0;
    for (std::size_t a = 0; a < arms_; a++) sum += R_[a][n_];
    const double TJ = sum / static_cast<double>(arms_);
    for (std::size_t a = 0; a < arms_; a++) L_[a][n_] = 2 * TJ - R_[a][n_];
    t_ += dt_;
    steps_++;
    outer_ends(leaving);
    relax(0.5 * dt_);
  }

  // The largest rise of the junction above ambient from the launch to arrival + window (s), the pulses as given.
  double peak_rise(const std::vector<int>& bits, double height, double width, double window) {
    launch(bits, height, width);
    const double until = static_cast<double>(n_) * dt_ + window;
    double peak = 0;
    while (t_ < until - 1e-9 * dt_) {
      step();
      peak = std::fmax(peak, junction_temperature() - ambient_);
    }
    return peak;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "thermal", d.substrate = "Cattaneo–Vernotte waveguide junction of " + std::to_string(arms_) + " arms";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    for (std::size_t a = 0; a < inputs_; a++) d.inputs.push_back({"pulse at input arm " + std::to_string(a), "K"});
    d.outputs = {{"junction temperature", "K"}};
    d.time_scale = static_cast<double>(n_) * dt_;
    d.materials.materials = {{"silicon metal", "the waveguide, if it is bulk silicon as the monograph proposes"}};
    d.materials.hazards = {};
    d.model = "Cattaneo–Vernotte law on a star of equal arms, characteristics at Courant number 1 with exact relaxation (physis continuum/hyperbolic_heat)";
    d.limits = {"one dimension per arm, linear law, constant properties", "junction without capacity or contact resistance", "no thermal noise", "τ of a room-temperature solid is an order of magnitude"};
    return d;
  }

 private:
  void outer_ends(const std::vector<double>& leaving) {
    const double C = m_.heat_capacity;
    for (std::size_t a = 0; a < arms_; a++) {
      if (a < inputs_) {
        const double f = ambient_ + (bits_[a] && t_ < width_ ? height_ : 0.0);
        R_[a][0] = 2 * f - L_[a][0];
        if (!leaving.empty()) in_ += C * dx_ * 0.5 * (R_[a][0] - leaving[a]);
      } else {
        R_[a][0] = ambient_;
        if (!leaving.empty()) out_ += C * dx_ * 0.5 * (leaving[a] - R_[a][0]);
      }
    }
  }
  // T fixed, q multiplied by e^{−h/τ} at every node of every arm (the junction's fluxes scale alike, so Σ q stays 0).
  void relax(double h) {
    const double e = std::exp(-h / m_.relaxation_time);
    for (std::size_t a = 0; a < arms_; a++)
      for (std::size_t j = 0; j <= n_; j++) {
        const double T = 0.5 * (R_[a][j] + L_[a][j]), qt = 0.5 * (R_[a][j] - L_[a][j]) * e;
        R_[a][j] = T + qt, L_[a][j] = T - qt;
      }
  }

  physis::continuum::CattaneoMedium m_;
  std::size_t arms_, inputs_, n_;
  double ambient_, dx_ = 0, dt_ = 0;
  std::vector<int> bits_;
  double height_ = 0, width_ = 0;
  std::vector<std::vector<double>> R_, L_;
  double t_ = 0, in_ = 0, out_ = 0;
  std::size_t steps_ = 0;
};

}  // namespace physical_computing::thermal
