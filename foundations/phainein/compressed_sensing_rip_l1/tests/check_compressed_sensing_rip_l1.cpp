#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <phainein/compressed_sensing_rip_l1.hpp>

int main() {
  using namespace phainein::compressed_sensing_rip_l1;
  // Exact Mercedes-Benz ETF at c=0.5, s=6:
  //   mu = 0.5 == Welch bound, tight_frame_err = 0, x_l1 = (6,0,0) (err=0), x_l2 = (4,-2,-2) (err = sqrt(12) = 2*sqrt(3))
  const auto r = analyze_compressed_sensing({});
  assert(r.certified);
  assert(std::abs(r.mutual_coherence_mu - 0.5) < 1e-12);
  assert(std::abs(r.welch_lower_bound - 0.5) < 1e-12);
  assert(r.tight_frame_err < 1e-12);
  assert(r.l1_recovery_err < 1e-12);
  assert(std::abs(r.x_l2_pinv[0] - 4.0) < 1e-12);
  assert(std::abs(r.x_l2_pinv[1] - (-2.0)) < 1e-12);
  assert(std::abs(r.x_l2_pinv[2] - (-2.0)) < 1e-12);
  assert(std::abs(r.l2_recovery_err - std::sqrt(12.0)) < 1e-12);
  assert(std::abs(r.l1_vertex_margin - 6.0) < 1e-12);
  assert(r.nsp_certified && r.welch_bound_holds);

  // Deformed frame c=0.8: mu=0.8 > Welch 0.5, NSP still holds (0.8 < 1), l1 still exact, l2 leaks worse!
  const auto d = analyze_compressed_sensing({0.8, 6.0});
  assert(d.certified);
  assert(d.mutual_coherence_mu > 0.79);
  assert(d.l1_recovery_err < 1e-12);
  assert(d.l2_recovery_err > r.l2_recovery_err);
  return 0;
}
