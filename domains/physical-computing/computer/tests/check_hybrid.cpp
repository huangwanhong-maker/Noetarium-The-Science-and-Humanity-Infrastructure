// Checks of the hybrids of substrates (hybrid.hpp).
//
// 1. Portfolio on EC14's table (ch. 70, Huang 2026), equal shares, no overhead: the ten champions give
//    R_port = 90.526, the eleven classical workloads 82.983, the minimal cover {S04, S08, S09} 21.01, as ch. 70
//    prints (held to the printed rounding).
// 2. ch. 70's reconciliation with π_0 = 0.12 and its twelve shares: Σ π/R = 0.01491 and R_port = 7.41, 4,800 TWh
//    becoming 647.6 TWh; with the 0.5 % overhead ch. 70 invokes on every offloaded workload, 668.7 TWh (computed by
//    hand: 4,800 · (0.13491 + 0.88 · 0.005)).
// 3. The Amdahl ceiling and the optimal router, on 300 random portfolios: no routing among 2,000 random ones per
//    portfolio (vertices and mixtures) costs less than best_routing(); with every ratio ×10¹² R_port reaches 1/π_0
//    to 10⁻⁸ (the gap is at most Σ π_m / (10¹² R π_0)).
// 4. The split within a time budget against calx's simplex method on 400 random instances (equal optima, at most
//    two substrates used, the budget met).
// 5. Pipelines: A_e2e equals the ratio of the wall-plug accounts built term by term (wallplug.hpp's advantage()) on
//    300 random pipelines; ch. 72's front-end bound never exceeds the exact ratio; with R_1 = 1 the ratio stays below
//    e_base / e_tx,1 even with every later advantage at 10¹².
// 6. BP1's audit (ch. 72's example): with each language cost read as ch. 72's arithmetic reads it (mJ per bit),
//    E_cloud = 425.9368 μJ and E_hyb = 1.4573 μJ, 292.28×; at the stated J per bit the same terms give
//    E_cloud = 92,493.78 μJ, E_hyb = 257.457 μJ, 359.3× (outside ch. 72's band of 125–340×), the naive hybrid 1.001×,
//    and the ratio is within 1 % of 180/0.5 = 360, the ratio of two declared language costs (hand sums).
// 7. Interfaces: 1 − |Γ_pw|² equals the delivered fraction computed from the circuit (P_L = |V|² R_L / |Z_S + Z_L|²
//    over P_av = |V|² / (4 R_S)) on 2,000 random complex impedances; at the conjugate match 50 ± 30i Ω it is 1 while
//    the voltage-wave form gives 0.36; for real impedances the two agree.
// 8. A converter chain draws delivered / Π η, held to applying the converters one by one; its loss lands at the
//    conversion boundary.
// 9. Cascaded precision: one stage with Γ = χ = 1 needs exactly physis's 2 k_B T / δ² (precision_cost_bound); the
//    Cauchy–Schwarz allocation of three stages is the minimum found by golden-section search over the split of the
//    budget (relative 10⁻⁷), and random feasible perturbations never lower it; equal energies cost
//    N Σ a / (Σ √a)² times as much.
// 10. Removing stage 1 from the active sum divides E_min by (1 + Γ_1 √(χ_1 T_1)/S)², not by ch. 72's (Γ_1/S)²; ch. 72's
//    BP3 quadrature √((6.86·10⁻⁴)² + (5.35·10⁻⁴)²) = 8.70·10⁻⁴ and δ_rem = 7.28·10⁻⁴ reproduced.
// 11. Cooling: a TUR-limited stage at 4 K lifted to 300 K costs at the wall exactly the room-temperature figure at
//    Carnot and T_eff/T_0 times it at a fraction f (T_eff = T_j + (T_0 − T_j)/f), never less, on 500 random cases.

#include <physical_computing/computer/hybrid.hpp>

#include <calx/optimisation/linear_programming.hpp>
#include <calx/optimisation/minimise.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <string>
#include <vector>

using namespace physical_computing;
using computer::Basis;
using computer::Boundary;

namespace {

// EC14's declared ratios (Huang 2026, ch. 70, suite EC14), as in check_atlas.cpp.
const std::vector<std::vector<double>> ec14{
    {0.002, 0.001, 0.05, 42.0, 12.0, 0.01, 0.001, 18.0, 480.0, 0.0001, 0.001, 0.001},
    {0.0001, 0.0001, 0.10, 0.5, 0.2, 0.01, 0.0001, 12000.0, 85.0, 0.0001, 0.05, 0.0001},
    {0.01, 0.002, 0.02, 185.0, 65.0, 0.02, 0.0001, 45.0, 120.0, 0.0001, 0.01, 0.0001},
    {18.0, 9.5, 0.01, 310.0, 95.0, 0.01, 0.0001, 15.0, 10.0, 0.0001, 0.05, 0.0001},
    {0.0001, 0.0001, 0.05, 28.0, 8.0, 0.01, 0.0001, 8500.0, 40.0, 0.0001, 0.02, 0.0001},
    {1.8, 0.65, 76.0, 4.2, 0.8, 1.5, 0.05, 2.0, 15.0, 8.5, 2.4, 0.9},
    {0.45, 24.0, 6.5, 11.0, 18.0, 22.0, 0.15, 14.0, 9.0, 14.0, 6.0, 4.5},
    {0.85, 12.0, 18.0, 26.0, 14.0, 16.0, 0.20, 25.0, 35.0, 11.0, 9.5, 28.0},
    {0.0001, 0.0005, 0.0001, 0.0001, 0.0001, 0.0001, 1.0e6, 0.0001, 0.0001, 0.0001, 0.0001, 0.0001},
    {0.0001, 0.0001, 0.001, 14.0, 19.0, 0.001, 0.0001, 12.0, 4200.0, 0.0001, 0.005, 0.0001},
    {0.0001, 0.0001, 0.001, 22.0, 680.0, 0.001, 0.0001, 350.0, 2900.0, 0.0001, 0.02, 0.0001},
    {0.001, 0.001, 0.001, 0.5, 4.0, 0.01, 0.0001, 5.0, 1.0, 190.0, 145.0, 0.0001},
    {0.0001, 0.0001, 0.001, 2.5, 3.0, 0.5, 0.001, 1.0, 0.5, 0.0001, 0.1, 360.0},
    {0.01, 0.005, 0.01, 88.0, 52.0, 450.0, 0.0001, 220.0, 5.0, 0.01, 0.2, 0.05},
};

}  // namespace

int main() {
  calx::verification::Suite s;
  calx::random::Stream rng(20261210, 72, 1, 0);

  // 1. Portfolios on EC14.
  computer::Portfolio eq{0.0, std::vector<double>(12, 1.0 / 12), ec14, {}};
  const double r_opt = computer::portfolio_ratio(eq, computer::best_routing(eq));
  computer::Portfolio cl{0.0, std::vector<double>(12, 1.0 / 11), ec14, {}};
  cl.shares[6] = 0;  // W7 left out: eleven classical workloads at 1/11 each
  const double r_cl = computer::portfolio_ratio(cl, computer::best_routing(cl));
  const double r_min3 = computer::portfolio_ratio(eq, computer::routing_within(eq, {3, 7, 8}));
  s.check("portfolio: ten champions at π = 1/12 give 90.526 (ch. 70)", r_opt - 90.526, 5e-4);
  s.check("portfolio: eleven classical workloads give 82.983 (ch. 70)", r_cl - 82.983, 5e-4);
  s.check("portfolio: the minimal cover {S04, S08, S09} gives 21.01 (ch. 70)", r_min3 - 21.01, 5e-3);

  // 2. ch. 70's reconciliation.
  computer::Portfolio iea{0.12, {0.14, 0.12, 0.08, 0.04, 0.03, 0.10, 0.02, 0.12, 0.04, 0.02, 0.02, 0.15}, ec14, {}};
  const double f_iea = computer::energy_fraction(iea, computer::best_routing(iea));
  computer::Portfolio iea_tax = iea;
  iea_tax.overhead.assign(14, std::vector<double>(12, 0.005));
  const double f_tax = computer::energy_fraction(iea_tax, computer::best_routing(iea_tax));
  s.check("reconciliation: Σ π/R = 0.01491, so 7.41× and 4,800 TWh → 647.6 TWh (ch. 70)",
          std::max({std::fabs(f_iea - 0.12 - 0.01491) / 0.01491, std::fabs(1 / f_iea - 7.41) / 7.41, std::fabs(4800 * f_iea - 647.6) / 647.6}), 5e-4);
  s.check("reconciliation: with 0.5 % overhead on every offloaded workload, 668.7 TWh", 4800 * f_tax - 4800 * (0.13491 + 0.88 * 0.005), 0.05, "TWh");

  // 3. Ceiling and router.
  int router_errors = 0;
  double ceiling_gap = 0;
  for (int t = 0; t < 300; t++) {
    const std::size_t K = 1 + static_cast<std::size_t>(rng.uniform(0, 5)), M = 1 + static_cast<std::size_t>(rng.uniform(0, 6));
    computer::Portfolio p;
    p.residual_share = rng.uniform(0.01, 0.5);
    double rest = 1 - p.residual_share, wsum = 0;
    std::vector<double> w(M);
    for (auto& x : w) wsum += (x = rng.uniform(0.1, 1));
    for (auto x : w) p.shares.push_back(rest * x / wsum);
    p.ratio.assign(K, std::vector<double>(M));
    p.overhead.assign(K, std::vector<double>(M));
    for (auto& row : p.ratio)
      for (auto& r : row) r = std::pow(10.0, rng.uniform(-2, 3));
    for (auto& row : p.overhead)
      for (auto& e : row) e = rng.uniform(0, 0.3);
    const double best = computer::energy_fraction(p, computer::best_routing(p));
    for (int trial = 0; trial < 2000; trial++) {
      computer::Routing a(K + 1, std::vector<double>(M, 0.0));
      for (std::size_t m = 0; m < M; m++) {
        if (trial % 2 == 0) a[static_cast<std::size_t>(rng.uniform(0, static_cast<double>(K + 1) - 1e-9))][m] = 1.0;
        else {
          double tot = 0;
          for (std::size_t k = 0; k <= K; k++) tot += (a[k][m] = rng.exponential());
          for (std::size_t k = 0; k <= K; k++) a[k][m] /= tot;
        }
      }
      router_errors += computer::energy_fraction(p, a) < best - 1e-12;
    }
    computer::Portfolio big = p;
    big.overhead.clear();
    for (auto& row : big.ratio)
      for (auto& r : row) r *= 1e12;
    ceiling_gap = std::max(ceiling_gap, std::fabs(computer::portfolio_ratio(big, computer::best_routing(big)) / computer::amdahl_ceiling(p.residual_share) - 1));
  }
  s.require("router: no random routing beats best_routing() (300 portfolios × 2,000 routings)", router_errors == 0, std::to_string(router_errors) + " errors");
  // R ≥ 10⁻² and π_0 ≥ 0.01, so the gap is at most Σ π_m / (10¹² R π_0) ≤ 10⁻⁸.
  s.check("Amdahl ceiling: with every ratio ×10¹², R_port / (1/π_0) − 1", ceiling_gap, 1e-8);

  // 4. Split within a time budget against the simplex method.
  int split_errors = 0;
  for (int t = 0; t < 400; t++) {
    const std::size_t n = 2 + static_cast<std::size_t>(rng.uniform(0, 5));
    std::vector<double> c(n), tau(n);
    for (std::size_t i = 0; i < n; i++) { c[i] = rng.uniform(0.1, 10); tau[i] = rng.uniform(0.1, 10); }
    const double budget = rng.uniform(0.05, 8);
    const auto sp = computer::split_within_latency(c, tau, budget);
    calx::optimisation::LinearProgram lp;
    lp.c = c;
    lp.a_ub = calx::linalg::Rectangular(1, n);
    for (std::size_t i = 0; i < n; i++) lp.a_ub(0, i) = tau[i];
    lp.b_ub = {budget};
    lp.a_eq = calx::linalg::Rectangular(1, n);
    for (std::size_t i = 0; i < n; i++) lp.a_eq(0, i) = 1;
    lp.b_eq = {1};
    const auto res = calx::optimisation::simplex(lp);
    const bool lp_ok = res.status == calx::optimisation::LpStatus::optimal;
    if (lp_ok != sp.feasible) { split_errors++; continue; }
    if (!lp_ok) continue;
    int used = 0;
    for (double a : sp.fraction) used += a > 1e-12;
    split_errors += std::fabs(sp.energy - res.value) > 1e-9 * (1 + res.value) || used > 2 || sp.time > budget + 1e-12;
  }
  s.require("split within latency: equals the simplex optimum on 400 instances, ≤ 2 substrates, budget met", split_errors == 0, std::to_string(split_errors) + " errors");

  // 5. Pipelines.
  int acct_errors = 0, bound_errors = 0, ceiling_errors = 0;
  for (int t = 0; t < 300; t++) {
    computer::Pipeline p;
    p.adc = rng.uniform(0, 5);
    p.comm = rng.uniform(0, 20);
    p.alert = rng.uniform(0, 2);
    const std::size_t K = 1 + static_cast<std::size_t>(rng.uniform(0, 4));
    for (std::size_t k = 0; k < K; k++)
      p.stages.push_back({std::pow(10.0, rng.uniform(-4, 0)), rng.uniform(0.1, 10), std::pow(10.0, rng.uniform(-1, 3)), rng.uniform(0, 3)});
    const auto acc = computer::pipeline_accounts(p, 1.0e6, "random");
    const double by_accounts = computer::advantage(acc.hybrid, acc.baseline, 0, 1).ratio;
    const double exact = computer::end_to_end_advantage(p);
    acct_errors += std::fabs(by_accounts / exact - 1) > 1e-12;
    bound_errors += computer::front_end_bound(p) > exact * (1 + 1e-12);
    computer::Pipeline raw = p;
    raw.stages[0].compression = 1;
    if (raw.stages.size() == 1) raw.alert = std::max(raw.alert, 0.1);
    else raw.stages[0].transduction = std::max(raw.stages[0].transduction, 0.1);
    for (std::size_t k = 1; k < raw.stages.size(); k++) raw.stages[k].advantage = 1e12;
    ceiling_errors += !(computer::end_to_end_advantage(raw) < computer::uncompressed_ceiling(raw));
  }
  s.require("pipelines: A_e2e equals the ratio of the two wall-plug accounts (300 random pipelines)", acct_errors == 0, std::to_string(acct_errors) + " errors");
  s.require("pipelines: ch. 72's front-end bound never exceeds A_e2e; with R_1 = 1, A_e2e < e_base / e_tx,1 at later A = 10¹²",
            bound_errors == 0 && ceiling_errors == 0, std::to_string(bound_errors) + " / " + std::to_string(ceiling_errors) + " errors");

  // 6. BP1's audit, every figure as ch. 72's example declares it (μJ per tile; language costs in J per bit).
  const double llm_j_per_bit = 180.0, sym_j_per_bit = 0.0005, human_j_per_bit = 0.5, bits = 256, p_ev = 0.02, tiles = 1e4;
  auto per_tile_uj = [&](double j_per_bit) { return p_ev * bits * j_per_bit / tiles * 1e6; };  // μJ per tile
  auto bp1 = [&](double unit_scale, double& cloud, double& hyb, double& naive) {
    computer::WallPlugAccount base(1.0), hybrid(1.0), raw(1.0);
    base.add({"focal-plane ADC", Boundary::conversion, 3.2768, Basis::declared, "ch. 72, EC5"});
    base.add({"cloud CNN", Boundary::core, 90.5, Basis::declared, "ch. 72, EC5"});
    base.add({"Ka-band downlink", Boundary::memory_io, 240.0, Basis::declared, "ch. 72"});
    base.add({"cloud LLM advisory", Boundary::core, per_tile_uj(llm_j_per_bit) * unit_scale, Basis::declared, "ch. 72: 180 J/bit"});
    hybrid.add({"passive optical pre-ADC", Boundary::core, 1.2002, Basis::declared, "ch. 72, EC5"});
    hybrid.add({"ionic verification", Boundary::core, 0.000036, Basis::declared, "ch. 72"});
    hybrid.add({"UHF alert downlink", Boundary::memory_io, 0.0008, Basis::declared, "ch. 72"});
    hybrid.add({"symbolic alert (S13)", Boundary::core, per_tile_uj(sym_j_per_bit) * unit_scale, Basis::declared, "ch. 72: 0.0005 J/bit"});
    hybrid.add({"human verification", Boundary::control, per_tile_uj(human_j_per_bit) * unit_scale, Basis::declared, "ch. 72: 0.5 J/bit"});
    raw.add({"focal-plane ADC", Boundary::conversion, 3.2768, Basis::declared, ""});
    raw.add({"ionic CNN", Boundary::core, 90.5 / 138.89, Basis::declared, "ch. 72"});
    raw.add({"Ka-band downlink", Boundary::memory_io, 240.0, Basis::declared, ""});
    raw.add({"cloud LLM advisory", Boundary::core, per_tile_uj(llm_j_per_bit) * unit_scale, Basis::declared, ""});
    cloud = base.total();
    hyb = hybrid.total();
    naive = cloud / raw.total();
    return computer::advantage(hybrid, base, 0, 1).ratio;
  };
  double c_as, h_as, n_as, c_si, h_si, n_si;
  const double a_as = bp1(1e-3, c_as, h_as, n_as), a_si = bp1(1.0, c_si, h_si, n_si);
  s.check("BP1 as ch. 72 computes it (language costs read as mJ/bit): 425.9368/1.4573 = 292.28×",
          std::max({std::fabs(c_as - 425.9368), std::fabs(h_as - 1.4573) * 100, std::fabs(a_as - 292.28) / 100}), 1e-3);
  s.check("BP1 at the stated J/bit: E_cloud 92,493.78 μJ, E_hyb 257.457 μJ, 359.3× (outside 125–340×)",
          std::max({std::fabs(c_si - 92493.7768) / 92493.7768, std::fabs(h_si - 257.457036) / 257.457, std::fabs(a_si - 359.26) / 359.26}), 1e-4);
  s.require("BP1 at J/bit: the naive hybrid gains 1.001×, and the ratio is within 1 % of 180/0.5 = 360",
            std::fabs(n_si - 1.001) < 0.0005 && std::fabs(a_si / 360.0 - 1) < 0.01 && a_si > 340);

  // 7. Interfaces.
  double circuit_gap = 0, real_gap = 0;
  for (int t = 0; t < 2000; t++) {
    const std::complex<double> zs(rng.uniform(1, 200), rng.uniform(-200, 200)), zl(rng.uniform(0, 200), rng.uniform(-200, 200));
    const std::complex<double> v(1.0, 0.0);
    const double p_load = std::norm(v) * zl.real() / std::norm(zs + zl);
    const double p_available = std::norm(v) / (4 * zs.real());
    circuit_gap = std::max(circuit_gap, std::fabs(computer::delivered_fraction(zs, zl) - p_load / p_available));
    const std::complex<double> rs(zs.real(), 0), rl(zl.real(), 0);
    real_gap = std::max(real_gap, std::fabs(std::norm(computer::power_wave_reflection(rs, rl)) - computer::voltage_wave_reflection(rs, rl)));
  }
  const std::complex<double> zs(50, 30), zl(50, -30);
  s.check("interfaces: 1 − |Γ_pw|² equals the circuit's P_L/P_av (2,000 random impedances)", circuit_gap, 1e-12);
  s.require("interfaces: at the conjugate match 50 ± 30i Ω all power is delivered, the voltage-wave form says 0.36; real impedances agree",
            std::fabs(computer::delivered_fraction(zs, zl) - 1) < 1e-15 && std::fabs(computer::voltage_wave_reflection(zs, zl) - 0.36) < 1e-15 && real_gap < 1e-15);

  // 8. A converter chain.
  computer::WallPlugAccount chain(1.0);
  const std::vector<double> etas{0.95, 0.9, 0.85};
  const double drawn = computer::add_converter_chain(chain, 10.0, etas, "DC-DC, ADC driver, link", Basis::declared, "efficiencies invented for the check");
  double one_by_one = 10.0;
  for (auto it = etas.rbegin(); it != etas.rend(); ++it) one_by_one /= *it;
  s.check("converter chain: drawn = delivered / Π η, its loss at conversion", std::max(std::fabs(drawn - one_by_one), std::fabs(chain.at(Boundary::conversion) - (one_by_one - 10.0))), 1e-12, "J");

  // 9. Cascaded precision.
  const double kB = physis::units::si::boltzmann;
  const auto single = computer::optimal_allocation({{1.0, 1.0, 300.0, 0.0, 0.0, true}}, 1e-6);
  s.check("cascade: one stage needs physis's 2 k_B T / δ² exactly", single.total / physis::statistical_mechanics::precision_cost_bound(300.0, 1e-3) - 1, 1e-14);
  const std::vector<computer::CascadeStage> three{{1.0, 0.8, 300.0, 0, 0, true}, {0.3, 1.0, 320.0, 0, 0, true}, {0.05, 0.5, 290.0, 0, 0, true}};
  const double budget = 1e-6;
  const auto opt = computer::optimal_allocation(three, budget);
  std::vector<double> a(3);
  for (int j = 0; j < 3; j++) a[j] = 2 * kB * three[j].gain * three[j].gain * three[j].chi * three[j].temperature;
  // the energy for variance shares (v1, v2, budget − v1 − v2): Σ a_j / v_j; minimised over v1 for each v2, then over v2
  auto inner = [&](double v2) {
    const auto m = calx::optimisation::brent_minimise([&](double v1) { return a[0] / v1 + a[1] / v2 + a[2] / (budget - v1 - v2); }, 1e-12, budget - v2 - 1e-12, 1e-14);
    return m.f;
  };
  const auto outer = calx::optimisation::brent_minimise(inner, 1e-12, budget - 2e-12, 1e-14);
  int perturb_errors = 0;
  for (int t = 0; t < 2000; t++) {
    std::vector<double> v(3);
    double tot = 0;
    for (int j = 0; j < 3; j++) tot += (v[j] = a[j] / opt.energy[j] * std::exp(rng.uniform(-0.3, 0.3)));
    double e = 0;
    for (int j = 0; j < 3; j++) e += a[j] / (v[j] * budget / tot);  // rescaled to saturate the budget
    perturb_errors += e < opt.total * (1 - 1e-12);
  }
  double root = 0, sum_a = 0;
  for (double x : a) { root += std::sqrt(x); sum_a += x; }
  const double e_equal = 3 * sum_a / budget;
  s.check("cascade: Cauchy–Schwarz allocation = golden-section minimum over the budget's split (relative)", outer.f / opt.total - 1, 1e-7);
  s.require("cascade: 2,000 feasible perturbations never lower it; equal energies cost N Σ a / (Σ √a)² times as much",
            perturb_errors == 0 && std::fabs(e_equal / opt.total - 3 * sum_a / (root * root)) < 1e-12 && e_equal >= opt.total);

  // 10. Removing stage 1, and ch. 72's BP3 arithmetic.
  std::vector<computer::CascadeStage> ambient_front = three;
  ambient_front[0].active = false;
  ambient_front[0].ambient_entropy = 1e10;  // J/K per decision: effectively no floor
  const auto without = computer::optimal_allocation(ambient_front, budget);
  const double S = std::sqrt(a[1]) + std::sqrt(a[2]), g1 = std::sqrt(a[0]);
  const double factor = opt.total / without.total;
  s.check("cascade: an ambient front end divides E_min by (1 + Γ_1√(χ_1T_1)/S)², not (Γ_1/S)²",
          factor / std::pow(1 + g1 / S, 2) * (budget / without.residual_variance) - 1, 1e-12);
  s.require("cascade: ch. 72's factor (Γ_1/S)² differs from the true one here", std::fabs(std::pow(g1 / S, 2) / factor - 1) > 0.1);
  const double d1 = 6.86e-4, d2 = 0.05 * 0.010709;
  s.check("cascade: ch. 72's BP3 numbers: Γ_2·TVD = 5.35e-4, quadrature 8.70e-4, δ_rem 7.28e-4",
          std::max({std::fabs(d2 - 5.35e-4), std::fabs(std::sqrt(d1 * d1 + d2 * d2) - 8.70e-4), std::fabs(std::sqrt(1e-6 - d1 * d1) - 7.28e-4)}), 5e-7);

  // 11. Cooling a TUR-limited stage.
  int cool_errors = 0;
  double carnot_gap = 0;
  for (int t = 0; t < 500; t++) {
    const double t0 = rng.uniform(250, 330), tj = rng.uniform(0.01, t0 - 1), f = rng.uniform(0.001, 1), delta = std::pow(10.0, rng.uniform(-6, -1));
    const double e_cold = physis::statistical_mechanics::precision_cost_bound(tj, delta), e_room = physis::statistical_mechanics::precision_cost_bound(t0, delta);
    const double wall = computer::cooled_wall_energy(e_cold, tj, t0, f);
    cool_errors += std::fabs(wall / e_room - computer::effective_wall_temperature(tj, t0, f) / t0) > 1e-12 || wall < e_room * (1 - 1e-12);
    carnot_gap = std::max(carnot_gap, std::fabs(computer::cooled_wall_energy(e_cold, tj, t0, 1.0) / e_room - 1));
  }
  s.check("cooling: at Carnot a cooled TUR-limited stage costs at the wall exactly its room-temperature figure", carnot_gap, 1e-12);
  s.require("cooling: below Carnot it costs T_eff/T_0 times as much, never less (500 random cases)", cool_errors == 0, std::to_string(cool_errors) + " errors");

  return s.done();
}
