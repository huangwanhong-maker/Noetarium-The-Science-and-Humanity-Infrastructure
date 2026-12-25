// Checks of developmental_biology::clocks: Lewis (2003) delayed autorepression Hes7 segmentation clock oscillation vs
// subcritical zero-delay damping, Cooke-Zeeman Clock-and-Wavefront somite-size law, and PSM Delta-Notch synchronization.

#include <developmental_biology/clocks/clocks.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

namespace dc = developmental_biology::clocks;

int main() {
  calx::verification::Suite s;

  // ---- 1. Lewis (2003) Delayed Autorepression Oscillation vs Zero-Delay Damping
  dc::SegmentationClockParams p_osc;  // tau_m = 12 min, tau_p = 3 min (zebrafish/somite ~30-50 min period!)
  const auto tr_osc = dc::simulate_segmentation_clock(p_osc, 360.0, 0.1);
  s.require("delayed Hes7 autorepression sustains robust somite clock oscillations (period 25-60 min)",
            tr_osc.oscillating && tr_osc.period_min > 25.0 && tr_osc.period_min < 60.0 && tr_osc.amplitude_protein > 30.0);

  dc::SegmentationClockParams p_nodelay = p_osc;
  p_nodelay.tau_m_min = 0.0; p_nodelay.tau_p_min = 0.0;
  const auto tr_damp = dc::simulate_segmentation_clock(p_nodelay, 240.0, 0.1);
  s.require("without transcriptional/translational delay (tau = 0), negative autoregulation damps to steady state",
            !tr_damp.oscillating && tr_damp.amplitude_protein < 1.0);

  // ---- 2. Cooke-Zeeman Clock-and-Wavefront Somite Length Law S = v_wf * T_clock
  s.check("somite size scales linearly with wavefront velocity and clock period",
          dc::somite_length_um(2.5, 40.0) - 100.0, 1e-12);

  // ---- 3. Coupled Presomitic Mesoderm (Delta-Notch) Kuramoto Synchronization
  const auto sync_on  = dc::simulate_psm_synchronization(32, 0.25, 0.05, 120.0, 0.1);
  const auto sync_off = dc::simulate_psm_synchronization(32, 0.00, 0.05, 120.0, 0.1);
  s.require("Delta-Notch coupling synchronizes PSM cells from incoherent R < 0.2 to coherent R > 0.9",
            sync_on.initial_order_R < 0.2 && sync_on.final_order_R > 0.9 && sync_off.final_order_R < 0.3);

  return s.done();
}
