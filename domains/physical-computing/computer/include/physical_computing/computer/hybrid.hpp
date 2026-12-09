// Hybrids of substrates: portfolios of workloads, cascaded pipelines, interfaces and precision budgets.
//
// *Emerging Computing for Climate Changes* (Huang 2026) composes substrates in two ways. Ch. 70 routes whole
// workloads to substrates (a portfolio) and aggregates their advantage by a "generalised thermodynamic Amdahl law";
// ch. 72 chains substrates into pipelines from a sensor to a decision (six "blueprints"), with interfaces between
// stages, an end-to-end wall-plug ratio, impedance budgets and a cascaded thermodynamic uncertainty bound. This header
// holds the computations those chapters rest on, each a closed form held to brute force in tests/check_hybrid.cpp.
//
// 1. Portfolios (ch. 70's theorem on the generalised Amdahl law). A baseline spends shares π_m of its energy on
// workloads W_m and π_0 on work no substrate takes (π_0 + Σ π_m = 1). Routing a fraction α_{k,m} of W_m to substrate
// S_k costs α_{k,m} π_m (1/R_{k,m} + η_{k,m}) of the baseline's total, R the wall-plug ratio and η an overhead of
// orchestration as a fraction of W_m's baseline energy; the baseline itself is the option with cost 1. So
//   E_hyb / E_base = π_0 + Σ_m π_m Σ_k α_{k,m} (1/R_{k,m} + η_{k,m}),   R_port = (E_hyb / E_base)^{-1},
// the energy-weighted harmonic mean of the effective ratios; it is Amdahl's law (Amdahl 1967) with energy in place
// of time, and R_port ≤ 1/π_0 whatever the ratios. The energy is affine in α, so its least value puts all of W_m on
// argmin_k (1/R_{k,m} + η_{k,m}), the baseline kept on a tie (best_routing()).
//
// A latency budget changes that. Split one workload's volume over substrates, a unit on S_k costing energy c_k and
// time τ_k, all of it within a time budget τ_max (time-sharing one channel): minimise Σ α_k c_k subject to
// Σ α_k = 1, Σ α_k τ_k ≤ τ_max, α ≥ 0. A linear programme with two constraints has an optimal vertex with at most
// two positive coordinates, so the optimum is a single substrate or the mix of two that meets τ_max exactly;
// split_within_latency() enumerates those (exact; held to calx's simplex method).
//
// 2. Pipelines (ch. 72's theorem on compositional end-to-end wall-plug reduction). Stage k receives d_{k−1} = R_{k−1} d_0
// channels (R_k = ρ_1 ⋯ ρ_k, ρ ∈ (0, 1] its compression), spends e_{k,base}/A_k per channel, and its output crosses
// an interface at e_tx,k per channel; the last stage emits R_K d_0 symbols at e_alert. A cloud baseline digitises,
// transmits and computes on all d_0 channels. Per input channel
//   e_base = e_ADC + e_comm + Σ_k e_{k,base},   e_hyb = Σ_k R_{k−1} e_{k,base}/A_k + Σ_{k<K} R_k e_tx,k + R_K e_alert,
// and A_e2e = e_base / e_hyb. The chapter's two bounds follow: with front-end compression, 1/A_e2e ≤ 1/A_1 +
// R_1 (e_tx,1 + Σ_{k≥2} (e_{k,base}/A_k + e_tx,k)) / e_base (e_alert counted as e_tx,K); and with R_1 = 1 the
// interface after stage 1 caps A_e2e < e_base / e_tx,1 however large the later advantages. pipeline_accounts() books
// both sides as wall-plug accounts (stage compute at the core, interfaces at conversion, links at memory and I/O,
// alerts at control), so that the ratio, the core's share and the dominant boundary come from wallplug.hpp.
//
// 3. Interfaces. A source of internal impedance Z_S driving a load Z_L delivers the fraction 4 R_S R_L / |Z_S + Z_L|²
// of its available power (R = Re Z), which equals 1 − |Γ|² for the power-wave reflection coefficient
// Γ = (Z_L − Z_S*)/(Z_L + Z_S) (Kurokawa 1965) and is 1 at the conjugate match Z_L = Z_S*. The voltage-wave form
// |(Z_L − Z_S)/(Z_L + Z_S)|², which ch. 72 uses for its reflection loss, agrees only for real impedances and is not
// zero at a conjugate match (voltage_wave_reflection()). A chain of converters of efficiencies η_i delivering E draws
// E / Π η_i; its loss is booked at the conversion boundary (add_converter_chain()).
//
// 4. Cascaded precision (ch. 72's proposition on the cascaded thermodynamic uncertainty bound). With independent
// stages and linearised propagation, δ_e2e² = Σ_j Γ_j² δ_j², Γ_j the log-sensitivity of the output to stage j; the
// thermodynamic uncertainty relation (Barato and Seifert 2015; Gingrich et al. 2016) bounds δ_j² ≥ 2 k_B χ_j / Σ_j
// with Σ_j = Σ_j,amb + E_j/T_j the entropy produced (χ_j ≤ 1 a kinetic factor), so
//   δ_e2e² ≥ 2 k_B Σ_j Γ_j² χ_j / (Σ_j,amb + E_j/T_j)   (cascade_variance_floor()).
// For active stages (Σ_amb = 0) under a residual budget δ_rem² (the target less the ambient stages' floor), the least
// total energy is E_min = (2 k_B / δ_rem²)(Σ_j Γ_j √(χ_j T_j))², at E_j ∝ Γ_j √(χ_j T_j) (Cauchy–Schwarz;
// optimal_allocation()); equal energies cost N Σ a_j / (Σ √a_j)² ≥ 1 times as much (a_j = Γ_j² χ_j T_j). Making
// stage 1 ambient-driven divides E_min by (1 + Γ_1 √(χ_1 T_1) / S)², S the sum over the other active stages: the
// chapter's factor (Γ_1/S)² leaves out the 1. A stage cooled to T_j < T_0 with its heat lifted to T_0 at a fraction
// f of Carnot's coefficient (wallplug.hpp's lift_work()) costs at the wall E_j (T_j + (T_0 − T_j)/f)/T_j, so at the
// bound the wall energy goes with T_eff = T_j + (T_0 − T_j)/f ≥ T_0: cooling a classical stage limited by the
// thermodynamic uncertainty relation never lowers its wall-plug cost, breaking even only at Carnot.
//
// Limits: linear routing (no congestion, no interaction between workloads); a pipeline's energies are per channel
// and its compressions fixed; impedances at one frequency; the precision budget assumes independent stage noise,
// first-order propagation and a TUR-saturating stage (a floor, not a design). Checks: tests/check_hybrid.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include <physical_computing/computer/wallplug.hpp>
#include <physis/units/constants.hpp>

namespace physical_computing::computer {

// ---- 1. Portfolios ----

struct Portfolio {
  double residual_share = 0;                  // π_0
  std::vector<double> shares;                 // π_m, one per workload
  std::vector<std::vector<double>> ratio;     // R[k][m] > 0, one row per substrate
  std::vector<std::vector<double>> overhead;  // η[k][m] ≥ 0; empty: none
};

// A routing: alpha[k][m] for substrates k = 0..K−1 and the baseline as row K; each column sums to 1.
using Routing = std::vector<std::vector<double>>;

inline void validate(const Portfolio& p) {
  const std::size_t m = p.shares.size();
  double total = p.residual_share;
  for (double s : p.shares) {
    if (!(s >= 0)) throw std::invalid_argument("physical_computing::computer::Portfolio: non-negative shares");
    total += s;
  }
  if (!(p.residual_share >= 0) || std::fabs(total - 1.0) > 1e-12) throw std::invalid_argument("physical_computing::computer::Portfolio: π_0 + Σ π_m = 1");
  for (const auto& row : p.ratio) {
    if (row.size() != m) throw std::invalid_argument("physical_computing::computer::Portfolio: one ratio per workload");
    for (double r : row)
      if (!(r > 0)) throw std::invalid_argument("physical_computing::computer::Portfolio: positive ratios");
  }
  if (!p.overhead.empty() && p.overhead.size() != p.ratio.size()) throw std::invalid_argument("physical_computing::computer::Portfolio: one overhead row per substrate");
  for (const auto& row : p.overhead) {
    if (row.size() != m) throw std::invalid_argument("physical_computing::computer::Portfolio: one overhead per workload");
    for (double e : row)
      if (!(e >= 0)) throw std::invalid_argument("physical_computing::computer::Portfolio: non-negative overheads");
  }
}

// The effective cost of W_m on S_k as a fraction of W_m's baseline energy: 1/R + η; the baseline (k = K) costs 1.
inline double effective_cost(const Portfolio& p, std::size_t k, std::size_t m) {
  if (k == p.ratio.size()) return 1.0;
  return 1.0 / p.ratio.at(k).at(m) + (p.overhead.empty() ? 0.0 : p.overhead[k][m]);
}

// E_hyb / E_base under a routing.
inline double energy_fraction(const Portfolio& p, const Routing& alpha) {
  validate(p);
  const std::size_t K = p.ratio.size(), M = p.shares.size();
  if (alpha.size() != K + 1) throw std::invalid_argument("physical_computing::computer::energy_fraction: one routing row per substrate and one for the baseline");
  double e = p.residual_share;
  for (std::size_t m = 0; m < M; m++) {
    double col = 0, inner = 0;
    for (std::size_t k = 0; k <= K; k++) {
      const double a = alpha[k].at(m);
      if (!(a >= 0)) throw std::invalid_argument("physical_computing::computer::energy_fraction: non-negative routing");
      col += a;
      inner += a * effective_cost(p, k, m);
    }
    if (std::fabs(col - 1.0) > 1e-12) throw std::invalid_argument("physical_computing::computer::energy_fraction: each workload routed in full");
    e += p.shares[m] * inner;
  }
  return e;
}
inline double portfolio_ratio(const Portfolio& p, const Routing& alpha) { return 1.0 / energy_fraction(p, alpha); }
inline double amdahl_ceiling(double residual_share) {
  return residual_share > 0 ? 1.0 / residual_share : std::numeric_limits<double>::infinity();
}

// The least-energy routing: each workload wholly on argmin_k (1/R + η), the baseline kept on a tie.
inline Routing best_routing(const Portfolio& p) {
  validate(p);
  const std::size_t K = p.ratio.size(), M = p.shares.size();
  Routing a(K + 1, std::vector<double>(M, 0.0));
  for (std::size_t m = 0; m < M; m++) {
    std::size_t best = K;
    for (std::size_t k = 0; k < K; k++)
      if (effective_cost(p, k, m) < effective_cost(p, best, m)) best = k;
    a[best][m] = 1.0;
  }
  return a;
}

// Routing restricted to a set of substrates (the baseline always available): each workload on the best member.
inline Routing routing_within(const Portfolio& p, const std::vector<std::size_t>& allowed) {
  validate(p);
  const std::size_t K = p.ratio.size(), M = p.shares.size();
  Routing a(K + 1, std::vector<double>(M, 0.0));
  for (std::size_t m = 0; m < M; m++) {
    std::size_t best = K;
    for (std::size_t k : allowed)
      if (effective_cost(p, k, m) < effective_cost(p, best, m)) best = k;
    a[best][m] = 1.0;
  }
  return a;
}

// One workload split over substrates under a time budget.
struct Split {
  bool feasible = false;
  std::vector<double> fraction;  // α_k
  double energy = std::numeric_limits<double>::infinity();  // Σ α_k c_k per unit of the workload
  double time = 0;                                          // Σ α_k τ_k
};

inline Split split_within_latency(const std::vector<double>& energy, const std::vector<double>& time, double time_budget) {
  const std::size_t n = energy.size();
  if (n == 0 || time.size() != n) throw std::invalid_argument("physical_computing::computer::split_within_latency: one energy and one time per substrate");
  for (std::size_t i = 0; i < n; i++)
    if (!(energy[i] >= 0) || !(time[i] >= 0)) throw std::invalid_argument("physical_computing::computer::split_within_latency: non-negative energies and times");
  Split best;
  best.fraction.assign(n, 0.0);
  auto consider = [&](std::size_t i, std::size_t j, double ai) {
    const double e = ai * energy[i] + (1 - ai) * energy[j];
    if (e < best.energy) {
      best.feasible = true;
      best.energy = e;
      best.fraction.assign(n, 0.0);
      best.fraction[i] += ai;
      best.fraction[j] += 1 - ai;
      best.time = ai * time[i] + (1 - ai) * time[j];
    }
  };
  for (std::size_t i = 0; i < n; i++)
    if (time[i] <= time_budget) consider(i, i, 1.0);
  // a mix of a fast substrate i and a slow j meeting the budget exactly
  for (std::size_t i = 0; i < n; i++)
    for (std::size_t j = 0; j < n; j++)
      if (time[i] <= time_budget && time[j] > time_budget) consider(i, j, (time[j] - time_budget) / (time[j] - time[i]));
  return best;
}

// ---- 2. Pipelines ----

struct PipelineStage {
  double compression = 1;     // ρ_k ∈ (0, 1]
  double baseline_energy = 0; // e_{k,base}, J per channel entering the stage, on the baseline
  double advantage = 1;       // A_k > 0: the stage's energy per channel is e_{k,base} / A_k
  double transduction = 0;    // e_tx,k, J per channel leaving the stage (not used for the last stage)
};

struct Pipeline {
  double adc = 0, comm = 0;  // the baseline's e_ADC and e_comm, J per raw channel
  std::vector<PipelineStage> stages;
  double alert = 0;          // e_alert, J per output symbol
};

inline void validate(const Pipeline& p) {
  if (p.stages.empty()) throw std::invalid_argument("physical_computing::computer::Pipeline: at least one stage");
  if (!(p.adc >= 0 && p.comm >= 0 && p.alert >= 0)) throw std::invalid_argument("physical_computing::computer::Pipeline: non-negative energies");
  for (const auto& s : p.stages)
    if (!(s.compression > 0 && s.compression <= 1) || !(s.baseline_energy >= 0) || !(s.advantage > 0) || !(s.transduction >= 0))
      throw std::invalid_argument("physical_computing::computer::Pipeline: compressions in (0, 1], positive advantages, non-negative energies");
}

inline double baseline_energy_per_channel(const Pipeline& p) {
  validate(p);
  double e = p.adc + p.comm;
  for (const auto& s : p.stages) e += s.baseline_energy;
  return e;
}
inline double hybrid_energy_per_channel(const Pipeline& p) {
  validate(p);
  double e = 0, r = 1;  // r = R_{k−1}
  for (std::size_t k = 0; k < p.stages.size(); k++) {
    const auto& s = p.stages[k];
    e += r * s.baseline_energy / s.advantage;
    r *= s.compression;
    e += k + 1 < p.stages.size() ? r * s.transduction : r * p.alert;
  }
  return e;
}
inline double end_to_end_advantage(const Pipeline& p) { return baseline_energy_per_channel(p) / hybrid_energy_per_channel(p); }

// ch. 72's front-end bound: A_e2e ≥ [1/A_1 + R_1 (e_tx,1 + Σ_{k≥2}(e_{k,base}/A_k + e_tx,k)) / e_base]^{-1}, e_alert as e_tx,K.
inline double front_end_bound(const Pipeline& p) {
  const double eb = baseline_energy_per_channel(p);
  const auto& st = p.stages;
  const std::size_t K = st.size();
  double tail = K > 1 ? st[0].transduction : p.alert;
  for (std::size_t k = 1; k < K; k++) tail += st[k].baseline_energy / st[k].advantage + (k + 1 < K ? st[k].transduction : p.alert);
  return 1.0 / (1.0 / st[0].advantage + st[0].compression * tail / eb);
}
// The cap with no front-end compression: e_base / e_tx,1 (A_e2e is below it whenever R_1 = 1 and the rest costs anything).
inline double uncompressed_ceiling(const Pipeline& p) {
  const double first = p.stages.size() > 1 ? p.stages[0].transduction : p.alert;
  return first > 0 ? baseline_energy_per_channel(p) / first : std::numeric_limits<double>::infinity();
}

// Both sides as wall-plug accounts for d_0 raw channels (PUE 1; a caller multiplies by its own).
struct PipelineAccounts {
  WallPlugAccount hybrid, baseline;
};
inline PipelineAccounts pipeline_accounts(const Pipeline& p, double channels, const std::string& source) {
  validate(p);
  if (!(channels > 0)) throw std::invalid_argument("physical_computing::computer::pipeline_accounts: a positive number of channels");
  PipelineAccounts a{WallPlugAccount(1.0), WallPlugAccount(1.0)};
  a.baseline.add({"baseline ADC", Boundary::conversion, channels * p.adc, Basis::declared, source});
  a.baseline.add({"baseline link", Boundary::memory_io, channels * p.comm, Basis::declared, source});
  double r = 1;
  for (std::size_t k = 0; k < p.stages.size(); k++) {
    const auto& s = p.stages[k];
    const std::string n = "stage " + std::to_string(k + 1);
    a.baseline.add({n + " on the baseline", Boundary::core, channels * s.baseline_energy, Basis::declared, source});
    a.hybrid.add({n, Boundary::core, channels * r * s.baseline_energy / s.advantage, Basis::declared, source});
    r *= s.compression;
    if (k + 1 < p.stages.size()) a.hybrid.add({n + " interface", Boundary::conversion, channels * r * s.transduction, Basis::declared, source});
    else a.hybrid.add({"alert", Boundary::control, channels * r * p.alert, Basis::declared, source});
  }
  return a;
}

// ---- 3. Interfaces ----

// The power-wave reflection coefficient (Kurokawa 1965) of a load Z_L on a source of internal impedance Z_S.
inline std::complex<double> power_wave_reflection(std::complex<double> z_source, std::complex<double> z_load) {
  if (!(z_source.real() > 0) || !(z_load.real() >= 0)) throw std::invalid_argument("physical_computing::computer::power_wave_reflection: Re Z_S > 0, Re Z_L ≥ 0");
  return (z_load - std::conj(z_source)) / (z_load + z_source);
}
// The fraction of the source's available power the load receives: 4 R_S R_L / |Z_S + Z_L|² = 1 − |Γ|².
inline double delivered_fraction(std::complex<double> z_source, std::complex<double> z_load) {
  return 1.0 - std::norm(power_wave_reflection(z_source, z_load));
}
// The voltage-wave form |(Z_L − Z_S)/(Z_L + Z_S)|², as ch. 72 writes its reflection loss.
inline double voltage_wave_reflection(std::complex<double> z_source, std::complex<double> z_load) {
  return std::norm((z_load - z_source) / (z_load + z_source));
}

// The energy a chain of converters draws to deliver `delivered` J: delivered / Π η_i; its loss is booked at the
// conversion boundary of `account` (the delivered energy itself belongs to the stage that uses it).
inline double add_converter_chain(WallPlugAccount& account, double delivered, const std::vector<double>& efficiencies, const std::string& name, Basis basis,
                                  const std::string& source) {
  if (!(delivered >= 0)) throw std::invalid_argument("physical_computing::computer::add_converter_chain: a non-negative delivered energy");
  double drawn = delivered;
  for (double eta : efficiencies) {
    if (!(eta > 0 && eta <= 1)) throw std::invalid_argument("physical_computing::computer::add_converter_chain: efficiencies in (0, 1]");
    drawn /= eta;
  }
  account.add({name, Boundary::conversion, drawn - delivered, basis, source});
  return drawn;
}

// ---- 4. Cascaded precision ----

struct CascadeStage {
  double gain = 1;             // Γ_j = |∂ ln y / ∂ ln z_j|
  double chi = 1;              // χ_j ∈ (0, 1]
  double temperature = 300;    // T_j, K
  double ambient_entropy = 0;  // Σ_j,amb, J/K per decision
  double energy = 0;           // E_j, J per decision, dissipated at T_j
  bool active = true;          // its energy is the caller's to choose (wall-plug); otherwise ambient-driven
};

// 2 k_B Σ_j Γ_j² χ_j / (Σ_j,amb + E_j/T_j): the least relative variance of the output the stages permit.
inline double cascade_variance_floor(const std::vector<CascadeStage>& stages) {
  const double k = physis::units::si::boltzmann;
  double v = 0;
  for (const auto& s : stages) {
    const double sigma = s.ambient_entropy + s.energy / s.temperature;
    if (!(sigma > 0)) return std::numeric_limits<double>::infinity();
    v += 2 * k * s.gain * s.gain * s.chi / sigma;
  }
  return v;
}

struct PrecisionAllocation {
  bool feasible = false;
  double ambient_variance = 0;   // the floor of the ambient-driven stages
  double residual_variance = 0;  // δ_rem² = target − ambient floor
  std::vector<double> energy;    // E_j* for active stages (0 for the others)
  double total = std::numeric_limits<double>::infinity();
};

// The least total wall-plug energy of the active stages meeting δ_e2e² ≤ target, by Cauchy–Schwarz.
inline PrecisionAllocation optimal_allocation(const std::vector<CascadeStage>& stages, double target_variance) {
  const double k = physis::units::si::boltzmann;
  PrecisionAllocation a;
  a.energy.assign(stages.size(), 0.0);
  double root_sum = 0;
  for (const auto& s : stages) {
    if (!(s.gain > 0 && s.chi > 0 && s.chi <= 1 && s.temperature > 0)) throw std::invalid_argument("physical_computing::computer::optimal_allocation: Γ > 0, χ in (0, 1], T > 0");
    if (s.active) root_sum += s.gain * std::sqrt(s.chi * s.temperature);
    else {
      if (!(s.ambient_entropy > 0)) return a;  // an ambient stage with no entropy production allows no precision
      a.ambient_variance += 2 * k * s.gain * s.gain * s.chi / s.ambient_entropy;
    }
  }
  a.residual_variance = target_variance - a.ambient_variance;
  if (!(a.residual_variance > 0)) return a;
  a.feasible = true;
  a.total = 2 * k / a.residual_variance * root_sum * root_sum;
  for (std::size_t j = 0; j < stages.size(); j++)
    if (stages[j].active) a.energy[j] = 2 * k / a.residual_variance * stages[j].gain * std::sqrt(stages[j].chi * stages[j].temperature) * root_sum;
  return a;
}

// The wall-plug energy of dissipating E at T_stage < T_room with the heat lifted to T_room at a fraction of Carnot.
inline double cooled_wall_energy(double energy, double t_stage, double t_room, double fraction_of_carnot) {
  if (t_stage >= t_room) return energy;
  return energy + lift_work(energy, t_stage, t_room, fraction_of_carnot);
}
// The temperature a TUR-limited stage's wall energy goes with when cooled: T_eff = T_j + (T_0 − T_j)/f ≥ T_0.
inline double effective_wall_temperature(double t_stage, double t_room, double fraction_of_carnot) {
  return t_stage >= t_room ? t_stage : t_stage + (t_room - t_stage) / fraction_of_carnot;
}

}  // namespace physical_computing::computer
