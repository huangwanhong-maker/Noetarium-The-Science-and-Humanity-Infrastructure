#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ploke::eisenberg_noe_lattice {

// Eisenberg-Noe (2001) & 2025-2026 Complete-Lattice Financial Clearing Networks:
// 4-bank directed interbank ring (0->1->2->3->0) with nominal liabilities p_bar = (10, 10, 10, 10),
// relative liability matrix Pi_{i, (i+1)%4} = 1/2 (50% interbank cycle, 50% external creditor sink -> strictly contractive!),
// and external cash endowments e = (e0, 5, 5, 5) where Bank 0 suffers a liquidity shock (canonical e0 = 1.0 < 5.0!).
// Clearing operator Phi(p)_i = min(p_bar_i, e_i + sum_j Pi_{ji} p_j) is monotone on complete lattice [0, p_bar].
// Exact closed-form fixed point on the 50%-leakage ring when Bank 0 defaults (p_0 < 10) and Banks 1,2,3 also cascade:
//   p_1 = e_1 + 0.5*p_0, p_2 = e_2 + 0.5*p_1, p_3 = e_3 + 0.5*p_2, p_0 = e_0 + 0.5*p_3
//   => (1 - 1/16) p_0 = e_0 + 0.5*e_3 + 0.25*e_2 + 0.125*e_1!
// At e = (1, 5, 5, 5): (15/16)*p_0 = 1 + 4.375 = 5.375 = 43/8 => p_0 = 86/15 = 5.7333...
//   p_1 = 5 + 43/15 = 118/15 = 7.8667, p_2 = 5 + 59/15 = 134/15 = 8.9333, p_3 = 5 + 67/15 = 142/15 = 9.4667!
// ALL 4 banks default from a single Bank-0 shock (43/8 shortfall cascades into 4-bank total shortfall 120/15 = 8.0 = 2x initial)!
struct EisenbergNoeAudit {
  double bank0_cash_e0 = 1.0;
  double interbank_share = 0.50;

  std::array<double, 4> clearing_p{};
  int defaulting_banks = 0;
  double total_shortfall = 0.0;         // sum(10 - p_i) = 8.0 at e0 = 1.0 (exact 2x initial bank0 deficit 4.0!)
  double contagion_multiplier = 0.0;    // total_shortfall / max(1e-9, initial_deficit) = 2.0 exact!
  double tarski_fixed_point_err = 0.0;  // ||Phi(p*) - p*||_inf == 0
  double tarski_greatest_least_gap = 0.0; // Uniqueness: greatest FP == least FP (0.0)
  bool tarski_unique_clearing = false;

  std::vector<double> e0_sweep;
  std::vector<double> shortfall_sweep;
  std::vector<double> bank0_pay_sweep;
};

inline std::array<double, 4> solve_tarski_clearing(double e0, double share, bool start_top) noexcept {
  const std::array<double, 4> e{e0, 5.0, 5.0, 5.0};
  std::array<double, 4> p = start_top ? std::array<double, 4>{10.0, 10.0, 10.0, 10.0}
                                      : std::array<double, 4>{0.0, 0.0, 0.0, 0.0};
  for (int iter = 0; iter < 120; ++iter) {
    std::array<double, 4> next{};
    for (int i = 0; i < 4; ++i) {
      const int prev = (i + 3) % 4;
      next[static_cast<std::size_t>(i)] = std::min(10.0, e[static_cast<std::size_t>(i)] + share * p[static_cast<std::size_t>(prev)]);
    }
    p = next;
  }
  return p;
}

inline EisenbergNoeAudit audit_eisenberg_noe(double bank0_cash_e0 = 1.0, double interbank_share = 0.50) {
  EisenbergNoeAudit rep{};
  rep.bank0_cash_e0 = std::clamp(bank0_cash_e0, 0.0, 8.0);
  rep.interbank_share = std::clamp(interbank_share, 0.10, 0.85);

  const auto p_top = solve_tarski_clearing(rep.bank0_cash_e0, rep.interbank_share, true);
  const auto p_bot = solve_tarski_clearing(rep.bank0_cash_e0, rep.interbank_share, false);
  rep.clearing_p = p_top;

  double gl_gap = 0.0;
  double fp_err = 0.0;
  double sf = 0.0;
  int def_cnt = 0;
  const std::array<double, 4> e{rep.bank0_cash_e0, 5.0, 5.0, 5.0};
  for (int i = 0; i < 4; ++i) {
    const std::size_t idx = static_cast<std::size_t>(i);
    const std::size_t prev = static_cast<std::size_t>((i + 3) % 4);
    gl_gap = std::max(gl_gap, std::abs(p_top[idx] - p_bot[idx]));
    const double phi_i = std::min(10.0, e[idx] + rep.interbank_share * p_top[prev]);
    fp_err = std::max(fp_err, std::abs(phi_i - p_top[idx]));
    sf += (10.0 - p_top[idx]);
    if (p_top[idx] < 10.0 - 1e-9) ++def_cnt;
  }
  rep.defaulting_banks = def_cnt;
  rep.total_shortfall = sf;
  const double init_def = std::max(0.0, 10.0 - (rep.bank0_cash_e0 + rep.interbank_share * 10.0));
  rep.contagion_multiplier = (init_def > 1e-9) ? (sf / init_def) : 1.0;
  rep.tarski_fixed_point_err = fp_err;
  rep.tarski_greatest_least_gap = gl_gap;
  rep.tarski_unique_clearing = (fp_err < 1e-12 && gl_gap < 1e-12);

  for (int k = 0; k <= 8; ++k) {
    const double ek = 0.75 * static_cast<double>(k);  // 0.0 .. 6.0
    const auto pk = solve_tarski_clearing(ek, rep.interbank_share, true);
    rep.e0_sweep.push_back(ek);
    rep.bank0_pay_sweep.push_back(pk[0]);
    rep.shortfall_sweep.push_back((10.0 - pk[0]) + (10.0 - pk[1]) + (10.0 - pk[2]) + (10.0 - pk[3]));
  }
  return rep;
}

}  // namespace ploke::eisenberg_noe_lattice
