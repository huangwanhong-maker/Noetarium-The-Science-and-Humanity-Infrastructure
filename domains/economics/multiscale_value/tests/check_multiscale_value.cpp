#include <calx/verification/check.hpp>
#include <economics/multiscale_value/io_lrg_atf.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace economics::multiscale_value;
  calx::verification::Suite s;

  // 1. Block-symmetric 4-sector economy (2 identical subsectors per macro block):
  //    exact Petrov-Galerkin lumpability => aggregation commutator defect MUST vanish identically!
  const DenseMat exact_lumpable_A = {
      {0.10, 0.20, 0.05, 0.05},
      {0.20, 0.10, 0.05, 0.05},
      {0.05, 0.05, 0.15, 0.15},
      {0.05, 0.05, 0.15, 0.15},
  };
  const auto io_exact = analyze_multiscale_io_lrg(exact_lumpable_A, 2);
  s.require("io_lrg_discovers_2_macro_blocks", io_exact.n_macro_sectors == 2);
  s.check("io_lrg_exact_lumpability_zero_commutator", io_exact.aggregation_commutator_defect, 1e-11);
  s.check("io_lrg_exact_multiplier_conservation", io_exact.spectral_productivity_gap, 1e-11);

  // Asymmetric intra-block coupling breaks exact lumpability -> positive aggregation commutator defect!
  DenseMat asym_A = exact_lumpable_A;
  asym_A[0][2] = 0.22;
  asym_A[1][2] = 0.01;
  const auto io_asym = analyze_multiscale_io_lrg(asym_A, 2);
  s.require("io_lrg_asymmetry_induces_commutator_defect", io_asym.aggregation_commutator_defect > 0.05);

  // 2. Dual-Place Clearing ATF: unimodular clearing (det=1) is universally solvable over all primes,
  //    whereas det=15 is real-solvable yet singular at prime lots p=3 and p=5!
  const auto uni = audit_clearing_atf({{2, 1}, {1, 1}});
  s.require("unimodular_clearing_universal", uni.real_clearing_solvable && uni.universal_prime_lot_solvable);
  const auto lot15 = audit_clearing_atf({{5, 0}, {0, 3}});
  s.require("lot15_real_solvable_but_prime_singular",
            lot15.real_clearing_solvable && !lot15.universal_prime_lot_solvable &&
            lot15.atf.singular_primes.size() == 2 && lot15.atf.singular_primes[0] == 3 &&
            lot15.atf.singular_primes[1] == 5);

  // 3. Generative surplus vs extractive curvature rent threshold.
  const auto gen_ok = evaluate_generative_surplus(exact_lumpable_A, {10.0, 10.0, 10.0, 10.0}, 0.05);
  const auto gen_extr = evaluate_generative_surplus(exact_lumpable_A, {10.0, 10.0, 10.0, 10.0}, 0.60);
  s.require("low_curvature_rent_net_generative", gen_ok.net_generative);
  s.require("high_curvature_rent_extractive", !gen_extr.net_generative);

  return s.done();
}
