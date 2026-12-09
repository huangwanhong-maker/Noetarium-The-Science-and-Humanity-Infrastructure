// Checks of the repressilator (repressilator.hpp).
//
// - On ch46's Hopf boundary the 6 × 6 spectrum sits on the imaginary axis at ω_c(β), for six ratios β: the
//   closed forms are held to the eigenvalues of the Jacobian, computed by calx.
// - The boundary in its rational form, 3χ²/(4 − 2χ) = (1 + β)²/β, agrees with χ_Hopf(β).
// - χ_Hopf is invariant under β ↔ 1/β, least at β = 1 where it is 4/3 and ω_c = 1/√3, and tends to 2 as β
//   tends to 0 and to infinity.
// - The ring settles below the boundary and swings above it, and just above it the simulated period is the
//   onset period 2π/ω_c.
// - The protein-only ring's boundary is χ = 2 with ω = √3, so n = 1.5 oscillates with messengers and not
//   without them: ch46's n > 4/3 against n > 2.
// - The loop gain is below n at every drive and tends to n as the drive grows.
// - At declared decay rates the period lands in ch46's 1.5 to 4 h for its table's clock.
// - A period's ATP, on the family's ledger, is a ten-thousandth of a resting cell's power: the chapter's
//   1.66 pW is the host's housekeeping, not the circuit's.

#include <physical_computing/living/repressilator.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;
  const std::vector<double> ratios{0.05, 0.2, 0.5, 1.0, 2.5, 20.0};

  // 1. The spectrum on the boundary.
  {
    double worst_real = 0, worst_omega = 0;
    for (double beta : ratios) {
      living::Repressilator r;
      r.hill = 2.5, r.ratio = beta;
      r.drive = r.onset_drive();
      worst_real = std::max(worst_real, std::fabs(r.leading_real_part()));
      worst_omega = std::max(worst_omega, std::fabs(r.leading_frequency() - living::Repressilator::onset_frequency(beta)));
    }
    s.check("repressilator: on the Hopf boundary the leading eigenvalues are imaginary", worst_real, 1e-9);
    s.check("repressilator: and their frequency is ω_c(β)", worst_omega, 1e-9);
  }

  // 2. The rational form of the boundary.
  {
    double worst = 0;
    for (double beta : ratios) {
      const double chi = living::Repressilator::hopf_gain(beta);
      worst = std::max(worst, std::fabs(living::Repressilator::rational_boundary(chi) - (1 + beta) * (1 + beta) / beta));
    }
    s.check("repressilator: 3χ²/(4 − 2χ) = (1 + β)²/β on the boundary", worst, 1e-12);
  }

  // 3. The shape of the boundary.
  {
    double worst_symmetry = 0, least = 1e300;
    for (double beta : {0.01, 0.1, 0.37, 1.0, 2.7, 10.0, 100.0}) {
      worst_symmetry = std::max(worst_symmetry,
                                std::fabs(living::Repressilator::hopf_gain(beta) - living::Repressilator::hopf_gain(1 / beta)));
      least = std::min(least, living::Repressilator::hopf_gain(beta));
    }
    s.check("repressilator: χ_Hopf is invariant under β ↔ 1/β", worst_symmetry, 1e-14);
    s.check("repressilator: its least value is 4/3, at β = 1", least - 4.0 / 3, 1e-14);
    s.check("repressilator: ω_c(1) = 1/√3", living::Repressilator::onset_frequency(1) - 1 / std::sqrt(3.0), 1e-15);
    s.check("repressilator: the onset period at β = 1 is 2π√3", living::Repressilator::onset_period(1) - 2 * std::numbers::pi * std::sqrt(3.0), 1e-13);
    s.require("repressilator: χ_Hopf tends to 2 from below at both extremes",
              living::Repressilator::hopf_gain(1e-8) < 2 && living::Repressilator::hopf_gain(1e-8) > 1.999 &&
                  living::Repressilator::hopf_gain(1e8) < 2 && living::Repressilator::hopf_gain(1e8) > 1.999);
  }

  // 4 and 5. Settling, swinging, and the period at onset.
  {
    living::Repressilator r;
    r.hill = 2.5, r.ratio = 1;
    const double onset = r.onset_drive();
    living::Repressilator below = r, above = r;
    below.drive = 0.7 * onset, above.drive = 1.02 * onset;
    s.require("repressilator: below the boundary the loop gain is under χ_Hopf", !below.oscillates());
    s.require("repressilator: above it the loop gain is over χ_Hopf", above.oscillates());
    const auto settled = below.measure(200, 300, 0.002);
    const auto swung = above.measure(600, 2000, 0.002);
    s.require("repressilator: below the boundary it settles", settled.amplitude < 1e-3 * settled.mean);
    s.require("repressilator: above it it swings", swung.amplitude > 1e-3 * swung.mean && swung.peaks >= 3);
    s.check("repressilator: just above onset the period is 2π/ω_c",
            swung.period / living::Repressilator::onset_period(1) - 1, 0.03, "1/γ_m");
  }

  // 6. The ring without messengers.
  {
    living::ProteinRing p;
    p.hill = 3;
    p.drive = p.onset_drive();
    s.check("protein ring: its boundary is χ = 2", p.loop_gain() - 2, 1e-9);
    s.check("protein ring: on it the spectrum is imaginary", std::fabs(p.leading_real_part()), 1e-9);
    living::ProteinRing weak;
    weak.hill = 1.5, weak.drive = 1e6;
    s.require("protein ring: with n = 1.5 no drive makes it oscillate", !weak.oscillates());
    living::Repressilator six;
    six.hill = 1.5, six.ratio = 1, six.drive = 1e4;
    s.require("repressilator: with n = 1.5 the ring with messengers does oscillate", six.oscillates());
    const auto o = six.measure(400, 2000, 0.002);
    s.require("repressilator: and it swings", o.peaks >= 3 && o.amplitude > 1e-3 * o.mean);
  }

  // 7. The bound χ < n.
  {
    double largest = -1e300, nearest = 1e300;
    for (double drive : {1.0, 10.0, 100.0, 1e4, 1e8}) {
      living::Repressilator r;
      r.hill = 3, r.drive = drive;
      largest = std::max(largest, r.loop_gain() - 3);
      nearest = std::min(nearest, 3 - r.loop_gain());
    }
    s.require("repressilator: the loop gain stays below n", largest < 0);
    s.require("repressilator: and approaches it as the drive grows", nearest < 1e-4);
  }

  // 8 and 9. The period in hours, and what it costs.
  {
    living::Repressilator r;
    r.hill = 2, r.ratio = 0.1, r.drive = 100;  // declared: a 20 min protein half-life against 2 min for the messenger
    const auto o = r.measure(4000, 4000, 0.004);
    s.require("repressilator: the declared clock swings", o.peaks >= 3);
    const living::ClockCost cost;
    const double hours = cost.period_seconds(o.period) / 3600;
    s.check("repressilator: the declared clock's period against ch46's 1.5 to 4 h", hours - 2.75, 1.25, "h");
    // The circuit's own synthesis is a ten-thousandth of the host's housekeeping: ch46's 1.66 pW is the cell's,
    // not the clock's.
    s.require("repressilator: a period's ATP is a small part of the cell's resting power",
              cost.share_of_maintenance(o.period) > 1e-6 && cost.share_of_maintenance(o.period) < 1e-3);
  }

  // The description.
  {
    const living::Repressilator r;
    const auto d = r.describe();
    s.require("repressilator: the description names containment", !d.materials.hazards.empty());
    s.require("repressilator: it offers a period in units of the messenger's decay",
              d.outputs.size() == 2 && d.outputs[1].unit == "1/γ_m");
  }

  return s.done();
}
