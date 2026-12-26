#include <calx/verification/check.hpp>
#include <phainein/rosetta/generativity_four.hpp>

#include <cmath>
#include <complex>
#include <vector>

int main() {
  using namespace phainein;
  using namespace phainein::rosetta;
  calx::verification::Suite s;

  // 1. Exact CRT mod-30030 reconstruction across primes {2,3,5,7,11,13}.
  for (std::int64_t x : {0LL, 1LL, 42LL, 210LL, 783LL, 12345LL, 30029LL}) {
    const auto sig = CRTSignature::from_integer(x);
    s.require("crt_exact_" + std::to_string(x), sig.reconstruct_mod_30030() == x);
  }
  // Profinite separation: 0 and 210 collide mod {2,3,5,7} yet separate at prime 11.
  const auto sig0 = CRTSignature::from_integer(0);
  const auto sig210 = CRTSignature::from_integer(210);
  s.require("profinite_210_collides_2357",
            sig0.residues[0] == sig210.residues[0] && sig0.residues[1] == sig210.residues[1] &&
            sig0.residues[2] == sig210.residues[2] && sig0.residues[3] == sig210.residues[3]);
  s.require("profinite_210_separates_mod11", sig0.residues[4] != sig210.residues[4]);

  // 2. Live semantic extraction from a frustrated triangular ManifestComplex.
  ir::ManifestComplex tri;
  tri.name = "frustrated_urban_triangle";
  for (int i = 0; i < 3; ++i) {
    ir::Occasion oc;
    oc.id = "v" + std::to_string(i);
    oc.time = static_cast<double>(i);
    tri.add_occasion(std::move(oc));
  }
  auto add_e = [&](const std::string& id, std::size_t u, std::size_t v, double phase) {
    ir::WorldlineEdge e;
    e.id = id;
    e.tail = u;
    e.head = v;
    e.weight = 1.0;
    e.transport_phase = phase;
    tri.add_edge(std::move(e));
  };
  add_e("e01", 0, 1, 0.7);
  add_e("e12", 1, 2, 0.9);
  add_e("e20", 2, 0, 1.1);
  ir::RelationalFace f0;
  f0.id = "f0";
  f0.base = 0;
  f0.boundary = {{0, +1}, {1, +1}, {2, +1}};
  f0.coupling_weight = 1.0;
  tri.attach_face(std::move(f0));
  const auto cx_ir = extract_from_manifest_complex(tri, {1.2, 0.4, -0.6});
  s.require("extract_complex_nonzero_holonomy", cx_ir.fibers[1] > 0.1);
  s.require("extract_complex_nonzero_grad", cx_ir.fibers[0] > 0.0);
  s.require("extract_complex_nonzero_fish", cx_ir.fibers[6] > 0.0);

  // 3. Live quantum fiber extraction from a coherent qubit vs maximally mixed qubit.
  using C = std::complex<double>;
  const std::vector<std::vector<C>> plus_rho = {{C(0.5, 0.0), C(0.5, 0.0)}, {C(0.5, 0.0), C(0.5, 0.0)}};
  const std::vector<std::vector<C>> mixed_rho = {{C(0.5, 0.0), C(0.0, 0.0)}, {C(0.0, 0.0), C(0.5, 0.0)}};
  const auto q_plus = extract_quantum_fibers(plus_rho, 0.8);
  const auto q_mixed = extract_quantum_fibers(mixed_rho, 0.0);
  s.check("quantum_plus_coherence_is_1", std::fabs(q_plus[11] - 1.0), 1e-12);
  s.check("quantum_plus_linear_entropy_is_0", std::fabs(q_plus[12]), 1e-12);
  s.check("quantum_mixed_coherence_is_0", std::fabs(q_mixed[11]), 1e-12);
  s.check("quantum_mixed_linear_entropy_is_half", std::fabs(q_mixed[12] - 0.5), 1e-12);

  // 4. Artin B3 Yang-Baxter identity B1 B2 B1 == B2 B1 B2 and non-commutativity B1 B2 != B2 B1.
  const auto b121 = evaluate_artin_b3_word({1, 2, 1});
  const auto b212 = evaluate_artin_b3_word({2, 1, 2});
  s.require("artin_b3_yang_baxter", b121.matrix == b212.matrix);
  const auto b12 = evaluate_artin_b3_word({1, 2});
  const auto b21 = evaluate_artin_b3_word({2, 1});
  s.require("artin_b3_noncommutative", b12.matrix != b21.matrix);
  s.require("artin_b3_order_sensitivity_positive", b12.order_sensitivity > 0.5);

  // 5. LossManifest-certified compilers, star-hub non-hub amplification, and triangle 2-cocycle.
  const InfFiberVec rich = {0.85, 0.90, 0.88, 0.78, 0.82, 0.72, 0.84, 0.76, 0.80, 0.75,
                            0.90, 0.92, 0.86, 0.74, 0.91, 0.87, 0.89};
  const auto c_1to4 = compile_direct(UniversalLang::L1_Field, UniversalLang::L4_Spec, rich);
  const auto c_1via2to4 =
      compile_via_hub(UniversalLang::L1_Field, UniversalLang::L2_Lang, UniversalLang::L4_Spec, rich);
  s.require("hub_amplifies_loss", c_1via2to4.non_hub_amplification > 0.05);
  s.require("manifest_records_lost_fibers", !c_1to4.manifest.lost.empty() && !c_1to4.manifest.reversible);
  const double coc =
      triangle_2_cocycle(UniversalLang::L1_Field, UniversalLang::L2_Lang, UniversalLang::L4_Spec, rich);
  s.require("triangle_2_cocycle_nonzero", coc > 0.02);

  // IndPro MCF-IR achieves exact lossless decode across all 4 universal formalisms.
  const auto ir_state = encode_mcf("rich_17", rich, 12345);
  for (int li = 0; li < 4; ++li) {
    const auto L = static_cast<UniversalLang>(li);
    const auto nat = project_lang(L, rich);
    const auto dec = decode_mcf(L, ir_state);
    s.check("mcf_lossless_lang_" + std::to_string(li), dist_sq(nat, dec), 1e-15);
  }

  // 6. Open Background-Independent Language (L2^open): all-6 mutation, non-Abelian commutator, clock invariance.
  const OpenLangState s0{1.0, 2.0, 1.0, 0.0, 1.0, 1.0, 0.0};
  const auto open_rep = audit_open_language(s0, 1.0, 2.0, 0.25);
  s.require("open_lang_all_6_mutated", open_rep.mutated_components == 6);
  s.require("open_lang_nonabelian_commutator", open_rep.commutator_norm > 1.0);
  s.check("open_lang_clock_reparam_invariant", open_rep.clock_reparam_error, 1e-15);
  s.require("open_lang_clock_order_preserved", open_rep.clock_order_preserved);

  // Dynamic parse-compile naturality: pure L2_Lang breaks foreign fibers, whereas 17-fiber MCF-IR is 17/17 sound.
  const auto nat_l2 = audit_dynamic_naturality(lang_mask(UniversalLang::L2_Lang), rich);
  InfFiberVec all_ones{};
  all_ones.fill(1.0);
  const auto nat_mcf = audit_dynamic_naturality(all_ones, rich);
  s.require("dynamic_l2_breaks_foreign_drivers", nat_l2.broken_drivers > 0);
  s.require("dynamic_mcf_17_of_17_sound", nat_mcf.sound_drivers == 17 && nat_mcf.broken_drivers == 0);
  s.check("dynamic_mcf_zero_commutator", nat_mcf.max_commutator_sq, 1e-15);

  // 7. Trans-Cardinality UV->IR RG Conservation & 8-Tier Extended Chomsky strict nesting.
  const std::vector<double> modes(16, 1.0);
  const auto rg_rep = run_uv_ir_rg_flow(modes, 2, 0.5, 16);
  s.check("rg_total_energy_conservation", rg_rep.max_conservation_error, 1e-13);
  s.require("rg_uv_exported_to_env", rg_rep.exported_env_energy > 13.99);
  s.require("gft_condensate_emergence", rg_rep.gft_condensate_growth > 10.0);

  const std::array<GenerativityProfile, 8> ladder = {{
      {false, false, false, false, false, false, false},  // Type 3
      {true,  false, false, false, false, false, false},  // Type 2
      {true,  true,  false, false, false, false, false},  // Type 2.5
      {true,  true,  true,  false, false, false, false},  // Type 1
      {true,  true,  true,  true,  false, false, false},  // Type 0
      {true,  true,  true,  true,  true,  false, false},  // E1
      {true,  true,  true,  true,  true,  true,  false},  // E2(E)
      {true,  true,  true,  true,  true,  true,  true},   // E3(E)
  }};
  for (int r = 0; r < 8; ++r) {
    const auto cls = classify_extended_chomsky(ladder[static_cast<std::size_t>(r)]);
    s.require("extended_chomsky_rank_" + std::to_string(r), cls.rank == r && !cls.separation_witness.empty());
  }

  return s.done();
}
