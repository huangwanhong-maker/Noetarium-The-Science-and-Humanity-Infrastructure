// The ATP ledger of a computing cell: the declared figures every cellular simulator of this family prices its
// work with (substrates/living/_additions-cellular.md).
//
// Nothing here is measured. Every figure is a declared parameter with its source, taken from the ATP ledger of
// the monograph's ch50 (Table tab:ch50_atp_primitives), which in turn rests on the standard biochemistry
// (Hill 1989, Free Energy Transduction and Biochemical Cycle Kinetics; Milo and Phillips 2015, Cell Biology by
// the Numbers, for the orders of magnitude of copy numbers and rates):
//
//   ΔG_ATP = 50.0 kJ/mol = 8.3027 × 10⁻²⁰ J per hydrolysis = 20.04 k_BT at 300 K,
//   2 ATP per nucleotide of transcript, 4–5 ATP per amino acid of protein (with EF-Tu proofreading),
//   a resting cell at 2 × 10⁷ ATP/s = 1.660539 pW.
//
// The caller may replace any of them. Energies are in joules, powers in watts, temperatures in kelvin.
//
// Limits (declared): a single free energy for every hydrolysis, so the cytosolic mass-action ratio is fixed;
// the cost of a protein is its polymerisation alone (no folding, no chaperones, no degradation); the resting
// power is a bacterium's, not a plant cell's. Checks: tests/check_cell_energy.cpp.
#pragma once

#include <physis/statistical_mechanics/fluctuations.hpp>

namespace physical_computing::living {

struct AtpLedger {
  double free_energy = 8.3027e-20;      // J per hydrolysis, ΔG_ATP at 300 K
  double per_amino_acid = 4.5;          // ATP per amino acid, translation with proofreading (4–5)
  double per_nucleotide = 2;            // ATP per nucleotide, transcriptional elongation
  double maintenance_power = 1.660539e-12;  // W, a resting cell's ion homeostasis (2 × 10⁷ ATP/s)
  double temperature = 300;             // K

  double hydrolyses_per_second_at_rest() const { return maintenance_power / free_energy; }
  double energy_per_protein(double amino_acids) const { return amino_acids * per_amino_acid * free_energy; }
  double energy_per_transcript(double nucleotides) const { return nucleotides * per_nucleotide * free_energy; }
  // k_B T ln 2 at this temperature: the least work to erase one bit (physis).
  double landauer_bound() const { return physis::statistical_mechanics::landauer_bound(temperature); }
  double landauer_multiple(double energy) const { return energy / landauer_bound(); }
  double share_of_maintenance(double power) const { return power / maintenance_power; }
};

}  // namespace physical_computing::living
