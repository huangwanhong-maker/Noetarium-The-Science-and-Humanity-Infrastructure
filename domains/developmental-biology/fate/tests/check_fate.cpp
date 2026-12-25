// Checks of developmental_biology::fate (bridging directly onto cell_biology::regulation::ToggleParams):
// unbiased symmetric Waddington bifurcation yields balanced binary fate commitment; positive/negative morphogen tilt
// decisively biases lineage commitment into Fate A or Fate B with high polarization.

#include <developmental_biology/fate/fate.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace df = developmental_biology::fate;

int main() {
  calx::verification::Suite s;

  df::FateDecisionParams sym;
  sym.morphogen_bias = 0.0;
  sym.noise_sigma = 0.30;
  const auto rep_sym = df::simulate_waddington_fates(sym, 250, 18.0, 0.04, 12345ULL);
  s.require("unbiased symmetric toggle landscape splits progenitors into both Fate A and Fate B with strong polarization",
            rep_sym.fate_A_fraction > 0.30 && rep_sym.fate_A_fraction < 0.70 && rep_sym.polarization_index > 0.85);

  df::FateDecisionParams tilt_A = sym; tilt_A.morphogen_bias = +0.28;
  const auto rep_A = df::simulate_waddington_fates(tilt_A, 200, 18.0, 0.04, 12345ULL);
  s.require("positive morphogen tilt commits > 85% of progenitors to Fate A", rep_A.fate_A_fraction > 0.85);

  df::FateDecisionParams tilt_B = sym; tilt_B.morphogen_bias = -0.28;
  const auto rep_B = df::simulate_waddington_fates(tilt_B, 200, 18.0, 0.04, 12345ULL);
  s.require("negative morphogen tilt commits > 85% of progenitors to Fate B", rep_B.fate_A_fraction < 0.15);

  return s.done();
}
