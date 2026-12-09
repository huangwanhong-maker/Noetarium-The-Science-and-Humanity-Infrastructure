// Checks of the vibrational heat router (vibrational.hpp).
//
// - Reciprocity: 𝒯_ab(ω) = 𝒯_ba(ω) for every pair at five frequencies, both states (within 10⁻¹²).
// - With bath 0 at k_BT = 1 and the others at 0, the Lyapunov equation's heat into the active site 4 and the decoy 5
//   equals Caroli's ∫₀^∞ 𝒯 dω/2π (Simpson's rule to Ω = 12), both states, within 10⁻⁶ relative; and the heat into
//   all baths sums to zero (within 10⁻¹²).
// - The engine's numbers with the engine's quadrature: conductances 0.018532, 0.155541 (apo) and 0.14391, 0.015435
//   (holo), ratios 0.119148 and 9.323593 within 10⁻⁶ (its six decimals), contrast 78.252199 within 5 × 10⁻⁶ relative
//   (the engine forms it from the rounded ratios).
// - With the exact integrals the engine's three claims hold: apo ratio below 0.25, holo ratio above 5, contrast
//   above 40.
// - Heat flows out of the hot bath and into every cold one (the second law, both states); the internal baths of
//   residues 1, 2, 3 take a share of the input that the active and decoy sites do not get, reported.

#include <physical_computing/molecular/vibrational.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;
  const molecular::VibrationalNetwork apo{false}, holo{true};

  {
    double worst = 0;
    for (const auto* net : {&apo, &holo})
      for (double w : {0.3, 0.9, 1.4, 2.2, 3.7})
        for (std::size_t a = 0; a < 6; a++)
          for (std::size_t b = a + 1; b < 6; b++) {
            const double x = net->transmission(a, b, w), y = net->transmission(b, a, w);
            worst = std::max(worst, std::fabs(x - y) / (std::fabs(x) + 1e-300));
          }
    s.check("reciprocity: T_ab = T_ba", worst, 1e-12);
  }

  double kappa[2][2];
  {
    double worst = 0, sum = 0;
    int idx = 0;
    for (const auto* net : {&apo, &holo}) {
      const auto J = net->heat_into_baths({1, 0, 0, 0, 0, 0});
      kappa[idx][0] = net->conductance(0, 4), kappa[idx][1] = net->conductance(0, 5);
      worst = std::max({worst, std::fabs(J[4] / kappa[idx][0] - 1), std::fabs(J[5] / kappa[idx][1] - 1)});
      double t = 0;
      for (double x : J) t += x;
      sum = std::max(sum, std::fabs(t));
      idx++;
    }
    s.check("Lyapunov heat currents equal Caroli's integrals (active and decoy, both states)", worst, 1e-6);
    s.check("the heat into all baths sums to zero", sum, 1e-12);
  }

  {
    const double a0 = apo.engine_conductance(0, 4), d0 = apo.engine_conductance(0, 5);
    const double a1 = holo.engine_conductance(0, 4), d1 = holo.engine_conductance(0, 5);
    const double r0 = a0 / d0, r1 = a1 / d1;
    const double worst = std::max({std::fabs(a0 - 0.018532), std::fabs(d0 - 0.155541), std::fabs(a1 - 0.14391), std::fabs(d1 - 0.015435),
                                   std::fabs(r0 - 0.119148), std::fabs(r1 - 9.323593), std::fabs(r1 / r0 - 78.252199) / 78.252199 / 5});  // the engine divides ratios rounded to six decimals: 5e-6 relative
    s.check("the engine's conductances, ratios and contrast with its quadrature", worst, 1e-6);
  }

  {
    const double r0 = kappa[0][0] / kappa[0][1], r1 = kappa[1][0] / kappa[1][1];
    s.require("with the exact integrals: apo ratio < 0.25, holo > 5, contrast > 40", r0 < 0.25 && r1 > 5 && r1 / r0 > 40,
              "apo " + std::to_string(r0) + ", holo " + std::to_string(r1) + ", contrast " + std::to_string(r1 / r0));
  }

  {
    bool ok = true;
    std::string detail;
    for (const auto* net : {&apo, &holo}) {
      const auto J = net->heat_into_baths({1, 0, 0, 0, 0, 0});
      ok = ok && J[0] < 0;
      for (std::size_t b = 1; b < 6; b++) ok = ok && J[b] > 0;
      detail += (net->bound ? "holo" : "apo") + std::string(": internal baths take ") + std::to_string((J[1] + J[2] + J[3]) / -J[0]) + " of the input; ";
    }
    s.require("heat leaves the hot bath and enters every cold one", ok, detail);
  }
  return s.done();
}
