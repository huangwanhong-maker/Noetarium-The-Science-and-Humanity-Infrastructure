#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <iostream>

#include "ploke/arithmetic_tensor_probes.hpp"

int main() {
  using namespace ploke::arithmetic_tensor_probes;

  // 1. Exact 2-adic LTE valuation laws for q = 7 and q = 3
  for (std::uint64_t n : {1ULL, 2ULL, 3ULL, 4ULL, 6ULL, 8ULL, 12ULL, 16ULL}) {
    const auto r7 = audit_2adic_lte(7, n);
    assert(r7.lte_matches_exact);
    const auto r3 = audit_2adic_lte(3, n);
    assert(r3.lte_matches_exact);
  }
  const auto r7_8 = audit_2adic_lte(7, 8);
  assert(r7_8.exact_v2_direct == 6);  // v_2(7^8 - 1) = 3 + v_2(8) = 6
  assert(std::abs(r7_8.two_adic_norm_7n_minus_1 - (1.0 / 64.0)) < 1e-15);

  const auto r7_16 = audit_2adic_lte(7, 16);
  assert(r7_16.exact_v2_direct == 7);  // Archimedean explodes while 2-adic shrinks!
  assert(r7_16.archimedean_7_pow_n > r7_8.archimedean_7_pow_n * 1e6);
  assert(r7_16.two_adic_norm_7n_minus_1 == 0.5 * r7_8.two_adic_norm_7n_minus_1);

  // 2. Exhaustive 210/210 four-prime mod-210 CRT bijection
  const auto crt = audit_crt_210_bijection();
  assert(crt.total_residues_tested == 210);
  assert(crt.exact_reconstructions == 210);
  assert(crt.bijection_exact);

  // 3. Finite-field F_p rank-probe defect detection across primes p = 2, 3, 5, 7, 11, 13
  for (int p : {2, 3, 5, 7, 11, 13}) {
    const auto fp = audit_fp_rank_probe(p);
    assert(fp.rank_full == 3);
    assert(fp.rank_corrupted == 2);
    assert(fp.defect_detected);
  }

  std::cout << "[PASS] check_arithmetic_tensor_probes (v2(7^16-1)=" << r7_16.exact_v2_direct
            << ", crt=" << crt.exact_reconstructions << "/210)\n";
  return 0;
}
