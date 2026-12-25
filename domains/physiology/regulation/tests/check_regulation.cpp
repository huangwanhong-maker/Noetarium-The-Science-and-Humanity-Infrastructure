// Checks of physiology::regulation: Bergman (1979) glucose-insulin minimal model (healthy vs. insulin-resistant IVGTT),
// baroreflex closed-loop disturbance attenuation, and Kleiber / West-Brown-Enquist M^(3/4) lifetime-heartbeat invariance.

#include <physiology/regulation/regulation.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace pg = physiology::regulation;

int main() {
  calx::verification::Suite s;

  // ---- 1. Bergman Minimal Model: Healthy vs. Insulin-Resistant IVGTT
  const auto healthy = pg::simulate_bergman_ivgtt();
  pg::BergmanParams ir;
  ir.p3 = 1.5e-6;  // ~8.7x lower insulin sensitivity S_I
  const auto diabetic = pg::simulate_bergman_ivgtt(ir);

  s.require("healthy IVGTT clears glucose back near basal (< 120 mg/dL by 120 min)",
            healthy.glucose_at_120min < 120.0 && healthy.glucose_at_120min > 75.0);
  s.require("insulin resistance raises 60-min glucose and excess glucose AUC strictly above healthy",
            diabetic.glucose_at_60min > healthy.glucose_at_60min + 10.0 &&
                diabetic.glucose_auc_excess > healthy.glucose_auc_excess * 1.15);

  // ---- 2. Baroreflex Closed-Loop Gain
  s.check("baroreflex with gain G=3 attenuates 40 mmHg open-loop perturbation to exact 10 mmHg",
          pg::baroreflex_closed_loop_shift(40.0, 3.0) - 10.0, 1e-13);

  // ---- 3. Kleiber (1932) & West-Brown-Enquist (1997) Allometric Scaling Invariant
  const auto mouse = pg::kleiber_wbe_scaling(0.025);
  const auto human = pg::kleiber_wbe_scaling(70.0);
  const auto whale = pg::kleiber_wbe_scaling(100000.0);
  s.require("70 kg human basal metabolic rate lies in physiological 75-95 W range",
            human.bmr_watts > 75.0 && human.bmr_watts < 95.0);
  s.check("lifetime heartbeats (f_H * T) are strictly mass-invariant across 6+ orders of magnitude (mouse to whale)",
          (mouse.lifetime_heartbeats - whale.lifetime_heartbeats) / human.lifetime_heartbeats, 1e-12);
  s.require("mass-specific metabolic rate declines strictly with body mass (mouse > human > whale)",
            mouse.mass_specific_bmr_W_kg > human.mass_specific_bmr_W_kg &&
                human.mass_specific_bmr_W_kg > whale.mass_specific_bmr_W_kg);

  return s.done();
}
