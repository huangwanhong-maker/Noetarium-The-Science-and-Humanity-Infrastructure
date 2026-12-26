#include <phainein/algorithmic_kolmogorov_mdl.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace phainein::algorithmic_kolmogorov_mdl;

namespace {
void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::abort();
  }
}
}  // namespace

int main() {
  const std::string s_const(64, '0');
  std::string s_per;
  for (int i = 0; i < 32; ++i) s_per += "01";
  std::string s_rand = "0000010001100101001110101101111100010111001001101000111101100001";

  const auto c0 = compute_lz76(s_const);
  const auto c1 = compute_lz76(s_per);
  const auto c2 = compute_lz76(s_rand);
  require(c0.phrase_count_c == 2, "lz76 const");
  require(c1.phrase_count_c < c2.phrase_count_c, "lz76 per < rand");
  require(c0.normalized_complexity < c1.normalized_complexity, "norm const < per");
  require(c1.normalized_complexity < c2.normalized_complexity, "norm per < rand");

  const auto kt = audit_krichevsky_trofimov(64, 32);
  require(kt.minimax_bound_holds, "kt bound");
  require(std::abs(kt.oracle_entropy_bits - 64.0) < 1e-12, "kt oracle");
  require(kt.universal_regret_bits > 2.5 && kt.universal_regret_bits < 4.0, "kt regret");

  const auto mdl = audit_mdl_polynomial_selection(0.08, 4);
  require(mdl.recovers_true_order, "mdl recovers");
  require(mdl.selected_degree == 2, "mdl deg 2");
  require(mdl.mdl_by_degree[2] < mdl.mdl_by_degree[1], "mdl 2 < 1");
  require(mdl.mdl_by_degree[2] < mdl.mdl_by_degree[3], "mdl 2 < 3");
  require(mdl.mdl_by_degree[2] < mdl.mdl_by_degree[4], "mdl 2 < 4");

  return 0;
}
