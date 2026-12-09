// Substrates under drift: tracking error and survival, delayed calibration, runaway, fouling, rate-induced tipping
// and compound failures.
//
// *Emerging Computing for Climate Changes* (Huang 2026, ch. 73) argues that a physical computer deployed in a
// changing climate survives only under closed-loop calibration, and states a survival theorem, a delay ceiling, a
// lemma on rate-induced tipping and a Fréchet–Hoeffding floor for compound failures; its suite EC16 draws survival
// counts for six stress vectors. This header holds the models those statements are about, so that each can be held
// to an exact or independent computation (tests/check_drift.cpp).
//
// 1. Tracking error and survival. The error e of a substrate against its moving reference obeys
// de = [f(e) − γ e + v] dt + √(2D) dW (ch. 73's error equation in one dimension, f the substrate's own drift, γ the
// calibration gain, v the forcing velocity, D the diffusivity); it survives while |e| stays within Δ. Open loop with
// f = 0, the one-sided survival P(max_{s≤T} e < a) of a Brownian motion with drift is exact by the reflection
// principle (Bachelier; Lévy):
//   P = Φ((a − vT)/(σ√T)) − exp(2va/σ²) Φ((−a − vT)/(σ√T)),   σ² = 2D,
// (drifted_brownian_survival()), at most the terminal probability Φ((a − vT)/(σ√T)) that ch. 73's part 1 uses as
// its bound. That bound is not general under ch. 73's hypothesis Λ ≥ 0: with f = Λe, Λ > 0, and the unstable point
// −v/Λ inside the tolerance, survival decays at a rate near Λ while the bound decays at v²/(4D), and for long horizons
// survival exceeds it (the check gives a case). For any drift b(e) and walls at either end, diffusion_survival() gives the survival and the mean exit
// time from the generator of a birth–death chain on a grid (rates D/h² ± b/(2h), the Markov-chain approximation of
// Kushner and Dupuis 2001, second order in h when the grid Péclet number |b| h/(2D) is below 1), through physis's
// phase-type law (first_passage.hpp: survival α exp(Tt) 1, mean α (−T)⁻¹ 1). This is a general method that names
// no device: provisional, to move to physis (statistical_mechanics).
//
// Under feedback, ch. 73 builds the barrier ΔU = μ (Δ − r)²/2 (μ = γ − Λ the net contraction, r = v/μ the lag) and
// bounds survival below by exp(−κ₀ e^{−ΔU/D} T), κ₀ = μ √(ΔU/(πD)) (kramers_wall_rate()). κ₀ e^{−ΔU/D} is the
// asymptotic rate of escape over a wall from a harmonic well as ΔU/D → ∞ (Laplace's method on the exact mean
// first-passage time); it is not a bound at finite ΔU/D, and it leaves out the second wall at −Δ. The check shows
// where it holds and where it fails.
//
// 2. Delayed calibration (ch. 73's delay theorem). e' = Λ e − γ e(t − τ) is asymptotically stable exactly when
// τ < τ_max = arccos(Λ/γ) / √(γ² − Λ²) for |Λ| < γ (Hayes 1950; for Λ ≤ −γ every delay is stable, for Λ ≥ γ none)
// (delay_margin()). In physis's form x' = a x + b x(t − τ), a = Λ and b = −γ: physis's hopf_gain(a, τ) covers a ≤ 0
// and characteristic_root() any root; the check holds the closed form to both and to physis's DelayIntegrator.
// Λ τ_max < 1 always (tan θ > θ). The localizability horizon is τ_max at the least admissible gain
// γ_crit = Λ + v/((1 − η)Δ) (localizability_horizon()); τ_max decreases in γ.
//
// 3. Thermal runaway (Semenov 1928). A body of heat capacity C heated by a reaction or a leakage current
// P₀ e^{−Θ/T} (Θ = E/k_B the activation temperature) and cooled by conductance G to ambient T_a:
// C dT/dt = P₀ e^{−Θ/T} − G (T − T_a). Its low steady state disappears at a fold where heating and cooling are
// tangent: T* − T_a = T*²/Θ, so T* = (Θ/2)(1 − √(1 − 4T_a/Θ)) (no fold when 4T_a ≥ Θ), at the critical power
// P₀* = G (T* − T_a) e^{Θ/T*} (semenov_fold()). Frank-Kamenetskii's exponential approximation (linearising the
// exponent about T_a) gives P₀* ≈ G T_a² e^{Θ/T_a}/(Θ e), exact as Θ/T_a → ∞. ch. 73 names thermal runaway among its
// failure physics without stating a model; this is the standard one. arrhenius_retention_ratio() gives the change of
// an Arrhenius time τ₀ e^{ΔE/k_B T} under warming, which ch. 73 quotes for low-barrier junctions.
//
// 4. Fouling (ch. 73's vector V2). Logistic film growth b(t) = b_max / (1 + (b_max/b₀ − 1) e^{−r t}) narrowing a
// channel of radius r₀, whose Poiseuille conductance falls as (1 − b/r₀)⁴; the time to a conductance fraction g* is
// t* = (1/r) ln[(b*/(b_max − b*)) ((b_max − b₀)/b₀)], b* = r₀ (1 − g*^{1/4}) (fouling_time()). Periodic cleaning that
// resets b to b₀ keeps the conductance above g* exactly when its interval is below t*: an impulsive schedule, not
// the delayed linear feedback through which ch. 73's delay theorem treats fouling.
//
// 5. Shocks. Poisson shocks at rate ν, each lethal with probability p, leave survival exp(−ν p T) (thinning).
//
// 6. Rate-induced tipping (Ashwin, Wieczorek, Vitolo and Cox 2012). For a family moved by translation,
// x' = g(x − x*(λ)) with λ' = r, the comoving error y = x − x*(λ) obeys y' = g(y) − r x*'(λ); a trajectory that
// starts at the stable point keeps up exactly while r |x*'| < max |g| over the basin between the stable point and
// the threshold (translation_critical_rate()). ch. 73's lemma uses r_crit = γ w / |x*'| (γ the restoring rate at the
// stable point, w the basin's width), the linear extrapolation of g; for quadratic g (the normal form
// x' = (x + λ)² − 1) the true value is γ w/4, so the lemma overstates the safe rate fourfold, and its guard
// R_lag ≥ η with η ∈ (0.4, 0.7) stays silent on trajectories that tip for R_lag ∈ (1/4, η) (rate_lag_ratio()).
// The lemma's first part (the frozen lag-1 autocorrelation e^{−γΔt} and variance σ²/(2γ) stay bounded) is correct.
//
// 7. Compound failures (ch. 73's Fréchet–Hoeffding theorem). With marginal survivals S_i = 1 − q_i and nothing known
// of their dependence, max(0, 1 − Σ q_i) ≤ P(all survive) ≤ min S_i (Fréchet 1951; Hoeffding 1940), the
// independent product between (frechet_bounds()). For two vectors S = S₁S₂ + ρ σ₁σ₂ (σ_i² = q_i(1 − q_i), ρ the
// correlation of the failure indicators), so the correlation that brings S to a target is
// (target − S₁S₂)/(σ₁σ₂) (correlation_for_survival()). With pairwise joint failures known too, the exact bounds are
// linear programmes over the 2ⁿ atoms (joint_survival_bounds(), calx's simplex method; n ≤ 12).
//
// 8. EC16's counts. EC16 draws each trial's survival as a Bernoulli variable at a declared failure probability, so
// its counts are binomial and test nothing about the dynamics; binomial_not_greater() gives P(Y ≤ X) for independent
// binomials, the chance that a mitigated count fails to exceed an unmitigated one (log-space sums; a general method,
// provisional: to move to tyche).
//
// Limits: one dimension throughout (ch. 73's theorem is stated in d dimensions, where the radial process gains an
// outward drift (d − 1)D/R that the one-dimensional barrier leaves out; not built); linear feedback and constant
// delay; constant forcing velocity; the fouling and runaway models are the textbook ones with every coefficient the
// caller's. Checks: tests/check_drift.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/optimisation/linear_programming.hpp>
#include <calx/optimisation/minimise.hpp>
#include <physis/statistical_mechanics/first_passage.hpp>

namespace physical_computing::computer {

inline double standard_normal_cdf(double x) { return 0.5 * std::erfc(-x / std::numbers::sqrt2); }
// ln Φ(x), by the asymptotic series below x = −30 where Φ underflows (relative error below 10⁻⁸ there).
inline double log_standard_normal_cdf(double x) {
  if (x > -30) return std::log(standard_normal_cdf(x));
  const double x2 = x * x;
  return -0.5 * x2 - std::log(-x) - 0.5 * std::log(2 * std::numbers::pi) + std::log1p(-1 / x2 + 3 / (x2 * x2));
}

// ---- 1. Tracking error and survival ----

// P(max_{0≤s≤T} e(s) < a) for e(s) = v s + √(2D) W(s), e(0) = 0, a > 0.
inline double drifted_brownian_survival(double a, double v, double diffusivity, double t) {
  if (!(a > 0) || !(diffusivity > 0) || !(t > 0)) throw std::invalid_argument("physical_computing::computer::drifted_brownian_survival: a > 0, D > 0, T > 0");
  const double s = std::sqrt(2 * diffusivity * t);
  const double first = standard_normal_cdf((a - v * t) / s);
  // exp(2va/σ²) Φ(·) in logarithms, the factor large where Φ is small
  const double log_second = v * a / diffusivity + log_standard_normal_cdf((-a - v * t) / s);
  return std::max(0.0, first - std::exp(log_second));
}
// The terminal probability P(e(T) < a) = Φ((a − vT)/√(2DT)), ch. 73's part-1 bound (with f = 0 and no shocks).
inline double terminal_probability(double a, double v, double diffusivity, double t) {
  return standard_normal_cdf((a - v * t) / std::sqrt(2 * diffusivity * t));
}

struct DiffusionSurvival {
  double survival = 0;     // P(no exit by T)
  double mean_exit = 0;    // E[exit time] (infinite when no wall absorbs)
  double max_peclet = 0;   // max |b| h / (2D) on the grid; below 1 the rates are positive and the scheme second order
};

// Survival in (lower, upper) of de = b(e) dt + √(2D) dW from x0, each end absorbing or reflecting, by the
// birth–death chain on `cells` cells (provisional: to move to physis).
inline DiffusionSurvival diffusion_survival(const std::function<double(double)>& drift, double diffusivity, double lower, double upper, bool lower_absorbing,
                                            bool upper_absorbing, double x0, double t, std::size_t cells = 400) {
  if (!(upper > lower) || !(diffusivity > 0) || !(t >= 0) || cells < 4) throw std::invalid_argument("physical_computing::computer::diffusion_survival: lower < upper, D > 0, T ≥ 0, at least 4 cells");
  if (!(x0 > lower && x0 < upper)) throw std::invalid_argument("physical_computing::computer::diffusion_survival: x0 inside the interval");
  if (!lower_absorbing && !upper_absorbing) throw std::invalid_argument("physical_computing::computer::diffusion_survival: at least one absorbing wall");
  const double h = (upper - lower) / static_cast<double>(cells);
  // grid nodes 0..cells; transient: interior nodes, plus a reflecting end's node; one extra state is the outside
  std::vector<std::size_t> node;
  for (std::size_t i = 0; i <= cells; i++) {
    if (i == 0 && lower_absorbing) continue;
    if (i == cells && upper_absorbing) continue;
    node.push_back(i);
  }
  const std::size_t m = node.size(), outside = m;
  calx::linalg::Matrix k(m + 1);
  DiffusionSurvival out;
  const double base = diffusivity / (h * h);
  for (std::size_t a = 0; a < m; a++) {
    const std::size_t i = node[a];
    const double x = lower + h * static_cast<double>(i), b = drift(x);
    out.max_peclet = std::max(out.max_peclet, std::fabs(b) * h / (2 * diffusivity));
    double up = base + b / (2 * h), dn = base - b / (2 * h);
    if (up < 0 || dn < 0) {  // upwind where the central rates would turn negative (first order there)
      up = base + std::max(b, 0.0) / h;
      dn = base + std::max(-b, 0.0) / h;
    }
    // a reflecting end: the ghost node mirrors its neighbour, so the drift term cancels and the rate inward is 2D/h²
    if (i == 0) dn = 0, up = 2 * base;
    if (i == cells) up = 0, dn = 2 * base;
    if (dn > 0) k(a, (i == 1 && lower_absorbing) ? outside : a - 1) += dn;
    if (up > 0) k(a, (i + 1 == cells && upper_absorbing) ? outside : a + 1) += up;
  }
  // the start: linear weights on the two nodes about x0
  std::vector<double> alpha(m, 0.0);
  const double pos = (x0 - lower) / h;
  const std::size_t i0 = static_cast<std::size_t>(std::floor(pos));
  const double w = pos - static_cast<double>(i0);
  auto put = [&](std::size_t i, double weight) {
    for (std::size_t a = 0; a < m; a++)
      if (node[a] == i) alpha[a] += weight;
  };
  put(i0, 1 - w);
  if (w > 0) put(i0 + 1, w);
  std::vector<std::size_t> transient(m);
  for (std::size_t a = 0; a < m; a++) transient[a] = a;
  const auto pt = physis::statistical_mechanics::phase_type(k, transient, alpha);
  out.survival = pt.survival(t);
  out.mean_exit = pt.moment(1);
  return out;
}

// ch. 73's closed-loop barrier and Kramers rate.
struct CalibrationBarrier {
  double net_rate = 0;   // μ = γ − Λ
  double lag = 0;        // r = v/μ
  double barrier = 0;    // ΔU = μ (Δ − r)²/2 (in units of e²/time, so that ΔU/D is dimensionless)
};
inline CalibrationBarrier calibration_barrier(double gain, double instability, double velocity, double tolerance) {
  CalibrationBarrier c;
  c.net_rate = gain - instability;
  if (!(c.net_rate > 0)) throw std::invalid_argument("physical_computing::computer::calibration_barrier: γ > Λ");
  c.lag = velocity / c.net_rate;
  if (!(c.lag < tolerance)) throw std::invalid_argument("physical_computing::computer::calibration_barrier: the lag v/μ within the tolerance");
  c.barrier = 0.5 * c.net_rate * (tolerance - c.lag) * (tolerance - c.lag);
  return c;
}
// γ_crit = Λ + v/((1 − η)Δ), ch. 73's calibration bandwidth inequality.
inline double critical_gain(double instability, double velocity, double margin, double tolerance) {
  if (!(margin > 0 && margin < 1) || !(tolerance > 0)) throw std::invalid_argument("physical_computing::computer::critical_gain: η in (0, 1), Δ > 0");
  return instability + velocity / ((1 - margin) * tolerance);
}
// κ₀ e^{−ΔU/D} with κ₀ = μ √(ΔU/(πD)): the asymptotic rate over a wall from a harmonic well.
inline double kramers_wall_rate(double net_rate, double barrier, double diffusivity) {
  return net_rate * std::sqrt(barrier / (std::numbers::pi * diffusivity)) * std::exp(-barrier / diffusivity);
}

// ---- 2. Delayed calibration ----

// τ_max of e' = Λ e − γ e(t − τ): ∞ when Λ ≤ −γ (stable at every delay), 0 when Λ ≥ γ (unstable at τ = 0).
inline double delay_margin(double instability, double gain) {
  if (!(gain > 0)) throw std::invalid_argument("physical_computing::computer::delay_margin: γ > 0");
  if (instability <= -gain) return std::numeric_limits<double>::infinity();
  if (instability >= gain) return 0.0;
  return std::acos(instability / gain) / std::sqrt(gain * gain - instability * instability);
}
inline double localizability_horizon(double instability, double velocity, double margin, double tolerance) {
  return delay_margin(instability, critical_gain(instability, velocity, margin, tolerance));
}

// ---- 3. Thermal runaway ----

struct SemenovFold {
  bool exists = false;          // 4 T_a < Θ
  double temperature = 0;       // T*, K
  double critical_power = 0;    // P₀*, W (for conductance G)
  double frank_kamenetskii = 0; // G T_a² e^{Θ/T_a}/(Θ e), W
};
inline SemenovFold semenov_fold(double activation_temperature, double ambient, double conductance) {
  if (!(activation_temperature > 0 && ambient > 0 && conductance > 0)) throw std::invalid_argument("physical_computing::computer::semenov_fold: Θ, T_a, G > 0");
  SemenovFold f;
  f.frank_kamenetskii = conductance * ambient * ambient * std::exp(activation_temperature / ambient) / (activation_temperature * std::numbers::e);
  const double disc = 1 - 4 * ambient / activation_temperature;
  if (!(disc > 0)) return f;
  f.exists = true;
  f.temperature = 0.5 * activation_temperature * (1 - std::sqrt(disc));
  f.critical_power = conductance * (f.temperature - ambient) * std::exp(activation_temperature / f.temperature);
  return f;
}
// C dT/dt for the Semenov balance.
inline double semenov_rate(double temperature, double prefactor, double activation_temperature, double conductance, double ambient, double heat_capacity) {
  return (prefactor * std::exp(-activation_temperature / temperature) - conductance * (temperature - ambient)) / heat_capacity;
}
// τ(T0)/τ(T0 + ΔT) for an Arrhenius time τ₀ e^{ΔE/(k_B T)} with barrier ΔE = β k_B T0.
inline double arrhenius_retention_ratio(double barrier_over_kt0, double t0, double warming) {
  return std::exp(barrier_over_kt0 * (1 - t0 / (t0 + warming)));
}

// ---- 4. Fouling ----

inline double logistic_thickness(double b0, double b_max, double rate, double t) {
  if (!(b0 > 0 && b_max > b0 && rate > 0)) throw std::invalid_argument("physical_computing::computer::logistic_thickness: 0 < b₀ < b_max, r > 0");
  return b_max / (1 + (b_max / b0 - 1) * std::exp(-rate * t));
}
inline double poiseuille_fraction(double thickness, double radius) {
  if (!(radius > 0) || thickness < 0 || thickness > radius) throw std::invalid_argument("physical_computing::computer::poiseuille_fraction: 0 ≤ b ≤ r₀");
  const double x = 1 - thickness / radius;
  return x * x * x * x;
}
// The time for the conductance to fall to g* (∞ if the film never gets that thick, 0 if it already is).
inline double fouling_time(double b0, double b_max, double rate, double radius, double conductance_fraction) {
  if (!(conductance_fraction > 0 && conductance_fraction < 1)) throw std::invalid_argument("physical_computing::computer::fouling_time: g* in (0, 1)");
  const double b_star = radius * (1 - std::pow(conductance_fraction, 0.25));
  if (b_star <= b0) return 0.0;
  if (b_star >= b_max) return std::numeric_limits<double>::infinity();
  return std::log(b_star / (b_max - b_star) * (b_max - b0) / b0) / rate;
}

// ---- 5. Shocks ----

inline double thinned_poisson_survival(double rate, double lethality, double t) { return std::exp(-rate * lethality * t); }

// ---- 6. Rate-induced tipping ----

// ch. 73's rate-lag ratio R_lag = |x*'(λ) λ'| / (γ w) and its critical rate γ w / |x*'|.
inline double rate_lag_ratio(double rate, double slope, double restoring_rate, double width) { return std::fabs(slope * rate) / (restoring_rate * width); }
inline double lemma_critical_rate(double slope, double restoring_rate, double width) { return restoring_rate * width / std::fabs(slope); }
// The exact critical rate for a family moved by translation: max |g| between the stable point and the threshold,
// over |x*'| (g of one sign and |g| unimodal there).
inline double translation_critical_rate(const std::function<double(double)>& g, double y_stable, double y_threshold, double slope) {
  const double lo = std::min(y_stable, y_threshold), hi = std::max(y_stable, y_threshold);
  const auto m = calx::optimisation::brent_minimise([&](double y) { return -std::fabs(g(y)); }, lo, hi, 1e-12);
  return -m.f / std::fabs(slope);
}

// ---- 7. Compound failures ----

struct FrechetBounds {
  double lower = 0, upper = 0, independent = 0;
};
inline FrechetBounds frechet_bounds(const std::vector<double>& failure) {
  FrechetBounds b;
  double sum = 0;
  b.upper = 1;
  b.independent = 1;
  for (double q : failure) {
    if (!(q >= 0 && q <= 1)) throw std::invalid_argument("physical_computing::computer::frechet_bounds: probabilities in [0, 1]");
    sum += q;
    b.upper = std::min(b.upper, 1 - q);
    b.independent *= 1 - q;
  }
  b.lower = std::max(0.0, 1 - sum);
  return b;
}
// The correlation of two failure indicators that makes P(both survive) equal `target`.
inline double correlation_for_survival(double q1, double q2, double target) {
  const double s1 = std::sqrt(q1 * (1 - q1)), s2 = std::sqrt(q2 * (1 - q2));
  if (!(s1 > 0 && s2 > 0)) throw std::invalid_argument("physical_computing::computer::correlation_for_survival: failure probabilities in (0, 1)");
  return (target - (1 - q1) * (1 - q2)) / (s1 * s2);
}

// The least and greatest P(all survive) over every joint law with the given marginal failure probabilities and,
// when given (n × n, NaN where unknown), pairwise joint failure probabilities: linear programmes over 2ⁿ atoms.
struct JointBounds {
  bool feasible = false;
  double lower = 0, upper = 0;
};
inline JointBounds joint_survival_bounds(const std::vector<double>& failure, const std::vector<std::vector<double>>& pairwise = {}) {
  const std::size_t n = failure.size();
  if (n == 0 || n > 12) throw std::invalid_argument("physical_computing::computer::joint_survival_bounds: 1 to 12 events");
  const std::size_t atoms = std::size_t{1} << n;
  std::vector<std::vector<double>> rows;
  std::vector<double> rhs;
  rows.push_back(std::vector<double>(atoms, 1.0));
  rhs.push_back(1.0);
  for (std::size_t i = 0; i < n; i++) {
    std::vector<double> r(atoms, 0.0);
    for (std::size_t w = 0; w < atoms; w++) r[w] = (w >> i & 1u) ? 1.0 : 0.0;
    rows.push_back(r);
    rhs.push_back(failure[i]);
  }
  for (std::size_t i = 0; i < pairwise.size() && i < n; i++)
    for (std::size_t j = i + 1; j < pairwise[i].size() && j < n; j++) {
      if (std::isnan(pairwise[i][j])) continue;
      std::vector<double> r(atoms, 0.0);
      for (std::size_t w = 0; w < atoms; w++) r[w] = ((w >> i & 1u) && (w >> j & 1u)) ? 1.0 : 0.0;
      rows.push_back(r);
      rhs.push_back(pairwise[i][j]);
    }
  calx::optimisation::LinearProgram lp;
  lp.c.assign(atoms, 0.0);
  lp.a_eq = calx::linalg::Rectangular(rows.size(), atoms);
  for (std::size_t r = 0; r < rows.size(); r++)
    for (std::size_t w = 0; w < atoms; w++) lp.a_eq(r, w) = rows[r][w];
  lp.b_eq = rhs;
  JointBounds b;
  lp.c[0] = 1.0;  // atom 0: every event survives
  const auto lo = calx::optimisation::simplex(lp);
  lp.c[0] = -1.0;
  const auto hi = calx::optimisation::simplex(lp);
  if (lo.status != calx::optimisation::LpStatus::optimal || hi.status != calx::optimisation::LpStatus::optimal) return b;
  b.feasible = true;
  b.lower = lo.value;
  b.upper = -hi.value;
  return b;
}

// ---- 8. Binomial counts ----

// P(Y ≤ X) for independent X ~ Bin(n1, p1) and Y ~ Bin(n2, p2) (provisional: to move to tyche).
inline double binomial_not_greater(std::int64_t n1, double p1, std::int64_t n2, double p2) {
  auto log_pmf = [](std::int64_t n, double p, std::int64_t k) {
    if (p <= 0) return k == 0 ? 0.0 : -std::numeric_limits<double>::infinity();
    if (p >= 1) return k == n ? 0.0 : -std::numeric_limits<double>::infinity();
    const double nd = static_cast<double>(n), kd = static_cast<double>(k);
    return std::lgamma(nd + 1) - std::lgamma(kd + 1) - std::lgamma(nd - kd + 1) + kd * std::log(p) + (nd - kd) * std::log1p(-p);
  };
  // Σ_x P(X = x) P(Y ≤ x), summed in logarithms term by term
  double total = 0;
  std::vector<double> cdf_y(static_cast<std::size_t>(n2) + 1);
  double run = 0;
  for (std::int64_t y = 0; y <= n2; y++) {
    run += std::exp(log_pmf(n2, p2, y));
    cdf_y[static_cast<std::size_t>(y)] = run;
  }
  for (std::int64_t x = 0; x <= n1; x++) {
    const double fy = cdf_y[static_cast<std::size_t>(std::min(x, n2))];
    if (fy > 0) total += std::exp(log_pmf(n1, p1, x) + std::log(fy));
  }
  return total;
}

}  // namespace physical_computing::computer
