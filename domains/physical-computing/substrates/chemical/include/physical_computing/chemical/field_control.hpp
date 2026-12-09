// Chemistry as an external control field on a chemical Markov fiber: a three-state switch whose context (pH and
// redox potential, say) is cycled slowly, pumping a geometric charge (engine CC11's context gauge holonomy pump,
// the unified field theory manuscript's Sector 4), and a three-state pump clocked fast by a periodic field (engine
// CC15's clocked molecular pump and its uncertainty relations). The C5 scheme's quantitative claims are about a
// genetic toggle, which is the living family's; this header holds the chemical fibers the texts drive.
//
// The switch. States 0, 1, 2 with Arrhenius rates k_ij = exp(−(B_ij − E_i)), k_B T = 1, energies E = (0, A₁, A₂)
// and symmetric barriers B₀₁ = B₀ + αA₁, B₁₂ = B₀ + αA₂, B₂₀ = B₀ (the engine's B₀ = 1.2, α = 0.8): every frozen
// chain is in detailed balance, so a fixed context pumps nothing, but a loop of contexts pumps the line integral of
// the Sinitsyn–Nemenman connection through the edge 0 → 1, plus a part of order 1/T that keeps its sign when the
// loop is reversed (physis::chemistry::pumping, where the theory and the no-pumping theorem are stated). Over one period the charge
// is Q(±γ, T) = ±∮A·dλ + C/T + O(1/T²): the reversal ratio Q(−γ)/Q(+γ) differs from −1 by 2C/(T∮A·dλ).
//
// What a reader of the pump sees. The pumped charge is a mean. In the periodic state the net count N through the
// edge in one period has the cumulant generating function ln Λ(χ), Λ the Perron eigenvalue of the tilted monodromy
// M(χ) = Π_m exp(Q_χ(t_m) h), (Q_χ)_ij = k_ij e^{χ d_ij} (i ≠ j), (Q_χ)_ii = −Σ_j k_ij (full counting statistics;
// Lebowitz and Spohn's tilting, carried over a period by the product of propagators). Its mean is the pumped charge,
// but its variance grows with the equilibrium traffic through the edge, about 2 π₀ k₀₁ T, so that the number of
// periods needed to read one unit of charge at unit signal-to-noise, Var N / Q², grows as T while the charge itself
// does not.
//
// The clocked pump (the engine's): states 0, 1, 2 on a ring with energies E_k(φ) = −E_d (½(1 + cos(φ − 2πk/3)))³
// and barriers B_i(φ) = B_hi (1 − g_i), g_i = (½(1 + cos(φ − 2π(i + ½)/3)))⁴ on the edge i → i + 1, rates
// k_{i,i+1} = a exp(−B_i + ½(E_i − E_{i+1})) and k_{i+1,i} = a exp(−B_i + ½(E_{i+1} − E_i)), driven at φ = ωt
// (E_d = 4, B_hi = 5, a = 8). Counting cycles (⅓ per forward jump), with J the mean rate, D = Var N_t / t (the
// engine's "diff", twice the usual diffusion constant) and σ the entropy production rate, the stationary
// uncertainty relation σ D / J² ≥ 2 (Barato and Seifert 2015) need not hold under periodic driving; the bound for
// periodically driven chains is σ D / (J − ω ∂_ω J)² ≥ 2 (Koyuk and Seifert 2019), the derivative taken here by
// central differences in ω.
//
// Numerics: propagators by calx's expm on m equal steps of the period at their midpoints (second order in the
// step); the Perron eigenvalue by power iteration; ln Λ differentiated by central differences in χ (step 10⁻³, 10⁻⁴
// for the switch's long periods);
// the entropy production per period by the midpoint rule on the periodic state. State: the distribution p over
// three states. Noise: none (the statistics are exact functions of the chain). Limits: three-state fibers; the
// adiabatic charge is the leading term in 1/T. Checks: tests/check_field_control.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/expm.hpp>
#include <physis/chemistry/pumping.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

// Rates k_ij (i → j) at the phase s ∈ [0, 1) of a period.
using PeriodicRates = std::function<calx::linalg::Matrix(double)>;

struct PeriodicStatistics {
  double period = 0;
  double mean = 0, variance = 0;  // of the counted quantity per period, in the periodic state
  double entropy = 0;             // entropy production per period, k_B
};

namespace detail {

inline calx::linalg::Matrix tilted(const calx::linalg::Matrix& k, const calx::linalg::Matrix& d, double chi) {
  const std::size_t n = k.n;
  calx::linalg::Matrix Q(n);
  for (std::size_t i = 0; i < n; i++) {
    double out = 0;
    for (std::size_t j = 0; j < n; j++)
      if (j != i) Q(i, j) = k(i, j) * std::exp(chi * d(i, j)), out += k(i, j);
    Q(i, i) = -out;
  }
  return Q;
}

inline calx::linalg::Matrix monodromy(const PeriodicRates& rates, const calx::linalg::Matrix& d, double period, std::size_t steps, double chi) {
  const double h = period / static_cast<double>(steps);
  calx::linalg::Matrix M = calx::linalg::Matrix::identity(d.n);
  for (std::size_t m = 0; m < steps; m++) {
    const double s = (static_cast<double>(m) + 0.5) / static_cast<double>(steps);
    M = M * calx::linalg::expm(h * tilted(rates(s), d, chi));
  }
  return M;
}

// The Perron eigenvalue of a positive matrix and its left eigenvector (normalised to sum 1).
inline double perron(const calx::linalg::Matrix& M, std::vector<double>* left = nullptr) {
  const std::size_t n = M.n;
  std::vector<double> v(n, 1.0 / static_cast<double>(n)), w(n);
  double lambda = 0;
  for (int it = 0; it < 2000; it++) {
    double total = 0;
    for (std::size_t j = 0; j < n; j++) {
      w[j] = 0;
      for (std::size_t i = 0; i < n; i++) w[j] += v[i] * M(i, j);
      total += w[j];
    }
    const double next = total;  // Σ v = 1
    for (std::size_t j = 0; j < n; j++) v[j] = w[j] / total;
    const bool done = it > 3 && std::fabs(next - lambda) <= 1e-15 * std::fabs(next);
    lambda = next;
    if (done) break;
  }
  if (left) *left = v;
  return lambda;
}

}  // namespace detail

// Mean and variance per period of the current counted by d (antisymmetric), and the entropy production per period.
inline PeriodicStatistics periodic_statistics(const PeriodicRates& rates, const calx::linalg::Matrix& d, double period, std::size_t steps, double chi_step = 1e-3) {
  if (!(period > 0) || steps < 1) throw std::invalid_argument("physical_computing::chemical::periodic_statistics: a positive period and steps");
  PeriodicStatistics out;
  out.period = period;
  std::vector<double> p;
  const double l0 = std::log(detail::perron(detail::monodromy(rates, d, period, steps, 0.0), &p));
  const double lp = std::log(detail::perron(detail::monodromy(rates, d, period, steps, chi_step)));
  const double lm = std::log(detail::perron(detail::monodromy(rates, d, period, steps, -chi_step)));
  out.mean = (lp - lm) / (2 * chi_step);
  out.variance = (lp - 2 * l0 + lm) / (chi_step * chi_step);
  // The entropy production along the periodic state p.
  const std::size_t n = d.n;
  const double h = period / static_cast<double>(steps);
  for (std::size_t m = 0; m < steps; m++) {
    const double s = (static_cast<double>(m) + 0.5) / static_cast<double>(steps);
    const auto k = rates(s);
    const auto E = calx::linalg::expm(h * detail::tilted(k, d, 0.0));
    std::vector<double> q(n, 0.0);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++) q[j] += p[i] * E(i, j);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = i + 1; j < n; j++) {
        const double a = 0.5 * (p[i] + q[i]) * k(i, j), b = 0.5 * (p[j] + q[j]) * k(j, i);
        if (a > 0 && b > 0) out.entropy += (a - b) * std::log(a / b) * h;
      }
    p = q;
  }
  return out;
}

// The engine's three-state switch under a context (A₁, A₂).
struct ContextSwitch {
  double alpha = 0.8, base = 1.2;

  calx::linalg::Matrix rates(std::span<const double> A) const {
    const std::vector<double> E{0.0, A[0], A[1]};
    calx::linalg::Matrix B(3);
    B(0, 1) = B(1, 0) = base + alpha * A[0];
    B(1, 2) = B(2, 1) = base + alpha * A[1];
    B(2, 0) = B(0, 2) = base;
    return physis::chemistry::arrhenius_rates(E, B);
  }
  physis::chemistry::RateFamily family() const {
    return [*this](std::span<const double> A) { return rates(A); };
  }
  // The circle of radius R about the origin, run anticlockwise (orientation +1) or clockwise (−1).
  static physis::chemistry::Loop circle(double radius, double orientation = 1) {
    return [=](double s) {
      const double th = orientation * 2 * std::numbers::pi * s;
      return physis::chemistry::Parameters{radius * std::cos(th), radius * std::sin(th)};
    };
  }
  static calx::linalg::Matrix edge01() {
    calx::linalg::Matrix d(3);
    d(0, 1) = 1, d(1, 0) = -1;
    return d;
  }
  double geometric_charge(double radius, double orientation = 1, std::size_t points = 512) const {
    return physis::chemistry::geometric_charge(family(), circle(radius, orientation), {0, 1}, points);
  }
  // The exact master equation's charge in the periodic state.
  double charge(double radius, double period, double orientation = 1, std::size_t steps = 8000, std::size_t cycles = 2) const {
    return physis::chemistry::cycle_charge(family(), circle(radius, orientation), {0, 1}, period, steps, cycles).charge;
  }
  // The full counting statistics of the net count through 0 → 1. The χ step is small because the third cumulant
  // per period grows with T and enters the central difference for the mean as h²κ₃/6.
  PeriodicStatistics counting(double radius, double period, std::size_t steps = 4000, double chi_step = 1e-4) const {
    const auto loop = circle(radius);
    const auto self = *this;
    return periodic_statistics([=](double s) { const auto l = loop(s); return self.rates(l); }, edge01(), period, steps, chi_step);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "context-cycled three-state molecular switch (geometric pump)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"context A1 (for example pH)", "1"}, {"context A2 (for example redox potential)", "1"}};
    d.outputs = {{"net turnover through 0 → 1 per period", "1"}};
    d.time_scale = std::exp(base);
    d.materials.materials = {{"an enzyme or molecular switch with three conformations", "the fiber"}, {"buffers that set the context", "the control field"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "Arrhenius three-state chain in detailed balance at every context; adiabatic pumping and full counting statistics over a period";
    d.limits = {"three states", "the charge's adiabatic part is the leading term in 1/T"};
    return d;
  }
};

// The engine's clocked three-state pump.
struct ClockedPump {
  double omega = 1, depth = 4, barrier = 5, attempt = 8;

  double period() const { return 2 * std::numbers::pi / omega; }
  calx::linalg::Matrix rates(double s) const {
    const double ph = 2 * std::numbers::pi * s, pi = std::numbers::pi;
    double E[3];
    for (int k = 0; k < 3; k++) E[k] = -depth * std::pow(0.5 * (1 + std::cos(ph - 2 * pi * k / 3)), 3);
    calx::linalg::Matrix r(3);
    for (int i = 0; i < 3; i++) {
      const int j = (i + 1) % 3;
      const double gate = std::pow(0.5 * (1 + std::cos(ph - 2 * pi * (i + 0.5) / 3)), 4);
      const double B = barrier * (1 - gate);
      r(i, j) = attempt * std::exp(-B + 0.5 * (E[i] - E[j]));
      r(j, i) = attempt * std::exp(-B + 0.5 * (E[j] - E[i]));
    }
    return r;
  }
  static calx::linalg::Matrix cycles() {
    calx::linalg::Matrix d(3);
    for (int i = 0; i < 3; i++) d(i, (i + 1) % 3) = 1.0 / 3, d((i + 1) % 3, i) = -1.0 / 3;
    return d;
  }
  PeriodicStatistics statistics(std::size_t steps = 720) const {
    const auto self = *this;
    return periodic_statistics([=](double s) { return self.rates(s); }, cycles(), period(), steps);
  }

  struct Uncertainty {
    double current = 0, diffusion = 0, entropy_rate = 0, response = 0;  // J, D = Var/t, σ, ω ∂_ω J
    double stationary = 0, periodic = 0;                                // σD/J², σD/(J − ω∂_ωJ)²
  };
  Uncertainty uncertainty(std::size_t steps = 720, double relative_step = 2e-3) const {
    const auto st = statistics(steps);
    ClockedPump up = *this, dn = *this;
    up.omega = omega * (1 + relative_step), dn.omega = omega * (1 - relative_step);
    const double Jp = up.statistics(steps).mean / up.period(), Jm = dn.statistics(steps).mean / dn.period();
    Uncertainty u;
    u.current = st.mean / st.period, u.diffusion = st.variance / st.period, u.entropy_rate = st.entropy / st.period;
    u.response = omega * (Jp - Jm) / (2 * relative_step * omega);
    u.stationary = u.entropy_rate * u.diffusion / (u.current * u.current);
    const double shifted = u.current - u.response;
    u.periodic = u.entropy_rate * u.diffusion / (shifted * shifted);
    return u;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "clocked three-state molecular pump";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"driving phase", "rad"}};
    d.outputs = {{"cycles completed", "1"}};
    d.time_scale = period();
    d.materials.materials = {{"a three-state molecular machine whose wells and barriers a field modulates", "the clock"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "periodically driven three-state ring (the engine's protocol); counting statistics by tilted monodromy";
    d.limits = {"three states", "the protocol's functional forms are the engine's"};
    return d;
  }
};

}  // namespace physical_computing::chemical
