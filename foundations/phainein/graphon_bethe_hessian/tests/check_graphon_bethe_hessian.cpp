#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/graphon_bethe_hessian.hpp"

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  using namespace phainein::graphon_bethe_hessian;

  // 1. Supercritical regular 2-block graph: m=8 (n=16), d_in=6, d_out=1 => d=7, mu=5 > 2*sqrt(6)=4.899
  const auto sup = analyze_regular_sbm_bethe(8, 6, 1);
  require(sup.above_ks_regular, "supercritical above KS");
  require(sup.ks_snr_regular > 1.0, "KS SNR > 1");
  require(sup.h_eig1_community < 0.0, "community eigenvalue strictly negative");
  require(sup.h_eig1_formula_err < 1e-12, "exact Ihara-Bass Bethe formula");
  require(sup.negative_eigenvalue_count == 2, "exactly 2 negative eigenvalues");
  require(sup.recovery_accuracy > 0.999, "100% exact community recovery");

  // 2. Subcritical regular 2-block graph: m=8 (n=16), d_in=4, d_out=3 => d=7, mu=1 < 2*sqrt(6)=4.899
  const auto sub = analyze_regular_sbm_bethe(8, 4, 3);
  require(!sub.above_ks_regular, "subcritical below KS");
  require(sub.ks_snr_regular < 1.0, "KS SNR < 1");
  require(sub.h_eig1_community > 0.0, "community mode lies in positive bulk");
  require(sub.h_eig1_formula_err < 1e-12, "exact formula below threshold");
  require(sub.negative_eigenvalue_count == 1, "only trivial consensus negative eig");

  // 3. Degree-heterogeneous hub robustness comparison
  const auto hub = compare_bethe_vs_adjacency_hub();
  require(hub.bethe_recovers_perfectly, "bethe recovers heterogeneous hub graph cleanly");
  require(hub.bethe_recovery_accuracy >= hub.adjacency_recovery_accuracy - 1e-12, "bethe >= adj");

  std::cout << "check_graphon_bethe_hessian passed: sup_eig1=" << sup.h_eig1_community
            << " sub_eig1=" << sub.h_eig1_community
            << " hub_bethe=" << hub.bethe_recovery_accuracy
            << " hub_adj=" << hub.adjacency_recovery_accuracy << "\n";
  return 0;
}
