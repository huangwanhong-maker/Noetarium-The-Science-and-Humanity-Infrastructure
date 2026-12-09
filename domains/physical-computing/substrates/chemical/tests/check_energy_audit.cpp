// Checks of the wall-plug audit of the engine's six workloads (energy_audit.hpp).
//
// - The wall-plug accounts give the engine's log₁₀ advantages −4.6655, −3.1805, −1.6198, +4.8451, +5.3010, +1.6320
//   (within 10⁻⁴) and its carbon figures at 440 g/kWh for W4 (3.85 × 10⁵ g digital, 5.50 g chemical, within 1%).
// - The figures the engine derives from counts: W1's 10¹⁵ turnovers at 12 k_BT (300 K) give its 5.0 × 10⁻⁵ J within
//   1%; W2's 2·4096³ operations at 1.2 pJ give its 0.165 J within 0.2%; W4's 10⁴ nodes at 10 mW for 3.15 × 10⁷ s
//   give 3.15 × 10⁹ J exactly; W5's 50 Wh is its whole chemical figure 1.8 × 10⁵ J.
// - The chemical core's share of the chemical wall-plug total is below 0.5% in every workload: each verdict rests on
//   the declared periphery, not on the chemistry.
// - Every account reports boundaries missing (the digital totals are not separated; no chemical account declares
//   cooling, memory or control) and rests wholly on declared figures.
// - The verdicts with the stated latency ceilings: the chemical computer is superior on W4, W5 and W6 and not on
//   W1, W2 and W3, the engine's three zones.
// - The engine's crossover N_crit = E_read/(E_digital,op − E_chem,op) = 10⁶ (1 J of reading, 10⁻⁶ and 10⁻¹⁸ J per
//   operation) is the wall-plug module's crossover of kind `beyond` at 10⁶ (within 10⁻⁹ relative); and W3's
//   verdict turns on its one reading boundary: without it the chemical side would win by 3000.

#include <physical_computing/chemical/energy_audit.hpp>

#include <calx/verification/check.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <cmath>
#include <string>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;
  const auto W = chemical::cc8_workloads();

  {
    const double want[6] = {-4.6655, -3.1805, -1.6198, 4.8451, 5.3010, 1.6320};
    double worst = 0;
    for (std::size_t i = 0; i < 6; i++) {
      const double r = std::log10(W[i].verdict().ratio);
      worst = std::max({worst, std::fabs(r - want[i]), std::fabs(W[i].log10_advantage() - r)});
    }
    const double co2 = std::max(std::fabs(chemical::Workload::grams_co2(W[3].digital_joules) / 3.85e5 - 1), std::fabs(chemical::Workload::grams_co2(W[3].chemical_wallplug) / 5.50 - 1));
    s.check("audit: the engine's log10 advantages from the accounts; W4's carbon at 440 g/kWh", co2 < 0.01 ? worst : INFINITY, 1e-4);
  }

  {
    const double kT = physis::units::si::boltzmann * 300;
    const double w1 = 1e15 * 12 * kT, w2 = 2 * std::pow(4096.0, 3) * 1.2e-12, w4 = 1e4 * 1e-2 * 3.15e7, w5 = 50 * 3600.0;
    const double e = std::max({std::fabs(w1 / W[0].chemical_core - 1) / 0.01, std::fabs(w2 / W[1].digital_joules - 1) / 0.002,
                               std::fabs(w4 / W[3].digital_joules - 1) / 1e-12, std::fabs(w5 / W[4].chemical_wallplug - 1) / 1e-12});
    s.check("audit: figures derived from counts recomputed (W1, W2, W4, W5)", e, 1.0);
  }

  {
    double worst = 0;
    for (const auto& w : W) worst = std::max(worst, w.chemical().core_share());
    s.check("audit: the chemical core's share of its wall-plug total, largest over the workloads", worst, 0.005);
  }

  {
    bool ok = true;
    for (const auto& w : W) {
      const auto c = w.chemical(), d = w.digital();
      ok = ok && !c.missing().empty() && d.missing().size() == 6 && c.declared_share() == 1.0 && d.declared_share() == 1.0;
      for (auto b : {computer::Boundary::cooling, computer::Boundary::memory_io, computer::Boundary::control})
        ok = ok && std::find(c.missing().begin(), c.missing().end(), b) != c.missing().end();
    }
    s.require("audit: every account reports missing boundaries and rests wholly on declared figures", ok, "");
  }

  {
    bool zones = true;
    for (std::size_t i = 0; i < 6; i++) zones = zones && (W[i].verdict().superior() == (i >= 3));
    s.require("audit: superior on W4, W5, W6 within their stated latencies, not on W1, W2, W3", zones, "");
  }

  {
    const auto c = computer::crossover({1.0, 1e-18}, {0.0, 1e-6});
    const double e = c.kind == computer::CrossoverKind::beyond ? std::fabs(c.threshold / 1e6 - 1) : INFINITY;
    computer::WallPlugAccount core_only;
    core_only.add({"intrinsic", computer::Boundary::core, W[2].chemical_core, computer::Basis::declared, "engine CC8"});
    const double flipped = computer::advantage(core_only, W[2].digital(), 0, 1).ratio;
    s.check("audit: N_crit = 1e6 is a crossover beyond; W3 turns on its reading (3000 without it)", std::fabs(flipped / 3000 - 1) < 1e-12 ? e : INFINITY, 1e-9);
  }
  return s.done();
}
