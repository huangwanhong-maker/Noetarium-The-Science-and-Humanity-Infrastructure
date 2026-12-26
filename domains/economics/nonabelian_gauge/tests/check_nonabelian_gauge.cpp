#include <calx/verification/check.hpp>
#include <economics/nonabelian_gauge/value_gauge.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace economics::nonabelian_gauge;
  calx::verification::Suite s;

  // 1. Exact k = 1 reduction to Abelian economics::transfer loop deficit.
  MultiCommodityNetwork ab1;
  ab1.positions = {"Tokyo", "Osaka", "Kyoto"};
  ab1.n_commodities = 1;
  ab1.legs = {
      {0, 1, {{1.05}}, 10.0, 1.0},
      {1, 2, {{1.10}}, 10.0, 1.0},
      {2, 0, {{0.95}}, 10.0, 1.0},
  };
  ab1.faces = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};
  const auto arb1 = audit_arbitrage(ab1);
  const auto ab_net = ab1.abelianized();
  const double expected_def = economics::deficit(ab_net, {{0, +1}, {1, +1}, {2, +1}});
  s.check("k1_matches_abelian_deficit",
          std::fabs(arb1.plaquettes[0].abelian_log_deficit - expected_def), 1e-12);
  s.check("k1_gauge_invariance", arb1.gauge_invariance_error, 1e-12);

  // 2. Non-Abelian SL(2, R) currency-commodity loop: det(W) == 1 (zero scalar deficit!),
  //    yet W != I_2 and [U_a, U_b] != 0 -> genuine multi-commodity redistribution curvature!
  MultiCommodityNetwork sl2;
  sl2.positions = {"PortA", "PortB", "PortC"};
  sl2.n_commodities = 2;
  sl2.legs = {
      {0, 1, {{1.0, 0.4}, {0.0, 1.0}}, 12.0, 1.0},
      {1, 2, {{1.0, 0.0}, {0.4, 1.0}}, 12.0, 1.0},
      {2, 0, {{1.0, -0.4}, {0.0, 1.0}}, 12.0, 1.0},
  };
  sl2.faces = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};
  const auto arb2 = audit_arbitrage(sl2);
  s.check("sl2_abelian_deficit_is_zero", arb2.max_abelian_deficit, 1e-12);
  s.require("sl2_nonabelian_curvature_strictly_positive", arb2.max_nonabelian_curvature > 0.1);
  s.require("sl2_order_commutator_nonzero", arb2.max_pair_commutator > 0.1);
  s.check("sl2_gauge_invariance_exact", arb2.gauge_invariance_error, 1e-12);

  // 3. Hodge-Schnakenberg value circulation + TUR + Four-Formalism Rosetta lift.
  const std::vector<std::vector<double>> pay_W = {
      {0.0, 3.0, 1.0},
      {1.0, 0.0, 3.0},
      {3.0, 1.0, 0.0},
  };
  const auto thermo = analyze_value_thermo_circulation(ab1, pay_W);
  s.require("thermo_circulation_positive_sigma", thermo.schnakenberg_sigma > 2.0);
  s.require("thermo_tur_ge_2", thermo.tur_Q_ring_bound >= 2.0 - 1e-12);
  s.require("circulation_drives_arbitrage_pairing", thermo.circulation_drives_arbitrage);

  const auto mcf = lift_economy_to_rosetta("tri_city_sl2", sl2, arb2, thermo);
  s.require("rosetta_lift_preserves_holonomy_and_order", mcf.fibers[1] > 0.1 && mcf.fibers[2] > 0.1);
  const auto dec_field = phainein::rosetta::decode_mcf(phainein::rosetta::UniversalLang::L1_Field, mcf);
  s.check("rosetta_field_decode_matches_hol", std::fabs(dec_field[1] - mcf.fibers[1]), 1e-15);

  return s.done();
}
