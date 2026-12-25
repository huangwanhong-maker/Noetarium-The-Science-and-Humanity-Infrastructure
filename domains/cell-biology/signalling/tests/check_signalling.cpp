// Checks of cell_biology::signalling: Goldbeter-Koshland zero-order ultrasensitivity, Huang-Ferrell 3-tier MAPK cascade
// Hill amplification, Barkai-Leibler exact integral perfect adaptation, and Milo FFL motif classification.

#include <cell_biology/signalling/signalling.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace cs = cell_biology::signalling;

int main() {
  calx::verification::Suite s;

  // ---- 1. Goldbeter-Koshland Zero-Order Ultrasensitivity
  s.check("GK at v1 == v2 with symmetric J1 == J2 equals exact 0.5", cs::goldbeter_koshland(1.0, 1.0, 0.01, 0.01) - 0.5, 1e-14);
  s.check("GK in Michaelis regime (J >> 1) recovers hyperbolic v1/(v1+v2)",
          cs::goldbeter_koshland(2.0, 1.0, 1000.0, 1000.0) - (2.0 / 3.0), 1e-3);
  // Steep switch in zero-order regime (J = 0.01): small jump across v1 = v2 switches from < 0.1 to > 0.9!
  s.require("zero-order GK (J=0.01) jumps steeply from < 0.1 at v1=0.85 to > 0.9 at v1=1.15",
            cs::goldbeter_koshland(0.85, 1.0, 0.01, 0.01) < 0.1 && cs::goldbeter_koshland(1.15, 1.0, 0.01, 0.01) > 0.9);

  // ---- 2. Huang-Ferrell 3-Tier MAPK Cascade Amplification
  const auto mapk = cs::sweep_mapk_cascade();
  s.require("MAPK 3-tier cascade strictly amplifies effective Hill cooperativity down the tiers (n1 < n2 < n3)",
            mapk.hill_tier1 > 1.0 && mapk.hill_tier2 > mapk.hill_tier1 && mapk.hill_tier3 > mapk.hill_tier2 &&
                mapk.hill_tier3 > 4.0);

  // ---- 3. Barkai-Leibler Integral Feedback Perfect Adaptation
  const auto adapt = cs::simulate_perfect_adaptation(1.0, 5.0, 10.0, 35.0);
  s.require("5x ligand step produces strong transient excitation peak above setpoint",
            adapt.peak_response > adapt.setpoint * 1.4);
  s.check("post-step steady state returns exactly to setpoint k_R / k_B (perfect adaptation)",
          adapt.adaptation_error, 1e-5);

  // ---- 4. Milo Feed-Forward Loop Motif Census
  // Graph with 1 Coherent FFL (0->1+, 1->2+, 0->2+) and 1 Incoherent FFL (0->3+, 3->2-, 0->2+)
  const auto ffls = cs::find_feed_forward_loops(4, {{0, 1, 1}, {1, 2, 1}, {0, 2, 1}, {0, 3, 1}, {3, 2, -1}});
  std::size_t coh = 0, incoh = 0;
  for (const auto& f : ffls) {
    if (f.coherent) ++coh;
    else ++incoh;
  }
  s.require("motif finder identifies exactly 1 coherent and 1 incoherent FFL", ffls.size() == 2 && coh == 1 && incoh == 1);

  return s.done();
}
