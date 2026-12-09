// The platforms on which the quantum family's substrates are built, with their materials' marks, and the
// provenance every simulator of the family reports (substrates/quantum/README.md).
//
// A simulator of this family models a dynamics (spins, a gate register, Rydberg atoms); the platform says what
// carries it. The marks name raw materials as the critical list of Regulation (EU) 2024/1252 names them
// (computer/materials.hpp); the roles are the usual ones of each platform, written from general knowledge and
// to be checked against a bill of materials before they are relied on.
#pragma once

#include <cstdint>
#include <string>
#include <utility>

#include <physical_computing/computer/materials.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::quantum {

enum class Platform {
  nmr_ensemble,     // nuclear spins of molecules in a liquid, read as an ensemble (no back-action)
  superconducting,  // transmon qubits in a dilution refrigerator
  neutral_atoms,    // atoms in optical tweezers excited to Rydberg states
};

inline std::string name(Platform p) {
  switch (p) {
    case Platform::nmr_ensemble: return "NMR ensemble";
    case Platform::superconducting: return "superconducting qubits";
    case Platform::neutral_atoms: return "neutral atoms in tweezers";
  }
  return "unknown";
}

inline computer::Marks marks(Platform p) {
  computer::Marks m;
  switch (p) {
    case Platform::nmr_ensemble:
      m.materials = {{"niobium", "NbTi wire of the superconducting magnet"},
                     {"titanium metal", "NbTi wire of the superconducting magnet"},
                     {"helium", "liquid helium-4 bath of the magnet"},
                     {"copper", "magnet stabiliser and radio-frequency coils"}};
      m.hazards = {"liquid helium: asphyxiation on a quench, cryogenic burns", "a strong static magnetic field"};
      m.operating_temperature = 4.2;  // the magnet; the sample itself is near room temperature
      m.vacuum = true;                // the cryostat's insulating vacuum
      break;
    case Platform::superconducting:
      m.materials = {{"aluminium", "Josephson junctions and qubit films"},
                     {"niobium", "resonators and NbTi coaxial lines"},
                     {"silicon metal", "the chip's substrate"},
                     {"copper", "stage plates and thermal links"},
                     {"helium", "helium-3 and helium-4 of the dilution refrigerator"}};
      m.hazards = {"helium-3: scarce, a product of tritium decay", "cryogenic burns, asphyxiation"};
      m.operating_temperature = 0.015;
      m.vacuum = true;
      break;
    case Platform::neutral_atoms:
      m.materials = {{"rubidium", "the atoms"},
                     {"gallium", "GaAs and AlGaAs laser diodes"},
                     {"aluminium", "AlGaAs laser diodes"},
                     {"copper", "magnetic coils"}};
      m.hazards = {"class 4 lasers", "rubidium: reacts violently with water"};
      m.operating_temperature = 293.15;  // the apparatus; the atoms are laser-cooled to microkelvin
      m.vacuum = true;                   // ultra-high vacuum
      break;
  }
  m.reuse = computer::Reuse::reusable;
  m.end_of_life = computer::EndOfLife::unknown;
  return m;
}

inline runtime::Provenance simulator_provenance(std::string substrate, std::string model, std::uint64_t seed = 0) {
  runtime::Provenance p;
  p.kind = runtime::BackendKind::simulator;
  p.family = "quantum", p.substrate = std::move(substrate), p.model = std::move(model), p.version = "0.1 (ADR 0076)", p.seed = seed;
  return p;
}

}  // namespace physical_computing::quantum
