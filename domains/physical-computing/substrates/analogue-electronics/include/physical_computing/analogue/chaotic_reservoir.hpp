// A continuous-time recurrent network of leaky analogue integrators as a reservoir, tunable from contraction through
// the edge of chaos into self-generated chaos (substrates/analogue-electronics/README.md, simulator 3; the
// monograph's ch. 80 and its Suite EC17, Part B).
//
// The machine. N summing integrators of time constant τ, each followed by a saturating amplifier (a transconductance
// stage whose transfer is tanh), coupled through a sparse random resistor matrix W and driven by inputs through W_in:
//   τ ẋ = −x + φ(W x + W_in u(t) + b),   φ = tanh (φ = identity for the linear twin),
// the input held over each sample interval Δ (a zero-order hold, the inputs a sampled series). This is the
// continuous-time recurrent network of Hopfield (1984, PNAS 81, 3088) and Beer (1995); the leaky echo-state network
// x ← (1 − α)x + α tanh(W x + W_in u) (Jaeger, Lukoševičius, Popovici and Siewert 2007, Neural Networks 20, 335)
// is its Euler step with α = Δ/τ, and that map is what the monograph's Suite EC17 runs (α = 0.35). Both are offered:
// the analogue machine integrated by classical Runge–Kutta with `substeps` steps per sample, and the Euler map.
//
// Construction (after the monograph's EC17): W has entries N(0, 1) kept with probability `density`, scaled so its
// spectral radius is ρ (calx's general eigenvalues); W_in has entries uniform in [−s, s].
//
// What it answers:
// - drive(): the states at each sample, the rows a linear readout is fitted to (tyche/learning/readout.hpp);
// - conditional_lyapunov(): the largest Lyapunov exponent of the network driven by a given input (the tangent
//   dynamics τ δẋ = −δx + D(W δx), D = diag φ′ at the driven state, integrated beside the state and renormalised each
//   sample). Negative, the network forgets its initial state and is a function of the input's past (the echo-state
//   property, generalised synchronisation); positive, two copies driven alike part;
// - autonomous_lyapunov(): the same with no input, from a random state;
// - the linear twin (linear = true): the same W and W_in with φ the identity, stable while every eigenvalue of W has
//   real part below 1; the baseline compare() needs.
// The cube [−1, 1]^N is invariant for φ = tanh (each |φ| < 1, so ẋ_i points inward on each face).
//
// Limits: ideal integrators and amplifiers (no offsets, noise or finite bandwidth; analogue_computer.hpp holds those
// for netlists); inputs held, not filtered; the readout digital. Checks: tests/check_chaotic_reservoir.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::analogue {

enum class ReservoirScheme { runge_kutta, euler_map };

struct ReservoirOptions {
  std::size_t nodes = 100;
  std::size_t inputs = 1;
  double density = 0.12;          // probability of each coupling (the monograph's EC17)
  double spectral_radius = 0.85;  // ρ of W
  double input_scale = 0.35;      // W_in uniform in [−s, s] (the monograph's EC17)
  double bias_scale = 0;          // b uniform in [−s, s]; 0 for none
  double leak = 0.35;             // α = Δ/τ (the monograph's EC17)
  double sample_interval = 0.02;  // Δ, in the input's time unit
  std::size_t substeps = 2;       // Runge–Kutta steps per sample
  ReservoirScheme scheme = ReservoirScheme::runge_kutta;
  bool linear = false;            // the linear twin
  double node_power = 0;          // W per node, declared by the caller; 0 when unknown
  std::uint64_t seed = 1;
};

class ChaoticReservoir final : public runtime::Backend {
 public:
  explicit ChaoticReservoir(ReservoirOptions options = {}) : o_(options) {
    if (o_.nodes == 0 || o_.inputs == 0 || !(o_.density > 0) || o_.density > 1 || !(o_.spectral_radius >= 0) || !(o_.leak > 0) || o_.leak > 1 ||
        !(o_.sample_interval > 0) || o_.substeps == 0)
      throw std::invalid_argument("physical_computing::analogue::ChaoticReservoir: nodes, inputs, a density in (0, 1], ρ ≥ 0, a leak in (0, 1], Δ > 0, substeps ≥ 1");
    build();
    reset(o_.seed);
  }

  std::size_t size() const { return o_.nodes; }
  double time_constant() const { return o_.sample_interval / o_.leak; }
  const std::vector<double>& state() const { return x_; }
  void set_state(std::vector<double> x) {
    if (x.size() != size()) throw std::invalid_argument("physical_computing::analogue::ChaoticReservoir::set_state: one value per node");
    x_ = std::move(x);
  }
  // W as a dense matrix (for checks and for the exact solution of the linear twin).
  calx::linalg::Matrix coupling() const {
    calx::linalg::Matrix W(size());
    for (std::size_t i = 0; i < size(); i++)
      for (const auto& [j, w] : rows_[i]) W(i, j) = w;
    return W;
  }
  const calx::linalg::Rectangular& input_weights() const { return win_; }

  // τ ẋ = −x + φ(a), a = W x + W_in u + b; and the tangent field τ δẋ = −δx + φ′(a) ⊙ (W δx).
  void field(std::span<const double> u, const std::vector<double>& x, std::vector<double>& dx) const {
    const double inv_tau = 1 / time_constant();
    for (std::size_t i = 0; i < size(); i++) dx[i] = (-x[i] + phi(drive_at(i, u, x))) * inv_tau;
  }
  // One sample with the input u held.
  void step(std::span<const double> u) {
    if (u.size() != o_.inputs) throw std::invalid_argument("physical_computing::analogue::ChaoticReservoir::step: one value per input");
    if (o_.scheme == ReservoirScheme::euler_map) {
      std::vector<double> next(size());
      for (std::size_t i = 0; i < size(); i++) next[i] = (1 - o_.leak) * x_[i] + o_.leak * phi(drive_at(i, u, x_));
      x_ = std::move(next);
    } else {
      const double h = o_.sample_interval / static_cast<double>(o_.substeps);
      for (std::size_t s = 0; s < o_.substeps; s++) rk4(u, x_, h);
    }
    t_ += o_.sample_interval;
  }
  // The states after each sample of a series of input rows (rows × inputs, row-major), one row of states per sample.
  calx::linalg::Rectangular drive(std::span<const double> inputs) {
    const std::size_t rows = inputs.size() / o_.inputs;
    if (rows * o_.inputs != inputs.size()) throw std::invalid_argument("physical_computing::analogue::ChaoticReservoir::drive: whole rows of inputs");
    calx::linalg::Rectangular X(rows, size());
    for (std::size_t r = 0; r < rows; r++) {
      step(inputs.subspan(r * o_.inputs, o_.inputs));
      for (std::size_t i = 0; i < size(); i++) X(r, i) = x_[i];
    }
    return X;
  }
  // The largest Lyapunov exponent (per unit of the input's time) driven by the input rows, the first `washout`
  // samples discarded from the average; the state advances.
  double conditional_lyapunov(std::span<const double> inputs, std::size_t washout = 0) {
    const std::size_t rows = inputs.size() / o_.inputs;
    if (rows <= washout) throw std::invalid_argument("physical_computing::analogue::ChaoticReservoir::conditional_lyapunov: more samples than the washout");
    std::vector<double> v(size());
    calx::random::Stream rng(o_.seed, 0x6c6961u, 0, 0);
    for (double& e : v) e = rng.normal();
    normalise(v);
    double sum = 0;
    for (std::size_t r = 0; r < rows; r++) {
      const auto u = inputs.subspan(r * o_.inputs, o_.inputs);
      tangent_step(u, v);
      const double g = normalise(v);
      if (r >= washout) sum += std::log(g);
    }
    return sum / (static_cast<double>(rows - washout) * o_.sample_interval);
  }
  // With no input, from a random state of standard deviation 0.5.
  double autonomous_lyapunov(std::size_t samples, std::size_t washout) {
    calx::random::Stream rng(o_.seed, 0x61757475u, 0, 0);
    for (double& e : x_) e = 0.5 * rng.normal();
    const std::vector<double> zeros((samples + washout) * o_.inputs, 0.0);
    return conditional_lyapunov(zeros, washout);
  }

  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "analogue-electronics", d.substrate = o_.linear ? "linear analogue network (twin)" : "analogue recurrent network reservoir";
    d.accepts = {tasks::Kind::filter, tasks::Kind::flow};
    for (std::size_t k = 0; k < o_.inputs; k++) d.inputs.push_back({"input " + std::to_string(k), "input units"});
    for (std::size_t i = 0; i < size(); i++) d.outputs.push_back({"node " + std::to_string(i), "machine units"});
    d.time_scale = time_constant();
    d.power = o_.node_power * static_cast<double>(size());
    d.materials.materials = {{"silicon metal", "integrators and transconductance amplifiers"}, {"copper", "interconnect"}};
    d.model = o_.scheme == ReservoirScheme::euler_map ? "leaky echo-state map (Euler step of the analogue network)" : "continuous-time recurrent network τẋ = −x + tanh(Wx + W_in u), Runge–Kutta";
    d.limits = {"ideal integrators and amplifiers", "zero-order-held inputs", "digital readout"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed;
    x_.assign(size(), 0.0);
    t_ = 0;
  }
  // Inputs held for `duration`, rounded to whole samples.
  void apply(std::span<const double> inputs, double duration) override {
    const auto samples = static_cast<std::size_t>(std::llround(duration / o_.sample_interval));
    for (std::size_t k = 0; k < samples; k++) step(inputs);
  }
  std::vector<double> read() const override { return x_; }
  double time() const override { return t_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.kind = runtime::BackendKind::simulator;
    p.family = "analogue-electronics", p.substrate = describe().substrate, p.model = describe().model, p.version = "0.1 (ADR 0076)";
    p.seed = seed_;
    p.conditions = {{"N", static_cast<double>(o_.nodes)}, {"rho", o_.spectral_radius}, {"leak", o_.leak}, {"input scale", o_.input_scale}, {"density", o_.density}};
    return p;
  }

 private:
  double phi(double a) const { return o_.linear ? a : std::tanh(a); }
  double dphi(double a) const {
    if (o_.linear) return 1;
    const double t = std::tanh(a);
    return 1 - t * t;
  }
  double drive_at(std::size_t i, std::span<const double> u, const std::vector<double>& x) const {
    double a = bias_.empty() ? 0.0 : bias_[i];
    for (const auto& [j, w] : rows_[i]) a += w * x[j];
    for (std::size_t k = 0; k < o_.inputs; k++) a += win_(i, k) * u[k];
    return a;
  }
  void rk4(std::span<const double> u, std::vector<double>& x, double h) const {
    const std::size_t n = size();
    std::vector<double> k1(n), k2(n), k3(n), k4(n), y(n);
    field(u, x, k1);
    for (std::size_t i = 0; i < n; i++) y[i] = x[i] + 0.5 * h * k1[i];
    field(u, y, k2);
    for (std::size_t i = 0; i < n; i++) y[i] = x[i] + 0.5 * h * k2[i];
    field(u, y, k3);
    for (std::size_t i = 0; i < n; i++) y[i] = x[i] + h * k3[i];
    field(u, y, k4);
    for (std::size_t i = 0; i < n; i++) x[i] += h / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
  }
  // The state and a tangent vector over one sample: Runge–Kutta on the augmented system, or the Euler map's Jacobian.
  void tangent_step(std::span<const double> u, std::vector<double>& v) {
    const std::size_t n = size();
    if (o_.scheme == ReservoirScheme::euler_map) {
      std::vector<double> next(n), nv(n);
      for (std::size_t i = 0; i < n; i++) {
        const double a = drive_at(i, u, x_);
        double wv = 0;
        for (const auto& [j, w] : rows_[i]) wv += w * v[j];
        next[i] = (1 - o_.leak) * x_[i] + o_.leak * phi(a);
        nv[i] = (1 - o_.leak) * v[i] + o_.leak * dphi(a) * wv;
      }
      x_ = std::move(next), v = std::move(nv);
      t_ += o_.sample_interval;
      return;
    }
    const double h = o_.sample_interval / static_cast<double>(o_.substeps), inv_tau = 1 / time_constant();
    auto aug = [&](const std::vector<double>& x, const std::vector<double>& w, std::vector<double>& dx, std::vector<double>& dw) {
      for (std::size_t i = 0; i < n; i++) {
        const double a = drive_at(i, u, x);
        double wv = 0;
        for (const auto& [j, c] : rows_[i]) wv += c * w[j];
        dx[i] = (-x[i] + phi(a)) * inv_tau;
        dw[i] = (-w[i] + dphi(a) * wv) * inv_tau;
      }
    };
    std::vector<double> k1(n), k2(n), k3(n), k4(n), l1(n), l2(n), l3(n), l4(n), y(n), z(n);
    for (std::size_t s = 0; s < o_.substeps; s++) {
      aug(x_, v, k1, l1);
      for (std::size_t i = 0; i < n; i++) y[i] = x_[i] + 0.5 * h * k1[i], z[i] = v[i] + 0.5 * h * l1[i];
      aug(y, z, k2, l2);
      for (std::size_t i = 0; i < n; i++) y[i] = x_[i] + 0.5 * h * k2[i], z[i] = v[i] + 0.5 * h * l2[i];
      aug(y, z, k3, l3);
      for (std::size_t i = 0; i < n; i++) y[i] = x_[i] + h * k3[i], z[i] = v[i] + h * l3[i];
      aug(y, z, k4, l4);
      for (std::size_t i = 0; i < n; i++) {
        x_[i] += h / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
        v[i] += h / 6 * (l1[i] + 2 * l2[i] + 2 * l3[i] + l4[i]);
      }
    }
    t_ += o_.sample_interval;
  }
  static double normalise(std::vector<double>& v) {
    double s = 0;
    for (double e : v) s += e * e;
    s = std::sqrt(s);
    for (double& e : v) e /= s;
    return s;
  }
  void build() {
    const std::size_t n = size();
    calx::random::Stream rng(o_.seed, 0x72657365u, 0, 0);
    calx::linalg::Matrix W(n);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++) {
        const double g = rng.normal();
        if (rng.uniform() < o_.density) W(i, j) = g;
      }
    const double rho = calx::linalg::spectral_radius(W);
    if (!(rho > 0)) throw std::runtime_error("physical_computing::analogue::ChaoticReservoir: a coupling matrix with no nonzero eigenvalue; raise the density");
    rows_.assign(n, {});
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++)
        if (W(i, j) != 0) rows_[i].push_back({j, W(i, j) * o_.spectral_radius / rho});
    win_ = calx::linalg::Rectangular(n, o_.inputs);
    for (double& w : win_.a) w = rng.uniform(-o_.input_scale, o_.input_scale);
    if (o_.bias_scale > 0) {
      bias_.resize(n);
      for (double& b : bias_) b = rng.uniform(-o_.bias_scale, o_.bias_scale);
    }
  }

  ReservoirOptions o_;
  std::vector<std::vector<std::pair<std::size_t, double>>> rows_;
  calx::linalg::Rectangular win_;
  std::vector<double> bias_;
  std::vector<double> x_;
  std::uint64_t seed_ = 1;
  double t_ = 0;
};

}  // namespace physical_computing::analogue
