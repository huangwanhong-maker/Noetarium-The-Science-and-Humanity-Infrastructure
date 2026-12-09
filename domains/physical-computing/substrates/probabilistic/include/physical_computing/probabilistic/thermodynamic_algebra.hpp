// Thermodynamic linear algebra: a linear system Ax = b, A symmetric positive definite, solved by the stationary law of
// coupled noisy units (Aifer et al. 2024) (substrates/probabilistic/README.md, simulator 2).
//
// The device. d units with state x (node voltages of coupled RLC circuits in the proposal of Aifer et al.; here
// abstract, in units of their own) in the potential U(x) = (κ/2) xᵀAx − κ bᵀx, κ > 0 the coupling scale (J per unit²),
// in contact with a bath of thermal energy k_BT (J; a device may inject noise at an effective temperature above the
// ambient one). Its law relaxes to the Gibbs law N(A⁻¹b, (k_BT/κ) A⁻¹): the mean solves the system, and the covariance
// is the inverse scaled. The dynamics are physis's QuadraticLangevin (langevin.hpp), overdamped (dx = −μ∇U dt + noise)
// or underdamped (mass m, friction γ), stepped exactly: the samples are the device's own law at the sampling times,
// with no discretisation error.
//
// What a solve costs, in closed form (all from the linear Gaussian chain):
// - Relaxation. The mean relaxes as e^{−Ft}, F the drift: overdamped, at the slowest rate μκ a_min (a_min the least
//   eigenvalue of A); underdamped, mode by mode at γ/(2m) − Re√(γ²/4m² − κa/m). With the device's fastest rate bounded
//   (ω_max = μκ a_max overdamped, √(κ a_max / m) underdamped), the overdamped relaxation time is κ(A)/ω_max and the
//   underdamped one, at the friction that critically damps the slowest mode (γ = 2√(κ a_min m)), √κ(A)/ω_max: the
//   square root of the condition number, as momentum gives in optimisation (relaxation_time below; derived here).
// - Averaging. N samples at interval h, from the stationary law, give an estimate whose error covariance is physis's
//   time_average_covariance (exact); for long averages each mode contributes σ_a² · 2/(r_a T), so the mean squared
//   error falls as 1/T. A cold start adds the bias of the relaxing mean, which burn-in removes.
// - The inverse. The sample covariance S_N = (1/N) Σ (x_k − x̄)(x_k − x̄)ᵀ has expectation (k_BT/κ)A⁻¹ − Cov(x̄)
//   exactly (the time average's own covariance is lost), so (κ/k_BT) S_N estimates A⁻¹ with that known bias.
// - Heat. Switching the force from κb₀ to κb in equilibrium does the mean work and, over the relaxation, gives the bath
//   the mean heat ½ κ (b − b₀)ᵀ A⁻¹ (b − b₀) (Sekimoto's energetics; langevin.hpp); in the stationary state that
//   follows, no heat flows on average. A time average of the state is not a current, so the thermodynamic uncertainty
//   relation sets no floor on its precision; precision is bought by κ (signal against k_BT) and by averaging time.
//
// A clock. A probabilistic computer's clock, a driven ring of N states with forward and backward rates k₊ = e^{A/2N},
// k₋ = e^{−A/2N} (cycle affinity A in units of k_BT), does carry a current, and the uncertainty relation bounds it:
// its product Q = D₂σ/J̄² = (A/N)coth(A/2N) ≥ 2 (Barato and Seifert 2015, the uniform ring; the monograph's EC17
// Part D with N = 3). ring_clock() computes it from physis's current_statistics.
//
// Limits: a Gaussian device (no nonlinearity of the circuit, no 1/f noise, no drift of A); exact couplings (a
// fabricated A carries errors, which the solve inherits as a perturbation of A⁻¹b); readout as perfect samples (the
// converter is a boundary of the wall-plug account, not modelled). Checks: tests/check_thermodynamic_algebra.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>

#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/statistical_mechanics/langevin.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::probabilistic {

using calx::linalg::Matrix;
using physis::statistical_mechanics::LangevinRegime;

struct ThermodynamicSolverOptions {
  double coupling = 1;          // κ, J per unit²
  double thermal_energy = 1;    // k_BT, J (effective)
  LangevinRegime regime = LangevinRegime::overdamped;
  double mobility = 1;          // μ, unit² per J·s (overdamped)
  double mass = 1, friction = 1;  // m, γ (underdamped)
  double sample_interval = 0.1;   // h, s: the exact step between samples
  std::uint64_t seed = 0;
};

class ThermodynamicSolver final : public runtime::Backend {
 public:
  ThermodynamicSolver(Matrix A, ThermodynamicSolverOptions o) : A_(std::move(A)), o_(o), rng_(o.seed, 0x746c61u, 0, 0) {
    const std::size_t d = A_.n;
    if (d == 0) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver: at least one unit");
    for (std::size_t i = 0; i < d; i++)
      for (std::size_t j = 0; j < d; j++)
        if (std::fabs(A_(i, j) - A_(j, i)) > 1e-12 * (1 + std::fabs(A_(i, j)))) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver: A symmetric");
    if (!(o_.coupling > 0) || !(o_.thermal_energy > 0)) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver: κ > 0 and k_BT > 0");
    eig_ = calx::linalg::symmetric_eigen(A_);
    if (!(eig_.values[0] > 0)) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver: A positive definite");
    b_.assign(d, 0.0);
    build();
  }

  std::size_t size() const { return A_.n; }
  const Matrix& matrix() const { return A_; }
  const physis::statistical_mechanics::QuadraticLangevin& device() const { return *dev_; }
  double condition_number() const { return eig_.values.back() / eig_.values.front(); }

  // The exact answers the device's law encodes.
  std::vector<double> solution(const std::vector<double>& b) const { return physis::statistical_mechanics::langevin_detail::apply(inverse(), b); }
  Matrix inverse() const { return physis::statistical_mechanics::langevin_detail::inverse(A_); }

  // The slowest decay rate of the mean (1/s), from the spectrum of A.
  double slowest_rate() const {
    double r = INFINITY;
    for (double a : eig_.values) r = std::min(r, mode_rate(a));
    return r;
  }
  double relaxation_time() const { return 1 / slowest_rate(); }
  // The device's fastest rate: μκ a_max (overdamped) or the largest natural frequency √(κ a_max / m) (underdamped).
  double fastest_rate() const {
    const double amax = eig_.values.back();
    return o_.regime == LangevinRegime::overdamped ? o_.mobility * o_.coupling * amax : std::sqrt(o_.coupling * amax / o_.mass);
  }

  // The covariance of the error of the mean of N samples from the stationary law (positions only).
  Matrix error_covariance(std::size_t samples) const {
    const Matrix full = physis::statistical_mechanics::time_average_covariance(dev_->exact_step().propagator, dev_->stationary_covariance(), samples);
    Matrix out(size());
    for (std::size_t i = 0; i < size(); i++)
      for (std::size_t j = 0; j < size(); j++) out(i, j) = full(i, j);
    return out;
  }
  double expected_squared_error(std::size_t samples) const {
    const Matrix c = error_covariance(samples);
    double t = 0;
    for (std::size_t i = 0; i < size(); i++) t += c(i, i);
    return t;
  }
  // The mean heat given to the bath by a switch of the right-hand side from b0 to b in equilibrium, over the relaxation.
  double switch_heat(const std::vector<double>& b0, const std::vector<double>& b) const {
    std::vector<double> db(size());
    for (std::size_t i = 0; i < size(); i++) db[i] = b[i] - b0[i];
    return 0.5 * o_.coupling * physis::statistical_mechanics::langevin_detail::quadratic(inverse(), db);
  }

  // Sets the right-hand side (a switch of the force, its work recorded), runs `burn` samples, then averages N.
  struct Solve {
    std::vector<double> mean;  // estimate of A⁻¹b
    Matrix covariance;         // (1/N) Σ (x_k − x̄)(x_k − x̄)ᵀ
    std::size_t samples = 0;
    double time = 0;           // s of device time, burn and averaging
    double heat = 0, work = 0;  // J, over the solve
  };
  Solve solve(const std::vector<double>& b, std::size_t burn, std::size_t samples) {
    if (b.size() != size() || samples == 0) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver::solve: one entry per unit, at least one sample");
    const double t0 = dev_->time(), q0 = dev_->heat(), w0 = dev_->work();
    set_rhs(b);
    for (std::size_t k = 0; k < burn; k++) dev_->step(rng_);
    const std::size_t d = size();
    Solve s;
    s.mean.assign(d, 0.0);
    std::vector<std::vector<double>> xs;
    xs.reserve(samples);
    for (std::size_t k = 0; k < samples; k++) {
      dev_->step(rng_);
      xs.push_back(dev_->position());
      for (std::size_t i = 0; i < d; i++) s.mean[i] += xs.back()[i] / static_cast<double>(samples);
    }
    s.covariance = Matrix(d);
    for (const auto& x : xs)
      for (std::size_t i = 0; i < d; i++)
        for (std::size_t j = 0; j < d; j++) s.covariance(i, j) += (x[i] - s.mean[i]) * (x[j] - s.mean[j]) / static_cast<double>(samples);
    s.samples = samples;
    s.time = dev_->time() - t0, s.heat = dev_->heat() - q0, s.work = dev_->work() - w0;
    return s;
  }
  // The inverse estimated from a covariance: (κ/k_BT) S.
  Matrix inverse_from(const Matrix& covariance) const {
    Matrix out = covariance;
    for (double& v : out.a) v *= o_.coupling / o_.thermal_energy;
    return out;
  }
  // Draws the state from the stationary law of the present right-hand side.
  void equilibrate() { dev_->equilibrate(rng_); }
  // Switches the right-hand side (the device's force κb), its work recorded.
  void set_right_hand_side(const std::vector<double>& b) {
    if (b.size() != size()) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver::set_right_hand_side: one entry per unit");
    set_rhs(b);
  }

  // ---- Backend ---------------------------------------------------------------------------------------------------------
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription t;
    t.family = "probabilistic", t.substrate = "thermodynamic linear algebra";
    t.accepts = {tasks::Kind::function};
    for (std::size_t i = 0; i < size(); i++) t.inputs.push_back({"b" + std::to_string(i), "units of b"});
    for (std::size_t i = 0; i < size(); i++) t.outputs.push_back({"running mean of x" + std::to_string(i), "units of x"});
    t.time_scale = relaxation_time();
    t.materials.materials = {{"silicon metal", "the circuit's transistors and noise sources"}, {"copper", "inductors and interconnect"}};
    t.model = "coupled noisy units in U = (κ/2)xᵀAx − κbᵀx, stepped exactly (Aifer et al. 2024; physis langevin.hpp)";
    t.limits = {"Gaussian device: no circuit nonlinearity, no 1/f noise", "exact couplings", "perfect sampling readout"};
    return t;
  }
  void reset(std::uint64_t seed) override {
    o_.seed = seed;
    rng_ = calx::random::Stream(seed, 0x746c61u, 0, 0);
    b_.assign(size(), 0.0);
    build();
    run_mean_.assign(size(), 0.0), run_count_ = 0;
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != size()) throw std::invalid_argument("physical_computing::probabilistic::ThermodynamicSolver::apply: one entry of b per unit");
    std::vector<double> b(inputs.begin(), inputs.end());
    if (b != b_) set_rhs(b), run_mean_.assign(size(), 0.0), run_count_ = 0;
    const auto steps = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(duration / o_.sample_interval)));
    for (std::size_t k = 0; k < steps; k++) {
      dev_->step(rng_);
      const auto x = dev_->position();
      run_count_++;
      for (std::size_t i = 0; i < size(); i++) run_mean_[i] += (x[i] - run_mean_[i]) / static_cast<double>(run_count_);
    }
  }
  std::vector<double> read() const override { return run_count_ ? run_mean_ : dev_->position(); }
  double time() const override { return dev_->time(); }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.kind = runtime::BackendKind::simulator;
    p.family = "probabilistic", p.substrate = "thermodynamic linear algebra", p.model = "exact linear Langevin (Aifer et al. 2024)", p.version = "0.1 (ADR 0076)";
    p.seed = o_.seed;
    p.conditions = {{"kappa", o_.coupling}, {"k_B T", o_.thermal_energy}, {"h", o_.sample_interval}};
    return p;
  }

 private:
  double mode_rate(double a) const {
    const double k = o_.coupling * a;
    if (o_.regime == LangevinRegime::overdamped) return o_.mobility * k;
    const double g = o_.friction / (2 * o_.mass), disc = g * g - k / o_.mass;
    return disc > 0 ? g - std::sqrt(disc) : g;
  }
  void build() {
    physis::statistical_mechanics::QuadraticLangevinOptions q;
    q.stiffness = A_;
    for (double& v : q.stiffness.a) v *= o_.coupling;
    q.force.assign(size(), 0.0);
    for (std::size_t i = 0; i < size(); i++) q.force[i] = o_.coupling * b_[i];
    q.thermal_energy = o_.thermal_energy, q.regime = o_.regime, q.mobility = o_.mobility, q.mass = o_.mass, q.friction = o_.friction, q.step = o_.sample_interval;
    dev_ = std::make_unique<physis::statistical_mechanics::QuadraticLangevin>(q);
  }
  void set_rhs(const std::vector<double>& b) {
    b_ = b;
    std::vector<double> f(size());
    for (std::size_t i = 0; i < size(); i++) f[i] = o_.coupling * b[i];
    dev_->set_force(f);
  }

  Matrix A_;
  ThermodynamicSolverOptions o_;
  calx::linalg::SymmetricEigen eig_;
  std::vector<double> b_, run_mean_;
  std::size_t run_count_ = 0;
  std::unique_ptr<physis::statistical_mechanics::QuadraticLangevin> dev_;
  calx::random::Stream rng_;
};

// The relaxation time of the mean against the condition number at a fixed fastest rate ω_max (closed forms):
// overdamped κ(A)/ω_max; underdamped, at the friction that critically damps the slowest mode, √κ(A)/ω_max.
inline double overdamped_relaxation_time(double condition_number, double fastest_rate) { return condition_number / fastest_rate; }
inline double underdamped_relaxation_time(double condition_number, double fastest_rate) { return std::sqrt(condition_number) / fastest_rate; }

// A driven ring of N states as a clock: rates k₊ = rate·e^{A/2N}, k₋ = rate·e^{−A/2N}, its cycle current counted as
// ±1/N per jump; returns the current's statistics (physis), whose tur_ratio is Q/2.
inline physis::statistical_mechanics::CurrentStatistics ring_clock(std::size_t states, double affinity, double rate = 1) {
  if (states < 3) throw std::invalid_argument("physical_computing::probabilistic::ring_clock: at least three states");
  const double N = static_cast<double>(states), kp = rate * std::exp(affinity / (2 * N)), km = rate * std::exp(-affinity / (2 * N));
  Matrix k(states), d(states);
  for (std::size_t i = 0; i < states; i++) {
    const std::size_t f = (i + 1) % states, b = (i + states - 1) % states;
    k(i, f) = kp, k(i, b) = km;
    d(i, f) = 1 / N, d(i, b) = -1 / N;
  }
  return physis::statistical_mechanics::current_statistics(k, d);
}
// Barato and Seifert's closed form for the uniform ring: Q = D₂σ/J̄² = (A/N) coth(A/2N).
inline double ring_tur_product(std::size_t states, double affinity) {
  const double N = static_cast<double>(states);
  return affinity / N / std::tanh(affinity / (2 * N));
}

}  // namespace physical_computing::probabilistic
