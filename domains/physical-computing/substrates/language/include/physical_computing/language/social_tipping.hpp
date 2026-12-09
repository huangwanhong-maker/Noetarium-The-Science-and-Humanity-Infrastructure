#pragma once
// Coupled social–climate tipping: the monograph's adoption–carbon system, its ledger, equilibria, regimes, separatrix
// and shocks; the naming game with a committed minority; the chain of adoptions whose density limit it claims; and
// the domino between two regions.
//
// Model. Chapter 66 of the monograph (Huang 2026, "Emerging Computing for Climate Changes": Definition "Coupled
// Human-Language and Atmospheric-Carbon Dynamical System", Theorem "Positive Social-Tipping Cascade Versus Polarization
// Trap", Proposition "Coupled Socio-Physical Overshoot Window and Rate-Induced Framing Collapse", Proposition "Metzler
// Positivity and Kurtz Thermodynamic-Limit Convergence", Proposition "Metapopulation Domino Tipping") and its engine
// (EC12 Part D):
//
//   dx/dt = κ x(1 − x) [(x − x_c) + γ(C/C₀ − η₀)],   dC/dt = E₀(1 − βx) − λC,
//
// κ = 0.95/yr, C₀ = 150 ppm, η₀ = 0.85, E₀ = 2.4 ppm/yr, β = 0.88, λ = 0.012/yr; (x_c, γ) = (0.32, 0.18) "polarised",
// (0.14, 0.45) "coherent"; from (0.18, 145 ppm). The engine steps it by explicit Euler, Δt = 0.05 yr for 600 steps,
// clipping x to [0.01, 0.99] and C at 0 (ec12()); rk4() integrates the same law without clipping, optionally with
// x_c shifted by d·min(t/τ, 1) (a jump when τ = 0). The interior equilibrium is x* = (x_c − 29γ/60)/(1 − 88γ/75),
// C* = 200(1 − 0.88x*); regime() reads the boundary equilibria's eigenvalues κ f(0, 200) and −κ f(1, 24), which gives
// three regimes, not the Theorem's two: cascade (x = 0 unstable), bistable, and trap (x* > 1: x = 1 unstable).
//
// - The naming game with committed minority p (Xie, Sreenivasan, Korniss, Zhang, Lim and Szymanski 2011, Phys. Rev. E
//   84, 011130, eqs. 1–2): dn_A/dt = −n_A n_B + n_AB² + n_A n_AB + (3/2) p n_AB, dn_B/dt = −n_A n_B + n_AB² +
//   n_B n_AB − p n_B; its tipping point is the fold of the B-dominated branch, found by physis's continuation in p.
//   naming_game_agents() plays it with N agents (speaker and listener drawn at random; agreement collapses both
//   inventories to the word, committed agents never change).
// - kurtz_ctmc(): the chapter's jump process (its eq. ctmc_rates): X → X ± 1 at W± = Nκx(1 − x)[x + γ(C/C₀ − η₀)⁺]
//   and Nκx(1 − x)[x_c + γ(η₀ − C/C₀)⁺], M → M ± 1 at NE₀(1 − βx) and λM, C = M/N, by Gillespie's direct method
//   (Gillespie 1977, J. Phys. Chem. 81, 2340); lna_variance() integrates the linear-noise covariance
//   Σ' = JΣ + ΣJᵀ + B (van Kampen 2007, Stochastic Processes in Physics and Chemistry, ch. X), so Var x_N(T) ≈ Σ_xx/N.
// - Two regions at fixed C: dx_b/dt = κx_b(1 − x_b)(x_b − x_eff) + w(x_a − x_b), the pioneer x_a held at 1 or left
//   to move under the same law.
//
// State and parameters as above. Noise only in kurtz_ctmc() and naming_game_agents(), from calx's keyed streams.
// Integrators: RK4 with a fixed step (error O(h⁴)); Euler as the engine has it.
//
// Limits. Every parameter is the chapter's declaration; nothing is fitted to a society or to the carbon cycle (one
// box with a constant sink). The clipping at 0.01 and 0.99 is the engine's, not a property of the law.
//
// Checks: tests/check_social_tipping.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include <calx/random/stream.hpp>
#include <physical_computing/runtime/backend.hpp>
#include <physis/dynamics/continuation.hpp>

namespace physical_computing::language {

class SocialClimate {
 public:
  double kappa = 0.95, xc = 0.32, gamma = 0.18, C0 = 150, eta0 = 0.85, E0 = 2.4, beta = 0.88, lambda = 0.012;

  SocialClimate() = default;
  SocialClimate(double x_crit, double salience) : xc(x_crit), gamma(salience) {}

  double forcing(double x, double C, double shift = 0) const { return (x - xc - shift) + gamma * (C / C0 - eta0); }
  std::array<double, 2> rate(double x, double C, double shift = 0) const {
    return {kappa * x * (1 - x) * forcing(x, C, shift), E0 * (1 - beta * x) - lambda * C};
  }

  // The engine's Euler with clipping.
  std::array<double, 2> ec12(double x0 = 0.18, double Cs = 145, int steps = 600, double dt = 0.05) const {
    double x = x0, C = Cs;
    for (int i = 0; i < steps; i++) {
      const auto r = rate(x, C);
      x = std::max(0.01, std::min(0.99, x + dt * r[0]));
      C = std::max(0.0, C + dt * r[1]);
    }
    return {x, C};
  }

  // RK4 without clipping; x_c shifted by d·min(t/τ, 1). Optionally records (t, x, C) every `every` steps.
  std::array<double, 2> rk4(double x0, double Cs, double T, double h, double d = 0, double tau = 0, std::vector<std::array<double, 3>>* path = nullptr,
                            int every = 1) const {
    const auto shift = [&](double t) { return tau > 0 ? d * std::min(t / tau, 1.0) : d; };
    std::array<double, 2> s{x0, Cs};
    const auto n = static_cast<long>(std::llround(T / h));
    double t = 0;
    if (path) path->push_back({0, x0, Cs});
    for (long i = 0; i < n; i++) {
      const auto k1 = rate(s[0], s[1], shift(t));
      const auto k2 = rate(s[0] + h / 2 * k1[0], s[1] + h / 2 * k1[1], shift(t + h / 2));
      const auto k3 = rate(s[0] + h / 2 * k2[0], s[1] + h / 2 * k2[1], shift(t + h / 2));
      const auto k4 = rate(s[0] + h * k3[0], s[1] + h * k3[1], shift(t + h));
      for (int j = 0; j < 2; j++) s[j] += h / 6 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
      t += h;
      if (path && (i + 1) % every == 0) path->push_back({t, s[0], s[1]});
    }
    return s;
  }

  std::array<double, 2> interior() const {
    const double x = (xc - 29.0 / 60 * gamma) / (1 - 88.0 / 75 * gamma);
    return {x, E0 / lambda * (1 - beta * x)};
  }
  // Eigenvalues of the Jacobian at (x, C), real case.
  std::array<double, 2> eigenvalues(double x, double C) const {
    const double a = kappa * ((1 - 2 * x) * forcing(x, C) + x * (1 - x)), b = kappa * x * (1 - x) * gamma / C0, c = -beta * E0, d = -lambda;
    const double tr = a + d, det = a * d - b * c, disc = tr * tr / 4 - det;
    if (disc < 0) throw std::domain_error("SocialClimate: complex eigenvalues");
    return {tr / 2 + std::sqrt(disc), tr / 2 - std::sqrt(disc)};
  }

  // Which boundary equilibria are stable. `neither` needs γ > λC₀/(βE₀) = 75/88, outside the Theorem's hypotheses.
  enum class Regime { cascade, bistable, trap, neither };
  Regime regime() const {
    const bool zero_stable = forcing(0, E0 / lambda) < 0, one_stable = forcing(1, E0 * (1 - beta) / lambda) > 0;
    if (zero_stable && one_stable) return Regime::bistable;
    if (one_stable) return Regime::cascade;
    if (zero_stable) return Regime::trap;
    return Regime::neither;
  }
  // On the interior branch with γ > 75/88: the trace κx(1 − x) − λ vanishes at x_H = (1 − √(1 − 4λ/κ))/2 (and
  // 1 − x_H); the Hopf point in x_c and its frequency √(λ(γβE₀/C₀ − λ)).
  std::array<double, 2> hopf_low_x() const {
    const double xH = (1 - std::sqrt(1 - 4 * lambda / kappa)) / 2, F1mF0 = 1 - (beta * E0 / lambda / C0) * gamma;
    const double xc_H = xH * F1mF0 + gamma * (E0 / lambda / C0 - eta0);
    return {xc_H, std::sqrt(lambda * (gamma * beta * E0 / C0 - lambda))};
  }
  // RK4 in z = ln(x/(1 − x)), where dz/dt = κ f: orbits that pass within 1e−300 of x = 0 or 1 keep their digits.
  // Records (t, z, C) every `every` steps.
  void rk4_logit(double z0, double Cs, double T, double h, std::vector<std::array<double, 3>>& path, int every = 1) const {
    const auto sig = [](double z) { return z >= 0 ? 1 / (1 + std::exp(-z)) : std::exp(z) / (1 + std::exp(z)); };
    const auto g = [&](double z, double C) {
      const double x = sig(z);
      return std::array<double, 2>{kappa * forcing(x, C), E0 * (1 - beta * x) - lambda * C};
    };
    std::array<double, 2> s{z0, Cs};
    const auto n = static_cast<long>(std::llround(T / h));
    path.push_back({0, z0, Cs});
    for (long i = 0; i < n; i++) {
      const auto k1 = g(s[0], s[1]);
      const auto k2 = g(s[0] + h / 2 * k1[0], s[1] + h / 2 * k1[1]);
      const auto k3 = g(s[0] + h / 2 * k2[0], s[1] + h / 2 * k2[1]);
      const auto k4 = g(s[0] + h * k3[0], s[1] + h * k3[1]);
      for (int j = 0; j < 2; j++) s[j] += h / 6 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
      if ((i + 1) % every == 0) path.push_back({static_cast<double>(i + 1) * h, s[0], s[1]});
    }
  }

  // Escape from the trap at fixed C in the jump process (C held, X a birth–death chain). The effective threshold
  // x_eff = x_c − γ(C/C₀ − η₀); W₋/W₊ at x is (x_c + γu⁻)/(x + γu⁺), the factor x(1 − x) cancelling.
  double x_eff(double C) const { return xc - gamma * (C / C0 - eta0); }
  // −ln P(X reaches ⌈x_eff N⌉ before 0 | X(0) = 1)/N, exactly (gambler's ruin with state-dependent odds, log-sum-exp).
  double escape_exponent(std::size_t N, double C) const {
    const double n = static_cast<double>(N), u = C / C0 - eta0, up = std::max(0.0, u), um = std::max(0.0, -u);
    const auto K = static_cast<std::size_t>(std::ceil(x_eff(C) * n));
    std::vector<double> logrho(K, 0.0);
    for (std::size_t i = 1; i < K; i++) logrho[i] = logrho[i - 1] + std::log((xc + gamma * um) / (static_cast<double>(i) / n + gamma * up));
    const double top = *std::max_element(logrho.begin(), logrho.end());
    double sum = 0;
    for (double l : logrho) sum += std::exp(l - top);
    return (top + std::log(sum)) / n;
  }
  // Its large-N limit ∫₀^{x_eff} ln(W₋/W₊) dx (for u > 0 in closed form: x_eff − γu ln(x_c/(γu))), the diffusion
  // approximation's ∫ 2F/B dx with the chain's own B, and the constant-σ quadratic κx_eff²/(2σ²) with σ² frozen at the
  // chain's x → 0 noise (2D = κx[x_c + γ|u|]/N).
  double barrier_exact(double C) const {
    const double a = gamma * (C / C0 - eta0);
    if (a <= 0) return x_eff(C);  // ∫₀^{x_eff} ln(x_eff/x) dx
    return x_eff(C) - a * std::log(xc / a);
  }
  double barrier_diffusion(double C) const {
    const double b = xc + gamma * std::fabs(C / C0 - eta0), e = x_eff(C);
    return 2 * ((e + b) * std::log((e + b) / b) - e);
  }
  double barrier_quadratic(double C) const {
    const double b = xc + gamma * std::fabs(C / C0 - eta0), e = x_eff(C);
    return e * e / b;
  }

  // The least x₀ at C₀ = Cs whose trajectory ends at x = 1 (bisection on the end state; bistable regime).
  double separatrix_x(double Cs, double lo = 0.01, double hi = 0.6, double T = 600, double h = 0.02) const {
    const auto up = [&](double x0) { return rk4(x0, Cs, T, h)[0] > 0.5; };
    if (up(lo) || !up(hi)) throw std::invalid_argument("SocialClimate::separatrix_x: not bracketed");
    for (int it = 0; it < 48; it++) {
      const double m = 0.5 * (lo + hi);
      (up(m) ? hi : lo) = m;
    }
    return 0.5 * (lo + hi);
  }
  // The longest ramp of amplitude d (over τ years) that sends (x0, Cs) to the trap.
  double critical_ramp_duration(double d, double x0 = 0.18, double Cs = 145, double hi = 5, double T = 400, double h = 0.005) const {
    const auto up = [&](double tau) { return rk4(x0, Cs, T, h, d, tau)[0] > 0.5; };
    double lo = 0;
    if (up(0) || !up(hi)) throw std::invalid_argument("SocialClimate::critical_ramp_duration: not bracketed");
    for (int it = 0; it < 40; it++) {
      const double m = 0.5 * (lo + hi);
      (up(m) ? hi : lo) = m;
    }
    return 0.5 * (lo + hi);
  }
  // The least amplitude d of a ramp over τ years that sends (x0, Cs) to the trap.
  double critical_amplitude(double tau, double x0 = 0.18, double Cs = 145, double hi = 1, double T = 400, double h = 0.005) const {
    const auto up = [&](double d) { return rk4(x0, Cs, T, h, d, tau)[0] > 0.5; };
    double lo = 0;
    if (!up(lo) || up(hi)) throw std::invalid_argument("SocialClimate::critical_amplitude: not bracketed");
    for (int it = 0; it < 40; it++) {
      const double m = 0.5 * (lo + hi);
      (up(m) ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "adoption of a norm coupled to one carbon box (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"adoption fraction x", "1"}, {"carbon anomaly C", "ppm"}};
    d.model = "dx/dt = kappa x(1-x)[(x - x_c) + gamma(C/C0 - eta0)], dC/dt = E0(1 - beta x) - lambda C (Huang 2026, ch. 66; engine EC12 Part D)";
    d.limits = {"declared parameters, nothing fitted", "one carbon box with a constant sink", "the engine's clipping is not the law's"};
    return d;
  }
};

// ---------------------------------------------------------------------------------------------------------------
// The naming game with a committed minority.

inline std::array<double, 2> naming_game_rate(double nA, double nB, double p) {
  const double nAB = 1 - p - nA - nB;
  return {-nA * nB + nAB * nAB + nA * nAB + 1.5 * p * nAB, -nA * nB + nAB * nAB + nB * nAB - p * nB};
}
// The state after time T from B-consensus among the uncommitted (RK4, step h).
inline std::array<double, 2> naming_game_after(double p, double T, double h = 0.01) {
  std::array<double, 2> s{0, 1 - p};
  const auto n = static_cast<long>(std::llround(T / h));
  for (long i = 0; i < n; i++) {
    const auto k1 = naming_game_rate(s[0], s[1], p);
    const auto k2 = naming_game_rate(s[0] + h / 2 * k1[0], s[1] + h / 2 * k1[1], p);
    const auto k3 = naming_game_rate(s[0] + h / 2 * k2[0], s[1] + h / 2 * k2[1], p);
    const auto k4 = naming_game_rate(s[0] + h * k3[0], s[1] + h * k3[1], p);
    for (int j = 0; j < 2; j++) s[j] += h / 6 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
  }
  return s;
}
// The fold of the B-dominated branch, by physis's continuation in p.
inline double naming_game_tipping_point() {
  const double p0 = 0.02;
  const auto start = naming_game_after(p0, 2000);
  const auto f = [](const physis::dynamics::State& y, double p, physis::dynamics::State& out) {
    const auto r = naming_game_rate(y[0], y[1], p);
    out[0] = r[0], out[1] = r[1];
  };
  physis::dynamics::ContinuationOptions o;
  o.step = 0.002, o.max_step = 0.01, o.mu_min = 0.0, o.mu_max = 0.3, o.max_points = 20000, o.tolerance = 1e-13;
  const auto B = physis::dynamics::continue_equilibria(f, physis::dynamics::State{start[0], start[1]}, p0, o);
  for (const auto& b : B.bifurcations)
    if (b.kind == physis::dynamics::Bifurcation::Kind::fold) return b.mu;
  throw std::runtime_error("naming_game_tipping_point: no fold");
}

struct NamingOutcome {
  double only_A = 0, only_B = 0, both = 0;  // fractions of all agents, committed included in only_A
};
// N agents, round(pN) committed to A, the rest holding B; `interactions` speaker–listener pairs.
inline NamingOutcome naming_game_agents(std::size_t N, double p, std::size_t interactions, calx::random::Stream& r) {
  const auto committed = static_cast<std::size_t>(std::llround(p * static_cast<double>(N)));
  std::vector<unsigned char> inv(N, 2);  // bit 1: A, bit 2: B
  for (std::size_t i = 0; i < committed; i++) inv[i] = 1;
  for (std::size_t k = 0; k < interactions; k++) {
    const std::size_t s = r.below(N);
    std::size_t l = r.below(N - 1);
    if (l >= s) l++;
    unsigned char word = inv[s];
    if (word == 3) word = r.uniform() < 0.5 ? 1 : 2;
    if (inv[l] & word) {
      if (s >= committed) inv[s] = word;
      if (l >= committed) inv[l] = word;
    } else if (l >= committed) {
      inv[l] |= word;
    }
  }
  NamingOutcome o;
  for (auto v : inv) (v == 1 ? o.only_A : v == 2 ? o.only_B : o.both) += 1.0 / static_cast<double>(N);
  return o;
}

// ---------------------------------------------------------------------------------------------------------------
// The jump process and its linear-noise covariance.

inline std::array<double, 2> kurtz_ctmc(const SocialClimate& m, std::size_t N, double x0, double Cs, double T, calx::random::Stream& r) {
  const double n = static_cast<double>(N);
  auto X = static_cast<long>(std::llround(x0 * n));
  auto M = static_cast<long>(std::llround(Cs * n));
  double t = 0;
  while (true) {
    const double x = static_cast<double>(X) / n, C = static_cast<double>(M) / n, u = C / m.C0 - m.eta0;
    const double logistic = n * m.kappa * x * (1 - x);
    const double wp = logistic * (x + m.gamma * std::max(0.0, u)), wm = logistic * (m.xc + m.gamma * std::max(0.0, -u));
    const double cp = n * m.E0 * (1 - m.beta * x), cm = m.lambda * static_cast<double>(M);
    const double R = wp + wm + cp + cm;
    t += -std::log(r.uniform()) / R;
    if (t > T) break;
    const double v = r.uniform() * R;
    if (v < wp) X++;
    else if (v < wp + wm) X--;
    else if (v < wp + wm + cp) M++;
    else M--;
  }
  return {static_cast<double>(X) / n, static_cast<double>(M) / n};
}

// Σ_xx(T) of the linear-noise approximation from a deterministic start (RK4 on the mean and the covariance).
inline double lna_variance(const SocialClimate& m, double x0, double Cs, double T, double h = 1e-3) {
  // y = (x, C, Sxx, SxC, SCC)
  const auto f = [&](const std::array<double, 5>& y) {
    const double x = y[0], C = y[1], u = C / m.C0 - m.eta0;
    const auto r = m.rate(x, C);
    const double a = m.kappa * ((1 - 2 * x) * m.forcing(x, C) + x * (1 - x)), b = m.kappa * x * (1 - x) * m.gamma / m.C0, c = -m.beta * m.E0, d = -m.lambda;
    const double Bxx = m.kappa * x * (1 - x) * (x + m.xc + m.gamma * std::fabs(u)), Bcc = m.E0 * (1 - m.beta * x) + m.lambda * C;
    const double Sxx = y[2], SxC = y[3], SCC = y[4];
    return std::array<double, 5>{r[0], r[1], 2 * (a * Sxx + b * SxC) + Bxx, a * SxC + b * SCC + c * Sxx + d * SxC, 2 * (c * SxC + d * SCC) + Bcc};
  };
  std::array<double, 5> y{x0, Cs, 0, 0, 0};
  const auto n = static_cast<long>(std::llround(T / h));
  for (long i = 0; i < n; i++) {
    const auto k1 = f(y);
    std::array<double, 5> t1, t2, t3;
    for (int j = 0; j < 5; j++) t1[j] = y[j] + h / 2 * k1[j];
    const auto k2 = f(t1);
    for (int j = 0; j < 5; j++) t2[j] = y[j] + h / 2 * k2[j];
    const auto k3 = f(t2);
    for (int j = 0; j < 5; j++) t3[j] = y[j] + h * k3[j];
    const auto k4 = f(t3);
    for (int j = 0; j < 5; j++) y[j] += h / 6 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
  }
  return y[2];
}

// ---------------------------------------------------------------------------------------------------------------
// Two regions at fixed C.

inline double domino_threshold(double kappa, double x_eff) { return kappa * x_eff * x_eff / 4; }
inline double pinned_adoption(double kappa, double x_eff, double w) { return (x_eff - std::sqrt(x_eff * x_eff - 4 * w / kappa)) / 2; }
// (x_a, x_b) after T: the pioneer held at 1 (hold = true) or moving under the same law.
inline std::array<double, 2> two_regions(double kappa, double x_eff, double w, double xa0, double xb0, double T, bool hold, double h = 0.01) {
  const auto F = [&](double x) { return kappa * x * (1 - x) * (x - x_eff); };
  std::array<double, 2> s{xa0, xb0};
  const auto rate = [&](const std::array<double, 2>& z) {
    return std::array<double, 2>{hold ? 0.0 : F(z[0]) + w * (z[1] - z[0]), F(z[1]) + w * (z[0] - z[1])};
  };
  const auto n = static_cast<long>(std::llround(T / h));
  for (long i = 0; i < n; i++) {
    const auto k1 = rate(s);
    const auto k2 = rate({s[0] + h / 2 * k1[0], s[1] + h / 2 * k1[1]});
    const auto k3 = rate({s[0] + h / 2 * k2[0], s[1] + h / 2 * k2[1]});
    const auto k4 = rate({s[0] + h * k3[0], s[1] + h * k3[1]});
    for (int j = 0; j < 2; j++) s[j] += h / 6 * (k1[j] + 2 * k2[j] + 2 * k3[j] + k4[j]);
  }
  return s;
}

}  // namespace physical_computing::language
