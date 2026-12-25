// Checks of physiology::respiration: alveolar gas equation, cooperative Hill & Adair-Klotz Hb-O2 binding,
// Bohr shift, Fick oxygen budget, and Henderson-Hasselbalch acid-base equilibrium.

#include <physiology/respiration/respiration.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace pr = physiology::respiration;

int main() {
  calx::verification::Suite s;

  // ---- 1. Alveolar Gas Equation (Sea level vs. High altitude)
  const double pao2_sea = pr::alveolar_po2_mmHg(0.2095, 760.0, 40.0, 0.8, 47.0);
  s.require("sea-level alveolar PO2 lies near 100-103 mmHg", pao2_sea > 99.0 && pao2_sea < 105.0);
  const double pao2_everest = pr::alveolar_po2_mmHg(0.2095, 253.0, 15.0, 0.8, 47.0);
  s.require("Everest summit alveolar PO2 drops into severe hypoxia (< 35 mmHg)", pao2_everest > 15.0 && pao2_everest < 35.0);

  // ---- 2. Bohr Effect & Hill / Adair-Klotz Hemoglobin Dissociation
  const double p50_norm = pr::bohr_p50_mmHg(7.40, 37.0);
  const double p50_acid = pr::bohr_p50_mmHg(7.20, 37.0);
  s.check("normal P50 is 26.8 mmHg", p50_norm - 26.8, 1e-12);
  s.require("acidosis (pH 7.20) right-shifts P50 to facilitate tissue O2 unloading", p50_acid > p50_norm * 1.2);
  s.check("at PO2 == P50, Hill saturation is exact 0.5", pr::hemoglobin_saturation_hill(p50_norm) - 0.5, 1e-14);

  const double s_art = pr::hemoglobin_saturation_hill(95.0);
  const double s_ven = pr::hemoglobin_saturation_hill(40.0);
  s.require("arterial O2 saturation > 96% and mixed-venous O2 saturation near 70-78%",
            s_art > 0.96 && s_ven > 0.70 && s_ven < 0.78);

  const double s_adair_0 = pr::hemoglobin_saturation_adair(0.0);
  const double s_adair_95 = pr::hemoglobin_saturation_adair(95.0);
  s.check("Adair-Klotz saturation at PO2 = 0 is 0", s_adair_0, 1e-15);
  s.require("Adair-Klotz arterial saturation at 95 mmHg > 95%", s_adair_95 > 0.95);

  // ---- 3. Systemic Fick Oxygen Budget
  const auto fick = pr::fick_oxygen_budget(5.0, 95.0, 40.0, 15.0);
  s.require("resting human DO2 ~ 950-1050 mL/min, VO2 ~ 200-300 mL/min, O2 extraction ~ 20-30%",
            fick.do2_mL_min > 900.0 && fick.do2_mL_min < 1100.0 &&
                fick.vo2_mL_min > 200.0 && fick.vo2_mL_min < 320.0 &&
                fick.extraction_ratio > 0.20 && fick.extraction_ratio < 0.32);

  // ---- 4. Henderson-Hasselbalch Acid-Base Equilibrium
  const double ph_norm = pr::henderson_hasselbalch_pH(24.0, 40.0);
  s.check("normal arterial blood (HCO3=24, PaCO2=40) has pH ~ 7.39", ph_norm - 7.39, 0.02);
  s.require("hypercapnia (PaCO2=65) lowers arterial pH (respiratory acidosis)",
            pr::henderson_hasselbalch_pH(24.0, 65.0) < 7.25);

  return s.done();
}
