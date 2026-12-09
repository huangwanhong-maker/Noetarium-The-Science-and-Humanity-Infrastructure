// Metronomes on a moving platform: pendula kept going by an escapement, coupled only through the platform they
// stand on, which synchronise (Pantaleone 2002; the family plan's coupled mechanical oscillators).
//
// The model. N pendula of mass m, pivot-to-centre-of-mass distance r and moment of inertia I about the pivot stand
// on a platform of mass M that rolls horizontally (coordinate x, rolling friction c ẋ). The Lagrangian
//   L = ½(M + Nm)ẋ² + Σ_i [m r ẋ θ̇_i cos θ_i + ½ I θ̇_i² + m g r cos θ_i]
// gives
//   I θ̈_i + m r cos θ_i ẍ = −m g r sin θ_i + τ_i,
//   (M + Nm) ẍ + m r Σ_j (cos θ_j θ̈_j − sin θ_j θ̇_j²) = −c ẋ,
// solved for the accelerations by the Schur complement of the platform's row. The escapement is Pantaleone's van
// der Pol torque τ_i = −μ I ((θ_i/θ₀)² − 1) θ̇_i, which pumps small swings and damps large ones (its limit cycle has
// amplitude 2θ₀ for small μ and small angles). Fourth-order Runge–Kutta.
//
// Closed forms (small angles): a pendulum on a fixed base swings at ω₀² = m g r/I; two identical metronomes swinging
// in anti-phase leave the platform still and swing at ω₀; N swinging in phase move it and swing at
//   ω_in² = m g r / (I − N m² r²/(M + Nm)).
// Without escapement or friction the energy E = ½(M + Nm)ẋ² + Σ[m r ẋ θ̇ cos θ + ½ I θ̇² − m g r cos θ] is conserved;
// with friction-free rolling the horizontal momentum P = (M + Nm)ẋ + m r Σ θ̇ cos θ is conserved whatever the
// escapement does (its torque is internal).
//
// The parameters are declared, of a desk metronome's order and not measured: m = 0.05 kg, r = 0.05 m,
// I = 2.5e−4 kg m² (an equivalent length of 0.1 m), a platform of 0.2 kg, θ₀ = 0.02 rad, μ = 0.05 ω₀.
//
// Limits: rigid pendula on a rigid platform; a smooth escapement in place of the impulsive one of real metronomes;
// no noise; the chimeras of two platforms coupled by a spring (Martens et al. 2013) are not built. Checks:
// tests/check_metronomes.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <physis/dynamics/flows.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

struct MetronomeParameters {
  std::size_t count = 2;
  double mass = 0.05;        // m, kg
  double arm = 0.05;         // r, m
  double inertia = 2.5e-4;   // I, kg m²
  double platform = 0.2;     // M, kg
  double friction = 0;       // c, kg/s
  double gravity = 9.81;     // m/s²
  double theta0 = 0.02;      // θ₀, rad
  double pump = -1;          // μ, s⁻¹; negative: 0.05 ω₀
  bool escapement = true;
};

class Metronomes {
 public:
  explicit Metronomes(MetronomeParameters p) : p_(p), z_(2 * p.count + 2, 0.0) {
    if (p.count < 1 || !(p.mass > 0) || !(p.inertia > 0) || !(p.platform > 0)) throw std::invalid_argument("Metronomes: parameters");
    if (p_.pump < 0) p_.pump = 0.05 * fixed_frequency();
  }

  double fixed_frequency() const { return std::sqrt(p_.mass * p_.gravity * p_.arm / p_.inertia); }
  double in_phase_frequency() const {
    const double n = static_cast<double>(p_.count), mr = p_.mass * p_.arm;
    return std::sqrt(p_.mass * p_.gravity * p_.arm / (p_.inertia - n * mr * mr / (p_.platform + n * p_.mass)));
  }

  // State: θ_i, then θ̇_i, then x, ẋ.
  void set(std::size_t i, double angle, double rate) { z_[i] = angle, z_[p_.count + i] = rate; }
  double angle(std::size_t i) const { return z_[i]; }
  double rate(std::size_t i) const { return z_[p_.count + i]; }
  double position() const { return z_[2 * p_.count]; }
  double velocity() const { return z_[2 * p_.count + 1]; }
  double time() const { return t_; }

  double energy() const {
    const std::size_t n = p_.count;
    const double xd = velocity();
    double e = 0.5 * (p_.platform + n * p_.mass) * xd * xd;
    for (std::size_t i = 0; i < n; i++)
      e += p_.mass * p_.arm * xd * rate(i) * std::cos(angle(i)) + 0.5 * p_.inertia * rate(i) * rate(i) - p_.mass * p_.gravity * p_.arm * std::cos(angle(i));
    return e;
  }
  double momentum() const {
    double P = (p_.platform + p_.count * p_.mass) * velocity();
    for (std::size_t i = 0; i < p_.count; i++) P += p_.mass * p_.arm * rate(i) * std::cos(angle(i));
    return P;
  }

  void field(const std::vector<double>& z, std::vector<double>& dz) const {
    const std::size_t n = p_.count;
    const double mr = p_.mass * p_.arm, mgr = mr * p_.gravity, Mt = p_.platform + n * p_.mass;
    std::vector<double> A(n);
    double rhs = -p_.friction * z[2 * n + 1], lhs = Mt;
    for (std::size_t i = 0; i < n; i++) {
      const double th = z[i], w = z[n + i];
      const double tau = p_.escapement ? -p_.pump * p_.inertia * ((th / p_.theta0) * (th / p_.theta0) - 1) * w : 0.0;
      A[i] = -mgr * std::sin(th) + tau;
      rhs += mr * std::sin(th) * w * w - mr * std::cos(th) * A[i] / p_.inertia;
      lhs -= mr * mr * std::cos(th) * std::cos(th) / p_.inertia;
    }
    const double xdd = rhs / lhs;
    for (std::size_t i = 0; i < n; i++) {
      dz[i] = z[n + i];
      dz[n + i] = (A[i] - mr * std::cos(z[i]) * xdd) / p_.inertia;
    }
    dz[2 * n] = z[2 * n + 1];
    dz[2 * n + 1] = xdd;
  }

  void run(double duration, double dt) {
    const std::size_t steps = static_cast<std::size_t>(std::ceil(duration / dt - 1e-9));
    const double h = duration / static_cast<double>(steps);
    auto f = [&](double, const physis::dynamics::State& y, physis::dynamics::State& dy) { field(y, dy); };
    for (std::size_t s = 0; s < steps; s++) physis::dynamics::rk4_step(f, t_, z_, h), t_ += h;
  }

  // The mean angular frequency of pendulum i over a further duration, from its upward zero crossings.
  double measure_frequency(std::size_t i, double duration, double dt) {
    const std::size_t steps = static_cast<std::size_t>(std::ceil(duration / dt - 1e-9));
    const double h = duration / static_cast<double>(steps);
    auto f = [&](double, const physis::dynamics::State& y, physis::dynamics::State& dy) { field(y, dy); };
    double first = -1, last = -1;
    int crossings = 0;
    for (std::size_t s = 0; s < steps; s++) {
      const double before = z_[i];
      physis::dynamics::rk4_step(f, t_, z_, h);
      if (before < 0 && z_[i] >= 0) {
        const double tc = t_ + h * (-before) / (z_[i] - before);
        if (first < 0) first = tc;
        last = tc, crossings++;
      }
      t_ += h;
    }
    if (crossings < 2) return 0;
    return 2 * 3.14159265358979323846 * (crossings - 1) / (last - first);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "metronomes on a rolling platform";
    d.accepts = {tasks::Kind::phenomenon};
    d.inputs = {{"initial angles and rates", "rad, rad/s"}};
    d.outputs = {{"pendulum angles", "rad"}, {"platform position", "m"}};
    d.time_scale = 1 / fixed_frequency();
    d.materials.materials = {{"wood", "platform and cases"}, {"steel", "pendula and springs of the escapements"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "pendula with a van der Pol escapement on a platform that rolls (Lagrangian; Pantaleone 2002)";
    d.limits = {"smooth escapement", "rigid bodies", "no noise", "no chimeras"};
    return d;
  }

 private:
  MetronomeParameters p_;
  std::vector<double> z_;
  double t_ = 0;
};

}  // namespace physical_computing::mechanical
