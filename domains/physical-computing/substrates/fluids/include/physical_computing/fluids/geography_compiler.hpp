// The geography compiler: a tank's floor designed by the adjoint so that its waves compute a wanted map, and the
// limit of what a floor alone can compute (the author's manuscripts "Towards programmable fluid computation", §5,
// and "Programming geography: fluid computing materials", §2 and §5).
//
// 1. The compiler (DualFrequencyRouter). Long surface waves on a floor of depth H(x) obey the damped wave equation
//    η_tt + μ η_t = ∇·(g H ∇η) + s (physis's HeterogeneousWave, reflecting walls). A source port is driven by a
//    tone at f₁ or at f₂; two output ports A and B, mirror images about the tank's midline, collect the energy
//    E_P(f) = Σ_n η_P(t_n)² over a late window. The design asks for f₁ at A and f₂ at B:
//
//      J = ln(E_A(f₁)/E_B(f₁)) + ln(E_B(f₂)/E_A(f₂)),   the two contrasts in decibels being 10 log₁₀ of each ratio.
//
//    The floor in a design region is H = H_min + (H_max − H_min)(1 + tanh z)/2 per cell (bounds by construction).
//    The gradient of J with respect to every z at once costs one forward and one adjoint solve per tone
//    (HeterogeneousWave::gradient, exact for the discrete J; the chain rule through a = g H and the tanh is
//    exact), and the floor is compiled by normalised gradient ascent, its step halved whenever J falls. On a flat floor the mirror symmetry makes
//    both contrasts exactly zero; the gradient is antisymmetric under the mirror and breaks it. A compiled floor
//    stays a linear, time-invariant medium, so it is reciprocal: the response at B to an impulse at A equals the
//    response at A to one at B (a check). It can sort frequencies; it cannot isolate one direction from the other.
//    Declared from the manuscript: a 0.64 m square tank, tones of 3.2 Hz and 6.2 Hz, H_max = 0.25 m. Changed, with
//    the reason: H_min = 0.05 m (not 0.02 m), so that the shortest wave (6.2 Hz over the shallowest floor,
//    λ = √(g H_min)/f₂ ≈ 0.11 m) spans five cells of the 32 × 32 grid; at 0.02 m it would span fewer than four.
//
// 2. The no-go and its rescue (SillChannel). In a channel of length L on the manuscript's floor
//    H(x) = 0.085 − 0.055 exp(−((x − 0.5)/0.14)²) + 0.015 sin(2πx/L) m (its suite PG1), two wave-makers at
//    x = 0.34 and 0.66 m send Gaussian pulses weighted by bits b₁, b₂ ∈ {0, 1} toward the shallow sill at 0.5 m,
//    and probes read η at declared places and times. While the medium is linear the responses obey exactly
//    y(1,1) + y(0,0) = y(1,0) + y(0,1), whatever the floor; so every affine readout ŷ satisfies
//    ŷ(1,1) + ŷ(0,0) − ŷ(1,0) − ŷ(0,1) = 0, and on the signed XOR targets (−1, +1, +1, −1) its mean squared error
//    is at least 1 (the parity vector's component, which the readout cannot reach), attained by least squares.
//    The rescue: a physical nonlinearity at the sill. Here it is the Borda–Carnot loss of a sudden expansion: water
//    leaving the shallow sill for deeper water loses the head ΔE = (1 − H_from/H_to)² u_from²/(2g), u_from its
//    speed on the shallow side (the Borda–Carnot loss; e.g. Chow 1959, Open-Channel Hydraulics; written from
//    memory, to be checked), applied on every face where the flow passes from a shallower to a deeper cell, none on
//    contraction (declared). The loss is quadratic in the flow, so the superposition defect
//    ‖y(1,1) − y(1,0) − y(0,1) + y(0,0)‖/‖y(1,1)‖ grows in proportion to the drive amplitude while it is small
//    (a check). In PG1's head-on arrangement the two pulses' flows oppose each other where their heights add, so a
//    loss that reads the flow sees little of their product: the defect stays near 10⁻⁴ (the check prints it, with
//    the held-out XOR accuracy under probe noise). The manuscript's own rescue (nonlinear Saint-Venant fluxes and a compliant sill
//    N(η) = −β η³/(η₀² + η²)) is not reproduced: its sill law has no stated mechanism, and the Saint-Venant
//    advection belongs to physis's continuum/shallow_water.hpp.
//
//    The channel's scheme is the flux form of programmable_tank.hpp in one dimension: η_t = −∂_x q,
//    q_t = −g H ∂_x η − r q − k(q) q + τ, with the face friction k(q) = H_f K |q|/(2 H_from² Δx) taken from the
//    flux at the previous half step, so the discrete energy Q obeys an exact dissipation identity (checked).
//    Provisional: to move to physis with the two-dimensional flux form.
//
// Limits: linear long waves (no dispersion, no Saint-Venant advection); reflecting walls (the router's ports read
// standing as well as travelling waves; no absorbing layer); the Borda–Carnot loss is quasi-steady (applied to an
// unsteady flow face by face); a declared uniform damping. Checks: tests/check_geography_compiler.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <physis/continuum/adjoint_design.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

struct DualFrequencyRouterOptions {
  double side = 0.64;                 // m, a square tank (the manuscript's)
  std::size_t n = 32;                 // cells per side
  double depth_min = 0.05, depth_max = 0.25;  // m (H_min changed from 0.02, see the opening comment)
  double damping = 1.5;               // μ, 1/s (declared)
  double f1 = 3.2, f2 = 6.2;          // Hz (the manuscript's)
  double duration = 3.0;              // s
  double window_start = 1.5;          // s: E_P sums from here to the end
  double ramp = 0.5;                  // s: the tone rises as sin² over this time
  // Ports as cell indices (i, j); A and B mirror images about the midline j ↔ n − 1 − j; the source drives the two
  // cells (source_i, n/2 − 1) and (source_i, n/2) alike, so that it lies on the midline.
  std::size_t source_i = 3;
  std::size_t port_i = 28, port_a_j = 24, port_b_j = 7;
  // The design region: cells with design_lo ≤ i < design_hi (all j).
  std::size_t design_lo = 6, design_hi = 26;
};

class DualFrequencyRouter {
 public:
  using Vector = std::vector<double>;

  explicit DualFrequencyRouter(const DualFrequencyRouterOptions& o) : o_(o) {
    if (o.n < 8 || !(o.depth_min > 0 && o.depth_max > o.depth_min) || o.design_hi > o.n || o.design_lo >= o.design_hi ||
        o.n % 2 != 0 || o.source_i >= o.n || o.port_i >= o.n || o.port_a_j >= o.n || o.port_b_j != o.n - 1 - o.port_a_j)
      throw std::invalid_argument("physical_computing::fluids::DualFrequencyRouter: an even grid, ports inside, B the mirror of A, a design region inside");
    for (std::size_t j = 0; j < o.n; j++)
      for (std::size_t i = o.design_lo; i < o.design_hi; i++) design_.push_back(j * o.n + i);
    // The step: 0.9 of the stable limit for the deepest floor allowed, fixed for every design.
    const double dx = o.side / static_cast<double>(o.n), cmax2 = standard_gravity * o.depth_max;
    h_ = 0.9 * 2 / std::sqrt(8 * cmax2 / (dx * dx));
    steps_ = static_cast<std::size_t>(std::ceil(o.duration / h_));
    window_ = static_cast<std::size_t>(std::ceil(o.window_start / h_));
  }

  std::size_t variables() const { return design_.size(); }
  const std::vector<std::size_t>& design_cells() const { return design_; }
  const DualFrequencyRouterOptions& options() const { return o_; }
  double step_size() const { return h_; }

  // The floor of a design z: H_mid outside the region, H(z) inside.
  Vector depth(const Vector& z) const {
    Vector H(o_.n * o_.n, 0.5 * (o_.depth_min + o_.depth_max));
    for (std::size_t k = 0; k < design_.size(); k++) H[design_[k]] = o_.depth_min + (o_.depth_max - o_.depth_min) * 0.5 * (1 + std::tanh(z[k]));
    return H;
  }
  physis::continuum::HeterogeneousWave medium(const Vector& z) const {
    Vector a = depth(z);
    for (double& v : a) v *= standard_gravity;
    return physis::continuum::HeterogeneousWave({o_.n, o_.n, o_.side, o_.side, h_}, a, Vector(o_.n * o_.n, o_.damping));
  }

  struct Evaluation {
    double J = 0;
    double contrast1_db = 0, contrast2_db = 0;  // 10 log₁₀ E_A(f₁)/E_B(f₁) and 10 log₁₀ E_B(f₂)/E_A(f₂)
    Vector gradient;                            // ∂J/∂z, when asked
  };

  Evaluation evaluate(const Vector& z, bool with_gradient = true) const {
    if (z.size() != design_.size()) throw std::invalid_argument("physical_computing::fluids::DualFrequencyRouter::evaluate: one variable per design cell");
    const auto w = medium(z);
    const std::size_t src0 = (o_.n / 2 - 1) * o_.n + o_.source_i, src1 = (o_.n / 2) * o_.n + o_.source_i;
    const std::size_t A = o_.port_a_j * o_.n + o_.port_i, B = o_.port_b_j * o_.n + o_.port_i;
    Evaluation ev;
    Vector dJda(o_.n * o_.n, 0.0);
    const double pi = 3.14159265358979323846;
    for (int tone = 0; tone < 2; tone++) {
      const double f = tone == 0 ? o_.f1 : o_.f2;
      auto forcing = [&](std::size_t n, Vector& s) {
        const double t = static_cast<double>(n) * h_, env = t < o_.ramp ? std::pow(std::sin(0.5 * pi * t / o_.ramp), 2) : 1.0;
        s[src0] = s[src1] = 0.5 * env * std::sin(2 * pi * f * t);
      };
      const auto eta = w.run(steps_, forcing);
      double ea = 0, eb = 0;
      for (std::size_t n = window_; n <= steps_; n++) ea += eta[n][A] * eta[n][A], eb += eta[n][B] * eta[n][B];
      const double sign = tone == 0 ? 1.0 : -1.0;  // J = ln(E_A/E_B) for f₁, ln(E_B/E_A) for f₂
      ev.J += sign * (std::log(ea) - std::log(eb));
      (tone == 0 ? ev.contrast1_db : ev.contrast2_db) = sign * 10 * std::log10(ea / eb);
      if (with_gradient) {
        const auto g = w.gradient(eta, [&](std::size_t n, const Vector& e, Vector& out) {
          if (n >= window_) out[A] = sign * 2 * e[A] / ea, out[B] = -sign * 2 * e[B] / eb;
        });
        for (std::size_t c = 0; c < dJda.size(); c++) dJda[c] += g.coefficient[c];
      }
    }
    if (with_gradient) {
      ev.gradient.resize(design_.size());
      for (std::size_t k = 0; k < design_.size(); k++) {
        const double th = std::tanh(z[k]);
        ev.gradient[k] = dJda[design_[k]] * standard_gravity * (o_.depth_max - o_.depth_min) * 0.5 * (1 - th * th);
      }
    }
    return ev;
  }

  // Normalised gradient ascent from z: each step moves the largest component by `rate` (z kept in [−3, 3]), the
  // rate halved after a step that lowered J. Leaves in z the best design met; returns J after each step.
  std::vector<double> compile(Vector& z, std::size_t iterations, double rate = 0.25) const {
    std::vector<double> history;
    auto ev = evaluate(z, true);
    Vector best = z;
    double best_J = ev.J;
    for (std::size_t it = 0; it < iterations; it++) {
      double peak = 0;
      for (double v : ev.gradient) peak = std::max(peak, std::abs(v));
      if (peak == 0) break;
      for (std::size_t k = 0; k < z.size(); k++) z[k] = std::clamp(z[k] + rate * ev.gradient[k] / peak, -3.0, 3.0);
      const double before = ev.J;
      ev = evaluate(z, true);
      history.push_back(ev.J);
      if (ev.J < before) rate *= 0.5;
      if (ev.J > best_J) best_J = ev.J, best = z;
    }
    z = best;
    return history;
  }

  // The height at cell `to` after a unit impulse of source at cell `from` at the first step, over the run.
  std::vector<double> impulse_response(const Vector& z, std::size_t from, std::size_t to) const {
    const auto eta = medium(z).run(steps_, [&](std::size_t n, Vector& s) { if (n == 0) s[from] = 1; });
    std::vector<double> out(eta.size());
    for (std::size_t n = 0; n < eta.size(); n++) out[n] = eta[n][to];
    return out;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "wave tank with a compiled floor (dual-frequency router)";
    d.accepts = {tasks::Kind::filter};
    d.inputs = {{"source tone", "m/s²"}};
    d.outputs = {{"port A height", "m"}, {"port B height", "m"}};
    d.time_scale = o_.side / std::sqrt(standard_gravity * o_.depth_min);
    d.materials.materials = {{"water", "the medium"}, {"acrylic (PMMA) or cast stone", "the compiled floor"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "damped long waves on a floor H(x) (physis::continuum::HeterogeneousWave), floor compiled by the discrete adjoint";
    d.limits = {"linear long waves", "reflecting walls", "uniform declared damping", "a reciprocal medium: no directional isolation"};
    return d;
  }

 private:
  DualFrequencyRouterOptions o_;
  std::vector<std::size_t> design_;
  double h_ = 0;
  std::size_t steps_ = 0, window_ = 0;
};

// The channel of the no-go and its rescue (PG1's floor and makers).
struct SillChannelOptions {
  double length = 1.0;      // m (PG1)
  std::size_t n = 64;       // cells (PG1)
  double friction = 0.35;   // r, 1/s (PG1's damping)
  bool borda_carnot = true; // the expansion loss on (the rescue) or off (the linear medium)
  bool step_sill = false;   // false: PG1's smooth floor; true: its sill made a block, depth 0.030 m (PG1's sill
                            // crest) over 0.45 ≤ x < 0.55 m and 0.085 + 0.015 sin(2πx/L) m elsewhere (declared): a
                            // sudden expansion at each end, where the smooth sill has none
  double maker_1 = 0.34, maker_2 = 0.66, maker_radius = 0.03;  // m
  double pulse_time = 0.05, pulse_width = 0.02;                // s: a Gaussian pulse of acceleration in time
  std::vector<double> probes{0.40, 0.45, 0.50, 0.55, 0.60};    // m
  std::vector<double> read_times{0.20, 0.25, 0.30};            // s
};

class SillChannel {
 public:
  using Vector = std::vector<double>;

  explicit SillChannel(const SillChannelOptions& o) : o_(o) {
    if (o.n < 8 || !(o.length > 0) || !(o.friction >= 0) || o.probes.empty() || o.read_times.empty())
      throw std::invalid_argument("physical_computing::fluids::SillChannel: cells, a length, probes and read times");
    dx_ = o.length / static_cast<double>(o.n);
    H_.resize(o.n);
    const double pi = 3.14159265358979323846;
    for (std::size_t i = 0; i < o.n; i++) {
      const double x = (i + 0.5) * dx_;
      H_[i] = o.step_sill ? (x >= 0.45 && x < 0.55 ? 0.030 : 0.085 + 0.015 * std::sin(2 * pi * x / o.length))
                          : 0.085 - 0.055 * std::exp(-std::pow((x - 0.5) / 0.14, 2)) + 0.015 * std::sin(2 * pi * x / o.length);
    }
    double hmax = *std::max_element(H_.begin(), H_.end());
    h_ = 0.5 * dx_ / std::sqrt(standard_gravity * hmax);  // half the 1-D stable limit 2/√ρ = Δx/√(g H)
    for (double t : o.read_times) read_steps_.push_back(static_cast<std::size_t>(std::llround(t / h_)));
    for (double x : o.probes) probe_cells_.push_back(std::min(o.n - 1, static_cast<std::size_t>(x / dx_)));
    end_ = *std::max_element(read_steps_.begin(), read_steps_.end());
  }

  const Vector& depth() const { return H_; }
  double step_size() const { return h_; }
  double cell_size() const { return dx_; }
  std::size_t features() const { return probe_cells_.size() * read_steps_.size(); }

  // The face loss coefficient K |q| / (2 H_from² Δx) · H_f for the flux q on face f (between cells f and f + 1):
  // non-zero only where the flow passes from a shallower cell to a deeper one.
  double borda_rate(std::size_t f, double q) const {
    if (!o_.borda_carnot || q == 0) return 0;
    const std::size_t from = q > 0 ? f : f + 1, to = q > 0 ? f + 1 : f;
    if (!(H_[from] < H_[to])) return 0;
    const double K = std::pow(1 - H_[from] / H_[to], 2), Hf = 0.5 * (H_[f] + H_[f + 1]);
    return Hf * K * std::abs(q) / (2 * H_[from] * H_[from] * dx_);
  }

  struct State {
    Vector eta, q;  // cells, faces (n − 1)
  };
  State rest() const { return {Vector(o_.n, 0.0), Vector(o_.n - 1, 0.0)}; }

  // The face force of the two makers at time t with bits b and amplitude A (m/s² at a maker's centre).
  Vector force(double t, double b1, double b2, double A) const {
    Vector tau(o_.n - 1, 0.0);
    const double pulse = A * std::exp(-0.5 * std::pow((t - o_.pulse_time) / o_.pulse_width, 2));
    for (std::size_t f = 0; f + 1 < o_.n; f++) {
      const double x = (f + 1) * dx_, Hf = 0.5 * (H_[f] + H_[f + 1]);
      const double w1 = std::exp(-0.5 * std::pow((x - o_.maker_1) / o_.maker_radius, 2)), w2 = std::exp(-0.5 * std::pow((x - o_.maker_2) / o_.maker_radius, 2));
      tau[f] = pulse * Hf * (b1 * w1 - b2 * w2);  // the makers push toward the sill from either side
    }
    return tau;
  }

  // One step; returns the face rates used (r + k) for the energy identity.
  Vector step(State& s, const Vector& tau) const {
    Vector rate(o_.n - 1);
    for (std::size_t f = 0; f + 1 < o_.n; f++) {
      const double Hf = 0.5 * (H_[f] + H_[f + 1]), grad = (s.eta[f + 1] - s.eta[f]) / dx_;
      rate[f] = o_.friction + borda_rate(f, s.q[f]);
      const double half = 0.5 * rate[f] * h_;
      s.q[f] = ((1 - half) * s.q[f] + h_ * (-standard_gravity * Hf * grad + tau[f])) / (1 + half);
    }
    for (std::size_t i = 0; i < o_.n; i++) {
      const double left = i > 0 ? s.q[i - 1] : 0.0, right = i + 1 < o_.n ? s.q[i] : 0.0;
      s.eta[i] += h_ * (left - right) / dx_;
    }
    return rate;
  }
  // Q = ½ Σ q²/(g H_f) + ½ Σ η_before η_after (times Δx), the scheme's energy.
  double invariant(const State& before, const State& after) const {
    double k = 0, p = 0;
    for (std::size_t f = 0; f + 1 < o_.n; f++) k += 0.5 * after.q[f] * after.q[f] / (standard_gravity * 0.5 * (H_[f] + H_[f + 1]));
    for (std::size_t i = 0; i < o_.n; i++) p += 0.5 * before.eta[i] * after.eta[i];
    return (k + p) * dx_;
  }

  // The probe readings (each probe at each read time) for bits (b₁, b₂) at amplitude A, from rest.
  Vector respond(double b1, double b2, double A) const {
    State s = rest();
    Vector y;
    y.reserve(features());
    std::vector<Vector> snapshots;
    for (std::size_t n = 1; n <= end_; n++) {
      step(s, force((n - 1) * h_, b1, b2, A));
      if (std::find(read_steps_.begin(), read_steps_.end(), n) != read_steps_.end()) snapshots.push_back(s.eta);
    }
    for (const auto& e : snapshots)
      for (std::size_t c : probe_cells_) y.push_back(e[c]);
    return y;
  }

  // ‖y(1,1) − y(1,0) − y(0,1) + y(0,0)‖ / ‖y(1,1)‖.
  double superposition_defect(double A) const {
    const Vector y00 = respond(0, 0, A), y10 = respond(1, 0, A), y01 = respond(0, 1, A), y11 = respond(1, 1, A);
    double d = 0, n = 0;
    for (std::size_t k = 0; k < y11.size(); k++) d += std::pow(y11[k] - y10[k] - y01[k] + y00[k], 2), n += y11[k] * y11[k];
    return std::sqrt(d / n);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "channel over a sill (XOR by the expansion loss)";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"maker 1 bit", "1"}, {"maker 2 bit", "1"}};
    for (std::size_t k = 0; k < features(); k++) d.outputs.push_back({"probe reading " + std::to_string(k), "m"});
    d.time_scale = o_.length / std::sqrt(standard_gravity * 0.085);
    d.materials.materials = {{"water", "the medium"}, {"cast stone or acrylic", "the channel and its sill"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "linear long waves in flux form with the Borda–Carnot loss of a sudden expansion at the sill (quadratic in the flow)";
    d.limits = {"no Saint-Venant advection", "quasi-steady expansion loss", "no loss on contraction (declared)"};
    return d;
  }

 private:
  SillChannelOptions o_;
  double dx_ = 0, h_ = 0;
  Vector H_;
  std::vector<std::size_t> read_steps_, probe_cells_;
  std::size_t end_ = 0;
};

}  // namespace physical_computing::fluids
