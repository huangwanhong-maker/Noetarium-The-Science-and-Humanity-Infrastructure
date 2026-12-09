#pragma once
// physical_computing::spintronics: the stochastic magnetic tunnel junction, a magnet that flips by itself.
//
// The substrate. The tunnel junction of macrospin.hpp with a free layer whose barrier is a few k_B T, so that the
// thermal field reverses it at random: its resistance is a telegraph signal whose mean is set by a current or a
// field. It is the random source of p-bits (the probabilistic family uses it; this header is the device).
//
// The model, at two levels.
// - The macrospin: the Landau–Lifshitz–Gilbert equation with Slonczewski's torque and Brown's thermal field (physis
//   electromagnetism), axially symmetric. A field B_a along the axis and a current I (the polariser along the
//   axis) bias the magnet by h = B_a/B_K + I/I_c0; for this geometry the torque acts on the polar angle exactly as a
//   field does (physis), so the equilibrium of x = m_z is Boltzmann's, ∝ e^{Δ(x² + 2hx)} on [−1, 1] (Brown 1963).
//   The read-out is the state s = ±1 with hysteresis: s becomes −1 when x falls below −x_t and +1 when it rises
//   above +x_t. The mean dwell in s = +1 is then exactly the mean first-passage time from +x_t to −x_t (physis
//   axial_first_passage_time), and s is a renewal process.
// - The telegraph reduction: s flips with the rates W₊(h) = 1/τ₊(h) and W₋(h) = 1/τ₋(h) = W₊(−h) of the
//   macrospin's exact dwell times, tabulated in h and interpolated in log τ, the dwells taken exponential (the
//   reduction's assumption, good when Δ is several units). A time-varying bias is followed by thinning
//   (Lewis and Shedler 1979), so its samples are exact for the reduced process.
// - Linear response of the reduction to h(t) = h₁ cos Ωt: d⟨s⟩/dt = −2r⟨s⟩ + 2rc h(t) with r = W₊(0) and
//   c = d ln τ₊/dh at 0, so ⟨s⟩ = A cos(Ωt − φ), A = 2rc h₁/√(4r² + Ω²), tan φ = Ω/(2r) (McNamara and Wiesenfeld
//   1989); the signal-to-noise ratio of the output at Ω is SNR = (π/2) r c² h₁² to leading order in h₁, which, at a
//   field fixed in tesla, peaks at a temperature: stochastic resonance.
// State: m (unit), s, t. Parameters as macrospin.hpp's JunctionParameters; the default is the same cell with B_K
// lowered so that Δ = 1.5 at 300 K (declared), its other defaults those of macrospin.hpp.
// Noise: the thermal field and the telegraph's draws from calx keyed streams.
// Integrator: Heun's method by rotations (physis); the step defaults to 0.05/(γ B_K) and at most 2·10⁻³ τ_N.
// Limits: those of macrospin.hpp; the telegraph reduction ignores the dwells' departure from the exponential at
// low Δ; no 1/f noise, no correlations between junctions, no variation from junction to junction.
// Checks: tests/check_stochastic_junction.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include "calx/quadrature/gauss_kronrod.hpp"
#include "calx/random/stream.hpp"
#include "physical_computing/runtime/backend.hpp"
#include "physical_computing/spintronics/macrospin.hpp"
#include "physis/electromagnetism/magnetisation.hpp"

namespace physical_computing::spintronics {

// The default stochastic cell: macrospin.hpp's, B_K lowered to give Δ = 1.5 at 300 K.
inline JunctionParameters low_barrier_junction(double stability = 1.5) {
  JunctionParameters p;
  p.anisotropy_field = 2 * stability * physis::units::si::boltzmann * p.temperature / (p.saturation_magnetisation * p.volume());
  return p;
}

// What a stretch of evolution recorded.
struct TelegraphRecord {
  double duration = 0;                      // s
  double integral_projection = 0;           // ∫ m_z dt, s
  double integral_state = 0;                // ∫ s dt, s
  std::vector<double> dwell_up, dwell_down;  // completed dwells, s
};

class StochasticJunction final : public runtime::Backend {
 public:
  explicit StochasticJunction(JunctionParameters p = low_barrier_junction(), double threshold = 0.5, double step = 0) : p_(p), xt_(threshold) {
    if (!(threshold > 0 && threshold < 1)) throw std::invalid_argument("physical_computing::spintronics::StochasticJunction: a threshold in (0, 1)");
    if (!(p_.temperature > 0)) throw std::invalid_argument("physical_computing::spintronics::StochasticJunction: a positive temperature");
    dt_ = step > 0 ? step : std::min(0.05 / (p_.gyromagnetic_ratio * p_.anisotropy_field), 2e-3 * p_.neel_time());
    reset(0);
  }

  const JunctionParameters& parameters() const { return p_; }
  double step_size() const { return dt_; }
  double threshold() const { return xt_; }
  int state() const { return s_; }
  double projection() const { return m_[2]; }
  // The reduced bias h of a current and a field along the axis.
  double bias(double current, double field) const { return field / p_.anisotropy_field + current / p_.critical_current(); }

  // Evolves for `duration` under a current (A) and a field along the axis (T), recording into `rec` if given.
  void evolve(double current, double field, double duration, TelegraphRecord* rec = nullptr) {
    auto mag = p_.macrospin(current, true);
    mag.applied_field = {0, 0, field};
    const long n = std::max(1L, static_cast<long>(std::llround(duration / dt_)));
    const double h = duration / n;
    for (long k = 0; k < n; k++) {
      const double x0 = m_[2];
      physis::electromagnetism::step(mag, m_, h, &rng_);
      const double x1 = m_[2];
      since_ += h, t_ += h;
      if (rec) rec->integral_projection += 0.5 * h * (x0 + x1), rec->integral_state += h * s_;
      if ((s_ > 0 && x1 < -xt_) || (s_ < 0 && x1 > xt_)) {
        if (rec && counted_) (s_ > 0 ? rec->dwell_up : rec->dwell_down).push_back(since_);
        s_ = -s_, since_ = 0, counted_ = true;
      }
    }
    if (rec) rec->duration += duration;
  }

  // Exact forms of the macrospin (physis): the equilibrium ⟨m_z⟩, the equilibrium ⟨sign m_z⟩ and the mean dwell
  // of the thresholded state (up: from +x_t to −x_t), at bias h and the parameters' temperature.
  double exact_mean_projection(double h) const { return physis::electromagnetism::axial_mean(p_.stability(), h); }
  double exact_mean_sign(double h) const {
    const double sg = p_.stability(), top = sg * (1 + 2 * std::fabs(h));
    auto w = [&](double x) { return std::exp(sg * (x * x + 2 * h * x) - top); };
    const double up = calx::quadrature::integrate(w, 0.0, 1.0, 1e-300, 1e-12).value, down = calx::quadrature::integrate(w, -1.0, 0.0, 1e-300, 1e-12).value;
    return (up - down) / (up + down);
  }
  double exact_dwell(double h, bool up) const {
    return physis::electromagnetism::axial_first_passage_time(p_.stability(), h, p_.neel_time(), up ? xt_ : -xt_, up ? -xt_ : xt_);
  }
  // The mean of the thresholded state, a renewal process: (τ₊ − τ₋)/(τ₊ + τ₋).
  double exact_mean_state(double h) const {
    const double tu = exact_dwell(h, true), td = exact_dwell(h, false);
    return (tu - td) / (tu + td);
  }

  // Backend: one input (the current, A), outputs the state s and m_z.
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "spintronics", d.substrate = "stochastic magnetic tunnel junction";
    d.accepts = {tasks::Kind::phenomenon, tasks::Kind::function};
    d.inputs = {{"current", "A"}};
    d.outputs = {{"state", "1"}, {"m·p", "1"}};
    d.time_scale = exact_dwell(0, true);
    d.materials.materials = {{"cobalt", "CoFeB free and reference layers"}, {"boron", "CoFeB"}, {"magnesium", "MgO tunnel barrier"},
                             {"platinum group metals", "spacers and seeds (Ru, Pt)"}, {"tantalum", "buffer and capping layers"},
                             {"silicon metal", "the substrate and its transistors"}};
    d.materials.hazards = {"cobalt compounds: sensitising, carcinogenic category 1B as dusts (EU CLP)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.model = "macrospin LLG with Slonczewski's torque and Brown's thermal field (physis); telegraph reduction with the exact Néel–Brown dwells";
    d.limits = {"one macrospin, axially symmetric", "exponential dwells assumed by the reduction", "no 1/f noise", "illustrative parameters"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, t_ = 0, since_ = 0, counted_ = false, m_ = {0, 0, 1}, s_ = 1, rng_ = calx::random::Stream(seed, 0x534D, 0, 0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != 1) throw std::invalid_argument("physical_computing::spintronics::StochasticJunction::apply: one input, the current");
    evolve(inputs[0], 0, duration);
  }
  std::vector<double> read() const override { return {static_cast<double>(s_), m_[2]}; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance pr;
    pr.kind = runtime::BackendKind::simulator, pr.family = "spintronics", pr.substrate = "stochastic magnetic tunnel junction";
    pr.model = "macrospin LLG with thermal field", pr.version = "0.1 (ADR 0076)", pr.seed = seed_;
    pr.conditions = {{"stability factor", p_.stability()}, {"threshold", xt_}, {"temperature (K)", p_.temperature}};
    return pr;
  }

 private:
  JunctionParameters p_;
  double xt_ = 0.5, dt_ = 0, t_ = 0, since_ = 0;
  bool counted_ = false;
  physis::electromagnetism::Vec3 m_{0, 0, 1};
  int s_ = 1;
  std::uint64_t seed_ = 0;
  calx::random::Stream rng_{0, 0x534D, 0, 0};
};

// The telegraph reduction, with the dwells of a StochasticJunction tabulated on [−h_max, h_max].
class TelegraphJunction {
 public:
  TelegraphJunction(const StochasticJunction& junction, double h_max, int points = 161) : hmax_(h_max) {
    if (!(h_max > 0 && points >= 5)) throw std::invalid_argument("physical_computing::spintronics::TelegraphJunction: h_max > 0 and at least 5 points");
    log_tau_.resize(points);
    for (int i = 0; i < points; i++) log_tau_[i] = std::log(junction.exact_dwell(-h_max + 2 * h_max * i / (points - 1), true));
    hstep_ = 2 * h_max / (points - 1);
  }
  // The rates W₊(h) (leaving +1) and W₋(h) = W₊(−h), s⁻¹.
  double rate_up(double h) const { return std::exp(-interp(h)); }
  double rate_down(double h) const { return std::exp(-interp(-h)); }
  // r = W₊(0) and c = d ln τ₊/dh at 0 (by the central difference of the table, of error O(Δh²)).
  double rate() const { return rate_up(0); }
  double coupling() const { return (interp(hstep_) - interp(-hstep_)) / (2 * hstep_); }
  // Linear response's amplitude and lag to h₁ cos Ωt, and the SNR at Ω to leading order.
  double response_amplitude(double h1, double omega) const {
    const double r = rate();
    return 2 * r * coupling() * h1 / std::sqrt(4 * r * r + omega * omega);
  }
  double response_lag(double omega) const { return std::atan2(omega, 2 * rate()); }
  double signal_to_noise(double h1) const { return 0.5 * std::numbers::pi * rate() * coupling() * coupling() * h1 * h1; }

  // Samples s(t) under h(t) from t₀ for `duration` by thinning, starting in state s; `on_flip(t, new state)` is
  // called at each flip. Returns the final state. |h(t)| ≤ h_max is required.
  template <class Bias, class OnFlip>
  int sample(Bias&& h, int s, double t0, double duration, calx::random::Stream& rng, OnFlip&& on_flip) const {
    double bound = 0;
    for (std::size_t i = 0; i < log_tau_.size(); i++) bound = std::max(bound, std::exp(-log_tau_[i]));
    bound *= 1.01;  // room for the interpolant between the table's points
    double t = t0;
    const double end = t0 + duration;
    while (true) {
      t += rng.exponential() / bound;
      if (t >= end) return s;
      const double hh = h(t);
      if (std::fabs(hh) > hmax_ * (1 + 1e-12)) throw std::invalid_argument("physical_computing::spintronics::TelegraphJunction::sample: |h| beyond the table");
      const double w = s > 0 ? rate_up(hh) : rate_down(hh);
      if (rng.uniform() * bound < w) {
        s = -s;
        on_flip(t, s);
      }
    }
  }

 private:
  double interp(double h) const {
    const double u = (h + hmax_) / hstep_;
    const int n = static_cast<int>(log_tau_.size());
    int i = std::clamp(static_cast<int>(std::floor(u)), 0, n - 2);
    // cubic Lagrange interpolation on four points where possible (error O(Δh⁴)), linear at the ends.
    if (i >= 1 && i <= n - 3) {
      const double x = u - i;
      const double p0 = log_tau_[i - 1], p1 = log_tau_[i], p2 = log_tau_[i + 1], p3 = log_tau_[i + 2];
      return p1 + 0.5 * x * (p2 - p0 + x * (2 * p0 - 5 * p1 + 4 * p2 - p3 + x * (3 * (p1 - p2) + p3 - p0)));
    }
    const double x = u - i;
    return log_tau_[i] + x * (log_tau_[i + 1] - log_tau_[i]);
  }
  double hmax_, hstep_ = 0;
  std::vector<double> log_tau_;
};

}  // namespace physical_computing::spintronics
