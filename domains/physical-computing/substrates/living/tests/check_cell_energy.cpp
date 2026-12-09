// Checks of the ATP ledger (cell_energy.hpp).
//
// Every figure in the ledger is declared, so what is checked here is that the declared figures are consistent
// with each other and with the constants they are quoted from: the free energy of a hydrolysis against 50
// kJ/mol and against k_BT, the resting power against 2 × 10⁷ hydrolyses a second, and the cost of a protein
// against physis's Landauer bound. The last is the ledger's purpose: it says how far above the thermodynamic
// floor a cell works when it computes with molecules.
#include <physical_computing/living/cell_energy.hpp>

#include <calx/verification/check.hpp>

#include <cmath>

namespace living = physical_computing::living;

int main() {
  calx::verification::Suite s;
  const living::AtpLedger atp;

  // 1. The free energy of one hydrolysis, read two ways.
  const double avogadro = 6.02214076e23, boltzmann = 1.380649e-23;  // the SI's defining constants
  s.check("ΔG_ATP is 50.0 kJ per mole", std::fabs(atp.free_energy * avogadro - 50.0e3), 5, "J/mol");
  s.check("and 20.04 k_BT at 300 K", std::fabs(atp.free_energy / (boltzmann * atp.temperature) - 20.04), 0.01, "k_BT");

  // 2. The resting power is the declared 2 × 10⁷ hydrolyses a second.
  // The declared power was computed from the unrounded 50 kJ/mol, so the two agree to the six digits each is
  // written with, and no further.
  s.check("a resting cell spends 2 × 10⁷ ATP a second", std::fabs(atp.hydrolyses_per_second_at_rest() / 2.0e7 - 1), 1e-6);
  s.check("and its own power is its whole maintenance", std::fabs(atp.share_of_maintenance(atp.maintenance_power) - 1), 1e-15);
  s.check("half that power is half the share", std::fabs(atp.share_of_maintenance(atp.maintenance_power / 2) - 0.5), 1e-15);

  // 3. The cost of a protein and of a transcript, against the declared ATP counts.
  s.check("a 300-residue protein costs 300 × 4.5 hydrolyses",
          std::fabs(atp.energy_per_protein(300) - 300 * 4.5 * atp.free_energy), 1e-30, "J");
  s.check("a 1000-nucleotide transcript costs 1000 × 2 hydrolyses",
          std::fabs(atp.energy_per_transcript(1000) - 1000 * 2 * atp.free_energy), 1e-30, "J");

  // 4. The Landauer bound at the ledger's temperature, and how far above it the molecules work.
  s.check("the Landauer bound is k_B T ln 2", std::fabs(atp.landauer_bound() - boltzmann * atp.temperature * std::log(2)), 1e-34, "J");
  s.require("one hydrolysis is about 29 times the bound",
            atp.landauer_multiple(atp.free_energy) > 28 && atp.landauer_multiple(atp.free_energy) < 30);
  s.require("making one 300-residue protein is between 10⁴ and 10⁵ times the bound",
            atp.landauer_multiple(atp.energy_per_protein(300)) > 1e4 && atp.landauer_multiple(atp.energy_per_protein(300)) < 1e5);
  s.require("a resting cell's second is between 10⁸ and 10⁹ times the bound",
            atp.landauer_multiple(atp.maintenance_power) > 1e8 && atp.landauer_multiple(atp.maintenance_power) < 1e9);

  // 5. A caller's own figures are used as given.
  const living::AtpLedger plant{atp.free_energy, 4.0, 2.0, 1.0e-11, 293};
  s.require("a caller may replace any figure, and the bound follows the temperature",
            plant.landauer_bound() < atp.landauer_bound() && plant.energy_per_protein(100) < atp.energy_per_protein(100) &&
                plant.hydrolyses_per_second_at_rest() > atp.hydrolyses_per_second_at_rest());

  return s.done();
}
