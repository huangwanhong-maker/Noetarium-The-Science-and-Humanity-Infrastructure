// The energy-ai-climate manuscript's six workloads (engine CC8) put on the wall-plug account (computer/wallplug.hpp):
// a digital baseline against a chemical computer, each side's figures as the engine declares them, so that the
// account says which boundaries each figure covers, which it leaves out, how much of the chemical total its core
// is, and whether a claimed advantage survives the workload's latency. An audit, not a simulator: every number in
// it is a declared figure of the engine's, with the engine named as its source.
//
// The workloads (the engine's figures, J and s): W1 a 1000-token language-model query, W2 a 4096 × 4096 FP16 matrix
// product, W3 a 1000-step Lorenz-63 forecast by a Belousov–Zhabotinsky reservoir, W4 a year of toxin classification
// at 10⁴ field nodes by context-gated hydrogels, W5 a screen of 10¹² catalyst candidates by a dynamic combinatorial
// library, W6 a year of adaptive shading over 1000 m² by a thermo-responsive hydrogel. On the chemical side the core
// is the engine's intrinsic figure and the rest of its wall-plug figure is placed at the boundary the engine's
// comment names (fluidics and sequencing, optical reading, embodied gel, the incubator); the digital side's
// figure is a single declared wall-plug total. W5's declared 1.8 × 10⁵ J is exactly its incubator's 50 Wh, so the
// LC-MS reading the engine names beside it carries no energy, and its boundary is reported missing. Where the engine derives a figure from counts (W1's
// 10¹⁵ turnovers at 12 k_BT, W2's 2·4096³ operations at 1.2 pJ, W4's 10⁴ nodes at 10 mW for 3.15 × 10⁷ s), the
// checks recompute it.
//
// The latency ceilings are the tolerances the manuscript states (W4's 30 s; for the wet workloads W5 and W6 the
// chemical latency the manuscript calls acceptable; for W1–W3 the digital latency, the tasks being interactive or
// inside a digital pipeline). Limits: the figures are the engine's and unverified; the baseline is a lumped total,
// so its boundaries are reported missing too; whether a baseline is matched (W6's includes the HVAC energy the
// hydrogel does not replace) is not something an account can decide. Checks: tests/check_energy_audit.cpp.
#pragma once

#include <cmath>
#include <string>
#include <vector>

#include <physical_computing/computer/wallplug.hpp>

namespace physical_computing::chemical {

struct Workload {
  std::string id, name;
  double digital_joules = 0, digital_latency = 0;
  double chemical_core = 0, chemical_wallplug = 0, chemical_latency = 0;
  std::vector<std::pair<computer::Boundary, double>> periphery;  // shares of (wall plug − core) by boundary
  std::string periphery_name;
  double latency_ceiling = 0;

  computer::WallPlugAccount chemical() const {
    computer::WallPlugAccount A;
    A.add({"intrinsic chemical dissipation", computer::Boundary::core, chemical_core, computer::Basis::declared, "engine CC8"});
    for (const auto& [b, share] : periphery)
      A.add({periphery_name, b, share * (chemical_wallplug - chemical_core), computer::Basis::declared, "engine CC8"});
    return A;
  }
  computer::WallPlugAccount digital() const {
    computer::WallPlugAccount A;
    A.add({"declared digital wall-plug total (boundaries not separated)", computer::Boundary::core, digital_joules, computer::Basis::declared, "engine CC8"});
    return A;
  }
  computer::Advantage verdict() const { return computer::advantage(chemical(), digital(), chemical_latency, latency_ceiling); }
  double log10_advantage() const { return std::log10(digital_joules / chemical_wallplug); }
  // CO₂ at a grid intensity in g per kWh.
  static double grams_co2(double joules, double grams_per_kwh = 440.0) { return joules / 3.6e6 * grams_per_kwh; }
};

// The engine's six workloads.
inline std::vector<Workload> cc8_workloads() {
  using B = computer::Boundary;
  return {
      {"W1", "frontier language-model inference (1000 tokens)", 1.08e4, 12.0, 5.0e-5, 5.0e8, 1.0e7, {{B::drive, 1.0}}, "fluidics, sequencing and months of runtime (one lump)", 12.0},
      {"W2", "dense FP16 matrix product 4096 × 4096", 1.65e-1, 2.0e-4, 1.0e-8, 2.5e2, 1.0e2, {{B::conversion, 1.0}}, "optical encoding and decoding", 2.0e-4},
      {"W3", "Lorenz-63 forecast, 1000 steps (BZ reservoir)", 1.2e-2, 5.0e-3, 4.0e-6, 5.0e-1, 1.0e2, {{B::conversion, 1.0}}, "optical reading, LED and sensor at 5 mW for 100 s", 5.0e-3},
      {"W4", "aquatic toxin classification, 10^4 nodes, 1 year", 3.15e9, 1.0, 2.0e2, 4.5e4, 30.0, {{B::consumables, 1.0}}, "embodied gel and passive colorimetric reading", 30.0},
      {"W5", "catalyst binding screen, 10^12 candidates", 3.6e10, 8.6e5, 1.5e-1, 1.8e5, 8.6e4, {{B::drive, 1.0}}, "incubator, 50 Wh: the whole declared figure, the LC-MS reading given none", 8.6e5},
      {"W6", "adaptive shading, 1000 m^2, 1 year", 1.8e10, 5.0, 0.0, 4.2e8, 180.0, {{B::consumables, 1.0}}, "embodied hydrogel, amortised over 10 years", 180.0},
  };
}

}  // namespace physical_computing::chemical
