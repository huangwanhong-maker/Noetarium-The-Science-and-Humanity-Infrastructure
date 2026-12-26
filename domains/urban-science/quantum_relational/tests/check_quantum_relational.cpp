#include <calx/verification/check.hpp>
#include <urban/quantum_relational/open_quantum_city.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace urban::quantum_relational;
  calx::verification::Suite s;

  // 1. Open-quantum Lindblad urban catalysis with non-commuting policies [H_A, H_B] != 0 and dephasing.
  const CMat rho0 = {{Complex(0.5, 0.0), Complex(0.5, 0.0)}, {Complex(0.5, 0.0), Complex(0.5, 0.0)}};
  const CMat H_A = {{Complex(0.5, 0.0), Complex(0.0, 0.0)}, {Complex(0.0, 0.0), Complex(-0.5, 0.0)}};  // sigma_z / 2
  const CMat H_B = {{Complex(0.0, 0.0), Complex(0.4, 0.0)}, {Complex(0.4, 0.0), Complex(0.0, 0.0)}};   // 0.4 * sigma_x
  const CMat L_deph = {{Complex(1.0, 0.0), Complex(0.0, 0.0)}, {Complex(0.0, 0.0), Complex(-1.0, 0.0)}};  // sigma_z

  const auto oq = simulate_lindblad_city(rho0, H_A, H_B, {L_deph}, {0.35}, 0.02, 120);
  s.check("lindblad_trace_preserved", oq.trace_drift, 1e-11);
  s.check("lindblad_hermiticity_preserved", oq.hermiticity_drift, 1e-11);
  s.require("lindblad_commercial_decoherence_reduces_purity", oq.final_purity < oq.initial_purity - 0.1);
  s.require("urban_policies_noncommuting", oq.policy_commutator_norm > 0.5);

  // 2. Liouvillian Exceptional-Point square-root Puiseux splitting (slope 0.5 vs diabolic 1.0).
  const auto ep = audit_liouvillian_ep(1.0, 1e-2, 1e-8);
  s.check("liouvillian_ep_puiseux_slope_half", std::fabs(ep.puiseux_slope - 0.5), 1e-12);
  s.check("liouvillian_diabolic_slope_one", std::fabs(ep.diabolic_slope - 1.0), 1e-12);

  // 3. Full Four-Formalism City Compiler lifting Spin Foam + LRG + Open-Quantum into MCF-IR^inf & E3(E).
  urban::spin_foam::StreetSpinFoam plaza;
  plaza.junctions = {"A", "B", "C"};
  plaza.segments = {
      {0, 1, 120.0, 40.0, 0.6, 0.4, 1.0},
      {1, 2, 120.0, 40.0, 0.5, 0.6, 1.0},
      {2, 0, 120.0, 40.0, 0.7, 0.5, 1.0},
  };
  plaza.blocks = {{{{0, +1}, {1, +1}, {2, +1}}, 1.0}};
  const auto circ = urban::spin_foam::audit_street_circulation(plaza);

  const std::vector<std::vector<double>> adj = {
      {0, 4, 4, 0.2, 0, 0},
      {4, 0, 4, 0, 0, 0},
      {4, 4, 0, 0, 0, 0},
      {0.2, 0, 0, 0, 4, 4},
      {0, 0, 0, 4, 0, 4},
      {0, 0, 0, 4, 4, 0},
  };
  const std::vector<std::vector<double>> uses = {
      {40, 10, 5}, {35, 12, 8}, {38, 11, 6},
      {6, 15, 39}, {8, 18, 34}, {5, 14, 41},
  };
  const auto urg = urban::renormalization::analyze_urban_lrg(adj, uses, 2);

  const auto comp = compile_city_to_four_formalisms("living_city_metropolis", circ, urg, oq, ep);
  s.require("city_classified_E3_transfinite",
            comp.chomsky.tier == phainein::rosetta::ExtendedChomskyTier::E3_OpenTransFinite);
  s.check("city_mcf_lossless_4lang_decode", comp.mcf_max_decode_error, 1e-15);
  s.require("city_mcf_17_of_17_dynamic_sound", comp.mcf_dynamic_sound_drivers == 17);
  s.require("city_pure_lang_hub_amplifies_loss", comp.hub_amplification_via_lang > 0.01);

  return s.done();
}
