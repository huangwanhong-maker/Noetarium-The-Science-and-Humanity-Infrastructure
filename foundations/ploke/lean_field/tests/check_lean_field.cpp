// Comprehensive pure C++20 deterministic verification suite for ploke::lean_field (ADR 0219):
//   (1) cic_kernel.hpp          -- Core CIC kernel, beta-delta-iota normalization, macros, Lean 4 emitter
//   (2) gft_fock_compiler.hpp   -- Cuntz-Toeplitz F_ns, Non-Weyl F_sym, Colored GFT, SDE & Ward-Takahashi, Causal Poset
//   (3) field_diagnostics.hpp   -- Int128 SNF, Hodge Laplacians, Sheaf Cohomology, Forman & Bakry-Emery, Squier H_3, Basins, Kreiss
//   (4) rg_evolution.hpp        -- Connes-Kreimer Hopf & Birkhoff, Wilsonian RG, Sector Jumps, Maas Flow, Physical Bottlenecks
//   (5) cw_grammar_bridge.hpp   -- Lean <-> CW-AGG Bridge, Protected Forman-Morse 70->6 Homotopy, Expressivity Hierarchy
//   (6) ecosystem_evolution.hpp -- Legal S_3 Holonomy, Defeasible Lens, O/R/M Boundaries, Bio/Digital Bow-Tie & SemVer H^1

#include <ploke/lean_field.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <set>
#include <string>
#include <vector>

using namespace ploke::lean_field;

int main() {
  calx::verification::Suite s;

  // =========================================================================
  // (1) cic_kernel.hpp
  // =========================================================================

  // 1. Universe hierarchy Sort u : Sort (u+1) and impredicative Prop Pi-formation (imax).
  {
    const LeanEnv empty_env;
    const auto r0 = infer_type(empty_env, mk_sort(0U));
    const auto r2 = infer_type(empty_env, mk_sort(2U));
    // (A : Type 1) -> Prop : Sort (imax 3 1)? Wait: Prop : Sort 1, Type 1 = Sort 2 : Sort 3.
    // Specifically (x : Sort 2) -> Prop has domain in Sort 3 and codomain Prop (type Sort 1),
    // while (x : Type 0) -> (p : Prop) -> p lives in Prop = Sort 0!
    ExprPtr impred = mk_pi("A", mk_type(1U), mk_pi("P", mk_prop(), mk_var(0U)));
    const auto r_impred = infer_type(empty_env, impred);
    const bool ok = r0.ok && r0.inferred_type->kind == ExprKind::Sort && r0.inferred_type->level == 1U &&
                    r2.ok && r2.inferred_type->kind == ExprKind::Sort && r2.inferred_type->level == 3U &&
                    r_impred.ok && r_impred.inferred_type->kind == ExprKind::Sort &&
                    r_impred.inferred_type->level == 0U &&
                    universe_imax(3U, 0U) == 0U && universe_imax(3U, 2U) == 3U;
    s.require("CIC universe hierarchy Sort u : Sort(u+1) and impredicative imax(u, 0) == 0", ok);
  }

  // 2. Capture-avoiding de Bruijn shift, subst, and alpha-invariant equality.
  {
    // (fun x : Nat => fun y : Nat => x) applied to free Var(0) must produce (fun y : Nat => Var(1))
    ExprPtr N = mk_ind("Nat");
    ExprPtr k_comb = mk_lam("x", N, mk_lam("y", N, mk_var(1U)));
    ExprPtr k_alpha = mk_lam("a", N, mk_lam("b", N, mk_var(1U)));
    ExprPtr sub = subst(k_comb->b, 0U, mk_var(0U));
    ExprPtr expected = mk_lam("y", N, mk_var(1U));
    s.require("Capture-avoiding de Bruijn subst and alpha-invariant structural equality",
              expr_equal(k_comb, k_alpha) && expr_equal(sub, expected));
  }

  // 3. Standard prelude admits Bool, Nat, Eq, id, Nat.add, Eq.symm, Eq.trans with zero rejections.
  LeanEnv env = make_standard_prelude_env();
  s.require("Standard CIC prelude admits all inductives & theorems with zero rejections",
            env.inds.size() == 3U && env.consts.size() == 4U && env.rejected_count == 0U &&
                env.macros.size() == 1U);

  // 4. Exact beta-delta-iota normalization of Nat.add 2 3 == 5.
  {
    ExprPtr add_2_3 = mk_apps(mk_const("Nat.add"), {mk_nat_literal(2U), mk_nat_literal(3U)});
    NormStats st;
    ExprPtr nf = normalize(env, add_2_3, 10000U, &st);
    const auto val = extract_nat_literal(nf);
    s.require("Exact beta-delta-iota normalization reduces Nat.add 2 3 to 5",
              val.has_value() && *val == 5U && !st.fuel_exhausted &&
                  st.beta_steps > 0U && st.delta_steps > 0U && st.iota_steps > 0U);
  }

  // 5. Dependent CIC conversion typechecks Eq.refl Nat 5 : Eq Nat (Nat.add 2 3) 5.
  {
    ExprPtr add_2_3 = mk_apps(mk_const("Nat.add"), {mk_nat_literal(2U), mk_nat_literal(3U)});
    ExprPtr eq_ty = mk_apps(mk_ind("Eq"), {mk_ind("Nat"), add_2_3, mk_nat_literal(5U)});
    ExprPtr proof = mk_apps(mk_ctor("Eq", "refl", 0U), {mk_ind("Nat"), mk_nat_literal(5U)});
    const auto chk = typecheck(env, proof, eq_ty);
    s.require("Dependent typecheck proves Eq.refl Nat 5 : Eq Nat (Nat.add 2 3) 5", chk.ok);
  }

  // 6. Iota reduction of Eq.symm on Eq.refl and eta-conversion (fun x => succ x) == succ.
  {
    ExprPtr n3 = mk_nat_literal(3U);
    ExprPtr refl3 = mk_apps(mk_ctor("Eq", "refl", 0U), {mk_ind("Nat"), n3});
    ExprPtr symm_refl = mk_apps(mk_const("Eq.symm"), {mk_ind("Nat"), n3, n3, refl3});
    ExprPtr nf_symm = normalize(env, symm_refl);
    ExprPtr eta_lam = mk_lam("x", mk_ind("Nat"), mk_app(mk_ctor("Nat", "succ", 1U), mk_var(0U)));
    const bool eta_ok = def_eq(env, eta_lam, mk_ctor("Nat", "succ", 1U));
    s.require("Eq.symm (Eq.refl 3) iota-reduces to Eq.refl 3 and eta-equality holds",
              expr_equal(nf_symm, refl3) && eta_ok);
  }

  // 7. Soundness guard rejects ill-typed declarations without corrupting kernel store X_t.
  {
    const std::size_t consts_before = env.consts.size();
    ConstDecl bad_type_decl;
    bad_type_decl.name = "bogus_bool_as_nat";
    bad_type_decl.type = mk_ind("Nat");
    bad_type_decl.value = mk_ctor("Bool", "true", 1U);
    const auto r1 = admit_decl(env, bad_type_decl);

    ConstDecl bad_eq_decl;
    bad_eq_decl.name = "bogus_2_eq_3";
    bad_eq_decl.is_theorem = true;
    bad_eq_decl.type = mk_apps(mk_ind("Eq"), {mk_ind("Nat"), mk_nat_literal(2U), mk_nat_literal(3U)});
    bad_eq_decl.value = mk_apps(mk_ctor("Eq", "refl", 0U), {mk_ind("Nat"), mk_nat_literal(2U)});
    const auto r2 = admit_decl(env, bad_eq_decl);

    s.require("Kernel soundness guard rejects ill-typed & false proof terms leaving X_t intact",
              !r1.ok && !r2.ok && env.consts.size() == consts_before && env.rejected_count == 2U &&
                  env.rejected.size() == 2U);
  }

  // 8. Evolving surface macro environment G_t -> G_{t+1}: macro double(x) elaborates and verifies.
  {
    MacroRule dbl;
    dbl.name = "surface_double";
    dbl.pattern_head = "double";
    dbl.arity = 1U;
    dbl.expander = [](const std::vector<ExprPtr>& args) -> ExprPtr {
      return mk_apps(mk_const("Nat.add"), {args[0], args[0]});
    };
    dbl.lean4_syntax_decl = "macro \"double(\" x:term \")\" : term => `(Nat.add $x $x)";
    register_macro(env, std::move(dbl));

    const SurfaceExpr sx = SurfaceExpr::from_macro("double", {SurfaceExpr::from_core(mk_nat_literal(3U))});
    const auto elab = elaborate(env, sx);
    const ExprPtr nf = elab.has_value() ? normalize(env, *elab) : nullptr;
    const auto val = extract_nat_literal(nf);
    const ExprPtr eq_ty = mk_apps(mk_ind("Eq"), {mk_ind("Nat"), *elab, mk_nat_literal(6U)});
    const auto chk = typecheck(env, mk_apps(mk_ctor("Eq", "refl", 0U), {mk_ind("Nat"), mk_nat_literal(6U)}), eq_ty);
    s.require("Evolving macro G_t -> G_{t+1} elaborates double(3) to 6 and passes kernel check",
              elab.has_value() && val.has_value() && *val == 6U && chk.ok);
  }

  // 9. Deterministic Lean 4 source emitter output check.
  {
    const std::string src1 = emit_lean4_env(env, "TestPrelude");
    const std::string src2 = emit_lean4_env(env, "TestPrelude");
    const bool ok = (src1 == src2) &&
                    src1.find("inductive Nat") != std::string::npos &&
                    src1.find("def Nat.add") != std::string::npos &&
                    src1.find("theorem Eq.symm") != std::string::npos &&
                    src1.find("macro") != std::string::npos;
    s.require("Deterministic Lean 4 emitter renders inductives, defs, theorems, and macros", ok);
  }

  // =========================================================================
  // (2) gft_fock_compiler.hpp
  // =========================================================================

  // 10. Nonsymmetric Fock space F_ns: exact Cuntz-Toeplitz partial isometries & resolution.
  const NonsymFockSpace fock_ns = build_cuntz_toeplitz(3U, 3U);
  s.check("Cuntz-Toeplitz isometry error max ||S_a* S_b - delta_ab I||", fock_ns.isometry_max_err, 1e-14);
  s.check("Cuntz-Toeplitz resolution error ||sum S_a S_a* + P_vac - I||", fock_ns.cuntz_resolution_err, 1e-14);

  // 11. Valid-term orthogonal projector P_valid compiled from LeanEnv with zero decoy leakage.
  {
    std::vector<std::vector<std::size_t>> valid_words;
    std::set<std::vector<std::size_t>> valid_set;
    for (const auto& [cname, decl] : env.consts) {
      (void)cname;
      auto w = encode_expr_prefix_word(decl.type, 3U, 3U);
      valid_words.push_back(w);
      valid_set.insert(w);
    }
    std::vector<std::vector<std::size_t>> decoys;
    for (const auto& w : fock_ns.words) {
      if (!w.empty() && valid_set.count(w) == 0U) decoys.push_back(w);
      if (decoys.size() >= 8U) break;
    }
    const auto prep = build_valid_term_projector(fock_ns, valid_words, decoys);
    s.require("Valid-term projector P_valid is exact orthogonal projector with zero decoy leakage",
              prep.valid_count >= 1U && prep.decoy_count == 8U &&
                  prep.idempotence_err < 1e-14 && prep.self_adjoint_err < 1e-14 &&
                  std::fabs(prep.min_valid_overlap - 1.0) < 1e-14 &&
                  prep.max_decoy_leakage == 0.0);
  }

  // 12 & 13 & 14. Bosonic multiplicity Fock space F_sym: CCR, Doi-Peliti, Non-Weyl P_0^(M) & KMS.
  {
    const auto b3 = analyze_bosonic_fock_non_weyl(10U, 3U, 2.5);
    const auto b4 = analyze_bosonic_fock_non_weyl(16U, 4U, 2.5);
    s.check("Bosonic CCR [a, a^dag] = I interior residual", b3.ccr_interior_err, 1e-14);
    s.check("Doi-Peliti vs canonical normal-ordered moment equivalence", b3.doi_peliti_equiv_err, 1e-13);
    s.check("Non-Weyl P_0^(M) exact alternating binomial obstruction err",
            std::max(b3.max_binomial_err, b4.max_binomial_err), 1e-11);
    s.require("Non-Weyl obstruction signs (-1)^3 = -1, (-1)^4 = +1 and KMS > 0 vs kernel == 0",
              std::fabs(b3.obstruction_at_M_plus_1 - (-1.0)) < 1e-12 &&
                  std::fabs(b3.diag_P0_M[5] - (-4.0)) < 1e-12 &&
                  std::fabs(b4.obstruction_at_M_plus_1 - 1.0) < 1e-12 &&
                  b4.kms_analytic_error > 0.08 && b4.kms_truncation_diff < 1e-12 &&
                  b4.kernel_soundness_error == 0.0);
  }

  // 15 & 16. Colored GFT action Ward-Takahashi invariance vs symmetry-breaking defect.
  const ColoredGftAction gft_act = compile_lean_to_gft_action(env, 0.3);
  {
    std::vector<double> px(gft_act.n_colors), py(gft_act.n_colors);
    for (std::size_t i = 0U; i < gft_act.n_colors; ++i) {
      px[i] = 0.5 + 0.17 * static_cast<double>(i);
      py[i] = -0.4 + 0.23 * static_cast<double>(i);
    }
    const auto ev_valid = evaluate_gft_action(gft_act, px, py);
    s.check("Colored GFT Ward-Takahashi type-preservation residual (valid kernel)",
            ev_valid.ward_residual, 1e-14);

    // Inject deliberate subject-reduction-violating defect vertex (Delta q = +2 != 0).
    ColoredGftAction gft_defect = gft_act;
    GftVertex bad_v;
    bad_v.rule_name = "unsound_type_leak";
    bad_v.coupling = 0.5;
    bad_v.colors = {0U, 1U, 2U, 2U};
    bad_v.signs = {+1, +1, +1, -1};  // Delta q = +2
    bad_v.symmetry_factor = 1.0;
    gft_defect.vertices.push_back(bad_v);
    const auto ev_defect = evaluate_gft_action(gft_defect, px, py);
    s.require("Deliberate symmetry-breaking GFT defect triggers strictly positive Ward residual",
              bad_v.charge_imbalance(gft_defect.type_charges) == 2 && ev_defect.ward_residual > 0.05);
  }

  // 17. Exact discrete Feynman-graph partition sum Z(beta) & thermodynamic derivative check.
  {
    const std::vector<ProofFeynmanGraph> graphs = {
        {"tree_ref", 1.0, 1U, 1.2, 2U, 0U},
        {"bubble_1loop", 1.0, 2U, 2.5, 2U, 1U},
        {"melon_2loop", 1.0, 6U, 3.8, 4U, 2U},
    };
    const double beta = 1.4;
    const auto z0 = compute_partition_sum(graphs, beta);
    const double h = 1e-6;
    const auto zp = compute_partition_sum(graphs, beta + h);
    const auto zm = compute_partition_sum(graphs, beta - h);
    const double dlogZ_dbeta = -(zp.log_Z - zm.log_Z) / (2.0 * h);
    s.check("GFT partition sum identity |-d(ln Z)/dbeta - <S>_beta|",
            std::fabs(dlogZ_dbeta - z0.mean_action), 1e-9);
  }

  // 18. Exact Schwinger-Dyson hierarchy (1-pt, 2-pt, 4-pt) via composite Gauss-Legendre.
  {
    const auto sde = verify_schwinger_dyson_1d(1.3, 0.7, 0.45, 1.25);
    const double max_sde = std::max({sde.sde_1pt_residual, sde.sde_2pt_residual, sde.sde_4pt_residual});
    s.check("Schwinger-Dyson 1-pt, 2-pt, and 4-pt generating-functional residual", max_sde, 1e-13);
  }

  // 19. Compiled ProofTwoComplex (d1 * d2 == 0) & Lorentzian causal-set poset.
  {
    const ProofTwoComplex K_env = compile_lean_to_proof_complex(env);
    const std::int64_t bsq = verify_boundary_squared_zero(K_env);

    // Diamond causal poset: 0 -> {1, 2} -> 3, plus independent spacelike event 4.
    const std::vector<CausalEvent> evs = {
        {0U, "axiom_base", {}, 1.0},
        {1U, "lemma_left", {0U}, 1.5},
        {2U, "lemma_right", {0U}, 1.5},
        {3U, "main_thm", {1U, 2U}, 2.0},
        {4U, "spacelike_branch", {}, 1.0},
    };
    const auto cpos = analyze_causal_poset(evs);
    const auto diamond = alexandrov_interval(cpos, 0U, 3U);
    s.require("Compiled Lean proof 2-complex has d1*d2==0 and causal poset detects diamond & spacelike pairs",
              bsq == 0 && K_env.faces.size() == env.consts.size() &&
                  cpos.is_strict_partial_order && diamond.size() == 2U &&
                  cpos.longest_chain_proper_time == 3U && cpos.spacelike_pair_count == 5U &&
                  cpos.lightcone_reachability_fraction == 0.5 &&
                  std::fabs(cpos.timeless_global_action - 7.0) < 1e-14);
  }

  // =========================================================================
  // (3) field_diagnostics.hpp
  // =========================================================================

  // 20. Pure ISO C++20 Int128 exact arithmetic verification.
  {
    const Int128 big_a(static_cast<std::int64_t>(1000000000000LL));  // 1e12
    const Int128 big_b(static_cast<std::int64_t>(-7000000000000LL)); // -7e12
    const Int128 prod = big_a * big_b;                               // -7e24 (> 2^64!)
    const Int128 div_d(static_cast<std::int64_t>(123456789LL));
    const Int128 q = prod / div_d;
    const Int128 r = prod % div_d;
    const Int128 recon = q * div_d + r;
    s.require("Pure ISO C++20 Int128 exact 128-bit multiplication and division-remainder identity",
              recon == prod && prod.neg && prod.mag.hi > 0U && r.abs() < div_d.abs());
  }

  // 21. Exact 128-bit SNF on triangulated 6-vertex RP^2: beta=(1,0,0), Tor(H_1)={2}.
  const ProofTwoComplex rp2 = make_rp2_triangulated_complex();
  {
    const auto h = compute_integral_homology(rp2);
    s.require("128-bit SNF on triangulated RP^2 yields beta=(1,0,0), Tor(H_1)=Z/2Z, chi=1",
              h.boundary_sq_err == 0 && h.beta_0 == 1U && h.beta_1 == 0U && h.beta_2 == 0U &&
                  h.torsion_h1 == std::vector<std::int64_t>{2} && h.euler_cells == 1 &&
                  h.euler_betti == 1);
  }

  // 22. Exact 128-bit SNF on Moore M(Z/3Z, 1) and Torus T^2.
  const ProofTwoComplex torus = make_torus_complex();
  {
    const auto hm3 = compute_integral_homology(make_moore_z_mod_p_complex(3));
    const auto ht2 = compute_integral_homology(torus);
    s.require("128-bit SNF detects Z/3Z torsion on Moore space and beta=(1,2,1) on Torus T^2",
              hm3.torsion_h1 == std::vector<std::int64_t>{3} && hm3.beta_0 == 1U && hm3.beta_1 == 0U &&
                  ht2.boundary_sq_err == 0 && ht2.beta_0 == 1U && ht2.beta_1 == 2U &&
                  ht2.beta_2 == 1U && ht2.torsion_h1.empty());
  }

  // 23. Discrete Hodge Laplacians L_0, L_1, L_2 on Torus T^2 via Jacobi eigensolver.
  {
    const auto hodge = compute_hodge_laplacians(torus);
    s.require("Discrete Hodge Laplacians on T^2 match Betti numbers dim ker(L_0,L_1,L_2)=(1,2,1)",
              hodge.dim_ker_L0 == 1U && hodge.dim_ker_L1 == 2U && hodge.dim_ker_L2 == 1U &&
                  hodge.gap_L0 > 0.1 && hodge.gap_L1 > 0.1 && hodge.gap_L2 > 0.1);
  }

  // 24 & 25. Cellular sheaf cohomology: flat diamond vs twisted coercion cycle C_5.
  {
    const auto flat = analyze_cellular_sheaf(make_coercion_cycle_sheaf(4U, 0.0));
    const std::size_t N_cyc = 5U;
    const double theta = 1.2;
    const auto twisted = analyze_cellular_sheaf(make_coercion_cycle_sheaf(N_cyc, theta));
    const double exact_lmin = 2.0 * (1.0 - std::cos(theta / static_cast<double>(N_cyc)));
    s.require("Flat coercion diamond gives dim H^0 = 2, lambda_min = 0, unfrustrated",
              flat.dim_H0 == 2U && flat.dim_H1 == 2U && flat.lambda_min < 1e-13 && !flat.frustrated);
    s.check("Twisted coercion cycle C_5 exact sheaf frustration eigenvalue |lambda_min - 2(1-cos(theta/N))|",
            std::fabs(twisted.lambda_min - exact_lmin), 1e-13);
    s.require("Twisted coercion cycle C_5 is frustrated with dim H^0 = 0",
              twisted.dim_H0 == 0U && twisted.frustrated);
  }

  // 26. 2-complex Forman-Ricci curvature distinguishes bottleneck bridge (-4) from dense K_4 core (+4).
  {
    ProofTwoComplex dumb;
    for (std::size_t i = 0U; i < 8U; ++i) dumb.add_vertex("v" + std::to_string(i));
    std::map<std::pair<std::size_t, std::size_t>, std::size_t> emap;
    auto add_k4 = [&](std::size_t base) {
      for (std::size_t i = 0U; i < 4U; ++i)
        for (std::size_t j = i + 1U; j < 4U; ++j)
          emap[{base + i, base + j}] = dumb.add_edge(base + i, base + j);
      const std::size_t tris[4][3] = {{0, 1, 2}, {0, 1, 3}, {0, 2, 3}, {1, 2, 3}};
      for (const auto& t : tris) {
        dumb.add_face("tri", {{emap.at({base + t[0], base + t[1]}), 1},
                              {emap.at({base + t[1], base + t[2]}), 1},
                              {emap.at({base + t[0], base + t[2]}), -1}});
      }
    };
    add_k4(0U);
    add_k4(4U);
    const std::size_t e_bridge = dumb.add_edge(3U, 4U, "bridge_lemma");
    const auto fr = compute_forman_ricci_2complex(dumb);
    s.require("Forman-Ricci flags bottleneck bridge F=-4 < 0 vs dense K_4 core F=+4 > 0",
              std::fabs(fr.edge_curvatures[e_bridge] - (-4.0)) < 1e-12 &&
                  std::fabs(fr.max_curvature - 4.0) < 1e-12 &&
                  fr.bottleneck_edges.size() == 1U && fr.bottleneck_edges[0] == e_bridge);
  }

  // 27. Exact discrete Bakry-Emery curvature on K_5 (+3.5), interior P_7 (0.0), and star S_6 center (-1.5).
  {
    RectMatrix k5(5U, std::vector<double>(5U, 1.0));
    for (std::size_t i = 0U; i < 5U; ++i) k5[i][i] = 0.0;
    const auto be_k5 = compute_bakry_emery_curvature(k5);

    RectMatrix p7(7U, std::vector<double>(7U, 0.0));
    for (std::size_t i = 0U; i < 6U; ++i) p7[i][i + 1U] = p7[i + 1U][i] = 1.0;
    const auto be_p7 = compute_bakry_emery_curvature(p7);

    RectMatrix s6(7U, std::vector<double>(7U, 0.0));
    for (std::size_t i = 1U; i < 7U; ++i) s6[0][i] = s6[i][0] = 1.0;
    const auto be_s6 = compute_bakry_emery_curvature(s6);

    const double err = std::max({std::fabs(be_k5[0] - 3.5), std::fabs(be_p7[3] - 0.0),
                                 std::fabs(be_s6[0] - (-1.5))});
    s.check("Discrete Bakry-Emery curvature exact values on K_5 (3.5), P_7 (0), S_6 (-1.5)", err, 1e-12);
  }

  // 28. Squier-Anick H_3 homotopy resolution: convergent FDT vs non-FDT (dim H_3^(k) = k - 1).
  {
    const auto fdt = analyze_squier_resolution(make_fdt_convergent_resolution());
    const auto sq1 = analyze_squier_resolution(make_squier_non_fdt_resolution(1U));
    const auto sq5 = analyze_squier_resolution(make_squier_non_fdt_resolution(5U));
    const auto sq8 = analyze_squier_resolution(make_squier_non_fdt_resolution(8U));
    s.require("Squier-Anick H_3 separates FDT (dim H_2=H_3=0) from non-FDT (dim H_3^(k)=k-1)",
              fdt.fdt_compatible && fdt.dim_H2 == 0U && fdt.dim_H3 == 0U &&
                  sq1.d1_d2_max_err == 0 && sq1.d2_d3_max_err == 0 && sq1.dim_H3 == 0U &&
                  sq5.d2_d3_max_err == 0 && sq5.dim_H3 == 4U && !sq5.fdt_compatible &&
                  sq8.d2_d3_max_err == 0 && sq8.dim_H3 == 7U);
  }

  // 29. Free-energy proof-basin solver: F = <S> - T H exact & wide-basin mutation-survival gain.
  {
    const std::vector<ProofCandidate> cands = {
        {"brittle_geodesic", 2.0, 1.0, 0.15},
        {"robust_wide_basin", 3.5, 40.0, 0.90},
        {"redundant_medium", 5.0, 10.0, 0.75},
    };
    const auto basin = solve_proof_basin_free_energy(cands, 1.0);
    s.check("Free-energy identity |(<S> - T H) - (-T ln Z_T)|", basin.free_energy_identity_err, 1e-14);
    s.require("Finite-T wide proof basin beats brittle tropical geodesic in mutation survival",
              std::fabs(basin.tropical_survival_prob - 0.15) < 1e-12 &&
                  basin.finite_T_survival_prob > 0.75 && basin.mutation_survival_gain > 0.60);
  }

  // 30. Linear-response susceptibility (FDT) & correlation length.
  {
    const auto lr = analyze_linear_response({1.0, 2.2, 3.5, 4.8}, {0.0, 1.0, 2.5, 4.0},
                                            0.35, 1.2, 0.5, 0.5);
    s.check("Linear-response fluctuation-dissipation |beta Var(O) - d<O>/dlambda|", lr.fdt_err, 1e-8);
    s.check("Correlation length exact 1 / sqrt(gap + m^2) == 1.0",
            std::fabs(lr.correlation_length_field - 1.0), 1e-14);
  }

  // 31. Pitchfork proof-attractor bifurcation across mu < 0 -> mu > 0.
  {
    const auto pre = analyze_pitchfork_bifurcation(-0.5);
    const auto post = analyze_pitchfork_bifurcation(0.64);
    s.require("Pitchfork bifurcation transitions from 1 stable attractor to 2 symmetric attractors",
              pre.stable_attractor_count == 1U && post.stable_attractor_count == 2U &&
                  post.fixed_points.size() == 3U && std::fabs(post.fixed_points[2] - 0.8) < 1e-14 &&
                  std::fabs(post.linear_relaxation_rate - 1.28) < 1e-14);
  }

  // 32. Non-normal Kreiss constant & pseudospectral transient amplification.
  {
    calx::linalg::Matrix A_norm(2U);
    A_norm(0, 0) = -1.0;
    A_norm(1, 1) = -2.0;
    const auto r_norm = analyze_non_normal_transient_kreiss(A_norm, 10.0);

    calx::linalg::Matrix A_non(2U);
    A_non(0, 0) = -1.0;
    A_non(0, 1) = 20.0;
    A_non(1, 1) = -1.0;
    const auto r_non = analyze_non_normal_transient_kreiss(A_non, 15.0);
    // Analytical peak of ||exp(t A_non)||_2 for [-1, 20; 0, -1] occurs near t=1 with norm > 20/e ~= 7.357.
    s.require("Non-normal tactic operator exhibits massive transient growth (>7) & Kreiss bounds",
              std::fabs(r_norm.max_transient_amplification - 1.0) < 1e-12 &&
                  r_non.max_transient_amplification > 7.3 &&
                  r_non.asymptotic_decay_norm < 1e-4 &&
                  r_non.kreiss_constant > 4.0 &&
                  r_non.kreiss_lower_bound_holds && r_non.kreiss_upper_bound_holds);
  }

  // =========================================================================
  // (4) rg_evolution.hpp
  // =========================================================================

  // 33 & 34 & 35. Connes-Kreimer Hopf algebra, Rota-Baxter identity, & exact Birkhoff factorization.
  {
    const RootedTree leaf = mk_tree("v");
    const RootedTree lad2 = mk_tree("v", {leaf});
    const RootedTree cherry = mk_tree("r", {leaf, leaf});
    const RootedTree branched4 = mk_tree("top", {lad2, leaf});

    const double co_err = std::max(ck_coassociativity_err(cherry), ck_coassociativity_err(branched4));
    const double ap_err = std::max(ck_antipode_axiom_err(cherry), ck_antipode_axiom_err(branched4));
    s.check("Connes-Kreimer coproduct coassociativity residual", co_err, 1e-14);
    s.check("Connes-Kreimer recursive antipode axiom residual", ap_err, 1e-14);

    LaurentSeries la, lb;
    la.add_term(-2, 1.5); la.add_term(-1, -0.7); la.add_term(0, 0.4); la.add_term(1, 0.9);
    lb.add_term(-1, 2.1); lb.add_term(0, -1.3); lb.add_term(1, 0.5);
    s.check("Minimal Subtraction (R_MS) weight-1 Rota-Baxter identity residual",
            verify_rota_baxter_identity(la, lb), 1e-14);

    const auto bf3 = compute_ck_birkhoff_factorization(cherry, canonical_uv_feynman_rule);
    const auto bf4 = compute_ck_birkhoff_factorization(branched4, canonical_uv_feynman_rule);
    s.check("Connes-Kreimer Birkhoff factorization rb_birkhoff_err",
            std::max(bf3.rb_birkhoff_err, bf4.rb_birkhoff_err), 1e-14);
    s.check("Zimmermann forest conservation error",
            std::max(bf3.zimmermann_err, bf4.zimmermann_err), 1e-14);
    s.require("Birkhoff factors strictly separate poles (Phi_-) from finite renormalized part (Phi_+)",
              bf4.pole_leakage_in_plus < 1e-14 && bf4.finite_leakage_in_minus < 1e-14 &&
                  bf4.phi_minus.l1_norm() > 0.0 && bf4.phi_plus.l1_norm() > 0.0);
  }

  // 36. Wilsonian multi-scale RG proof compression & Ward invariance across every scale.
  {
    const std::vector<LemmaRgOperator> ops = {
        {"core_assoc_lemma", 12.0, 25.0, 4.0, 0},     // strongly relevant (y > 0)
        {"ring_simp_macro", 8.0, 18.0, 3.0, 0},       // relevant (y > 0)
        {"one_off_boilerplate", 3.0, 1.0, 5.0, 0},    // irrelevant (y < 0)
    };
    const auto rg = run_wilsonian_rg_proof_flow(500.0, ops, gft_act, 2.0);
    s.require("Wilsonian RG ranks relevant lemmas (y > 0) ahead of irrelevant (y < 0) and compresses proof length",
              rg.ranked_scaling_dimensions.size() == 3U &&
                  rg.ranked_scaling_dimensions[0].second > 2.0 &&
                  rg.ranked_scaling_dimensions[2].second < 0.0 &&
                  rg.flow_steps.size() == 2U && rg.overall_compression_ratio < 0.40);
    s.check("Ward-Takahashi invariance preserved across all Wilsonian RG scales",
            rg.max_ward_residual, 1e-14);
  }

  // 37. Non-perturbative topological sector jump (S_0 -> S_0 + Delta S).
  {
    ProofTwoComplex K0;
    const std::size_t a0 = K0.add_vertex("base_0");
    const std::size_t a1 = K0.add_vertex("base_1");
    const std::size_t b0 = K0.add_vertex("godel_indep_0");
    const std::size_t b1 = K0.add_vertex("godel_indep_1");
    K0.add_edge(a0, a1, "base_step");
    K0.add_edge(b0, b1, "indep_step");

    const auto jump = analyze_nonperturbative_sector_jump(K0, a1, b0, 2.0, 0.5, 10U, true);
    s.require("Non-perturbative sector jump merges disconnected H_0 sectors (zero finite-order reach)",
              jump.beta0_before == 2U && jump.max_perturbative_reach == 0.0 &&
                  jump.beta0_after == 1U && jump.delta_beta0 == -1 && jump.delta_beta1 == 1 &&
                  jump.connected_after_jump &&
                  std::fabs(jump.instanton_amplitude - std::exp(-8.0)) < 1e-14);
  }

  // 38 & 39. Discrete Maas-Wasserstein Onsager gradient flow & de Bruijn-Fisher identity.
  {
    // Exact reversible 4-state birth-death/ring chain with invariant measure pi.
    const std::vector<double> pi = {0.10, 0.25, 0.40, 0.25};
    RectMatrix K(4U, std::vector<double>(4U, 0.0));
    // Construct symmetric flux W_xy = W_yx > 0, then K[x][y] = W_xy / pi[x] satisfies exact detailed balance!
    const double W[4][4] = {
        {0.0, 0.15, 0.05, 0.08},
        {0.15, 0.0, 0.22, 0.04},
        {0.05, 0.22, 0.0, 0.18},
        {0.08, 0.04, 0.18, 0.0},
    };
    for (std::size_t x = 0U; x < 4U; ++x)
      for (std::size_t y = 0U; y < 4U; ++y)
        K[x][y] = W[x][y] / pi[x];

    const std::vector<double> rho0 = {0.55, 0.25, 0.12, 0.08};
    const std::vector<bool> fiber_mask = {false, true, true, true};
    const auto mf = run_maas_wasserstein_flow(K, pi, rho0, fiber_mask, 8.0, 25U);

    s.check("Maas-Wasserstein detailed balance error", mf.detailed_balance_err, 1e-14);
    s.check("Maas-Wasserstein Onsager gradient identity grad_err", mf.grad_err, 1e-14);
    s.check("Maas-Wasserstein discrete de Bruijn-Fisher dissipation identity",
            mf.debruijn_fisher_err, 1e-14);
    const double fiber_sum = mf.projected_fiber_rho[1] + mf.projected_fiber_rho[2] +
                             mf.projected_fiber_rho[3];
    s.require("Maas flow decays free energy monotonically to equilibrium and projects onto kernel fiber",
              mf.free_energy_monotone && mf.final_free_energy < 1e-4 &&
                  mf.initial_free_energy > 0.5 && mf.final_l1_to_equilibrium < 1e-2 &&
                  mf.projected_fiber_rho[0] == 0.0 && std::fabs(fiber_sum - 1.0) < 1e-14);
  }

  // 40 & 41. Physical-formalism bottlenecks: KMS, Landauer floor, 3D O(N^{1/3}) locality & readout tax.
  {
    const double T = 300.0;
    const double dE = 10.0 * kBoltzmannSI * T;
    const auto b1 = analyze_physical_formalism_bottlenecks(T, dE, 1000U, 500U, 32.0, 32.0, 1e-18);
    const auto b2 = analyze_physical_formalism_bottlenecks(T, dE, 8000U, 500U, 32.0, 32.0, 1e-18);
    const double exact_hop1 = 10.0 - 0.1;    // L = 10 => L - 1/L = 9.9
    const double exact_hop2 = 20.0 - 0.05;   // L = 20 => L - 1/L = 19.95
    s.check("Physical bottleneck exact KMS error |eps - exp(-10)|",
            std::fabs(b1.kms_error_prob - std::exp(-10.0)), 1e-15);
    s.require("Landauer floor, 3D O(N^{1/3}) locality penalty, and open vs closed entropy exact",
              b1.kernel_soundness_error == 0.0 &&
                  std::fabs(b1.landauer_error_floor_joules - dE) < 1e-34 &&
                  std::fabs(b1.mean_3d_hop_distance - exact_hop1) < 1e-12 &&
                  std::fabs(b2.mean_3d_hop_distance - exact_hop2) < 1e-12 &&
                  b2.locality_penalty_ratio > 1.99 * b1.locality_penalty_ratio &&
                  b1.encoding_readout_tax_joules > 0.0 &&
                  b1.closed_system_entropy_production == 0.0 &&
                  b1.open_system_entropy_production > 0.0);
  }

  // =========================================================================
  // (5) cw_grammar_bridge.hpp
  // =========================================================================

  // 42. Bidirectional Lean <-> CW-AGG round-trip and CW-complex skeleton bridge.
  {
    const auto rt = verify_bridge_roundtrip(env);
    const auto g_cw = lean_to_cw_agg(env);
    const auto m_cw = to_cw_complex_view(g_cw.complex);
    s.require("Bidirectional Lean <-> CW-AGG roundtrip preserves inductives, decls, macros & CW bridge",
              rt.inductives_preserved && rt.declarations_preserved && rt.macros_preserved &&
                  rt.boundary_sq_zero && rt.n_cob_events > 10U &&
                  g_cw.grammar_class == GrammarChomskyClass::DependentCICHigherPolygraph &&
                  m_cw.vertices == g_cw.complex.vertices.size() &&
                  m_cw.edges.size() == g_cw.complex.edges.size());
  }

  // 43 & 44. Protected Forman-Morse 70 -> 6 torsion benchmark & exact integer chain homotopy!
  {
    const auto bench = make_subdivided_torsion_70_to_6_benchmark();
    const auto red = protected_morse_reduce(bench.complex, bench.protected_v, bench.protected_e,
                                            bench.protected_f);
    s.require("Protected Forman-Morse reduces 70 -> 6 cells preserving protected cells & Z/2Z torsion",
              red.cells_before == 70U && red.cells_after == 6U && red.protected_cells_intact &&
                  red.homology_preserved && red.homology_after.beta_0 == 1U &&
                  red.homology_after.beta_1 == 1U && red.homology_after.beta_2 == 0U &&
                  red.homology_after.torsion_h1 == std::vector<std::int64_t>{2});
    s.require("Protected Forman-Morse 70 -> 6 verifies exact d1'*d2'=0 and integer chain homotopy",
              red.reduced_boundary_sq_err == 0 && red.chain_map_f_err == 0 &&
                  red.chain_map_g_err == 0 && red.fg_identity_err == 0 &&
                  red.chain_homotopy_err == 0);
  }

  // 45 & 46. Protected Forman-Morse on triangulated RP^2 (31 -> 3) & subdivided Moore M(Z/3Z, 1).
  {
    const auto red_rp2 = protected_morse_reduce(rp2, {}, {}, {});
    ProofTwoComplex m3_sub = make_moore_z_mod_p_complex(3);
    const std::size_t v_extra = m3_sub.add_vertex("leaf_v");
    m3_sub.add_edge(0U, v_extra, "leaf_e");
    const std::size_t e_flap = m3_sub.add_edge(0U, 0U, "flap_e");
    m3_sub.add_face("flap_f", {{e_flap, 1}, {0U, -1}});
    const auto red_m3 = protected_morse_reduce(m3_sub, {0U}, {}, {});

    s.require("Forman-Morse collapses triangulated RP^2 (31 -> 3) preserving Z/2Z & exact homotopy",
              red_rp2.cells_before == 31U && red_rp2.cells_after == 3U &&
                  red_rp2.homology_preserved &&
                  red_rp2.homology_after.torsion_h1 == std::vector<std::int64_t>{2} &&
                  red_rp2.chain_homotopy_err == 0 && red_rp2.reduced_boundary_sq_err == 0);
    s.require("Protected Forman-Morse preserves Z/3Z torsion on subdivided Moore space",
              red_m3.cells_before == 7U && red_m3.cells_after == 3U && red_m3.protected_cells_intact &&
                  red_m3.homology_preserved &&
                  red_m3.homology_after.torsion_h1 == std::vector<std::int64_t>{3} &&
                  red_m3.chain_homotopy_err == 0);
  }

  // 47. Exact four-tier expressivity & decidability separation witnesses.
  {
    const auto exp = verify_expressivity_hierarchy(4U, 5U);
    s.require("Four-tier expressivity separation: Regular < CF-CBRG < CS-CW-AGG < Dependent CIC",
              exp.strict_four_tier_separation && exp.grid_min_treewidth_lower_bound == 5U);
  }

  // =========================================================================
  // (6) ecosystem_evolution.hpp
  // =========================================================================

  // 48. Exact S_3 (D_3) non-Abelian legal amendment/precedent holonomy vs flat cycle.
  {
    const auto nonab = analyze_legal_s3_holonomy(S3Elem::swap01(), S3Elem::swap12(),
                                                 {S3Elem::swap01(), S3Elem::swap12()});
    const auto flat = analyze_legal_s3_holonomy(
        S3Elem::rot1(), S3Elem::rot2(), {S3Elem::rot1(), S3Elem::rot1(), S3Elem::rot1()});
    s.require("Legal S_3 holonomy proves non-Abelian path dependence [g_A,g_B]!=e vs flat cycle",
              nonab.non_abelian_path_dependent && !nonab.loop_is_flat && nonab.loop_order == 3U &&
                  !flat.non_abelian_path_dependent && flat.loop_is_flat && flat.loop_order == 1U);
  }

  // 49. Bitemporal legal relational 2-complex L_t = (H_t, R_t, J_t) time-slice evolution.
  {
    BitemporalLegalComplex L;
    L.H = {
        {0U, "Statute_S1", EpistemicRegister::Relational_R, 0U, 100U, 0U},
        {1U, "Case_C1", EpistemicRegister::Relational_R, 0U, 100U, 0U},
        {2U, "Amendment_A2", EpistemicRegister::Relational_R, 5U, 100U, 5U},
    };
    L.R = {
        {0U, 0U, 1U, "applies", 0U, 100U, 0U, 1U, S3Elem::swap01()},
        {1U, 1U, 2U, "amended_by", 5U, 100U, 5U, 2U, S3Elem::swap12()},
        {2U, 0U, 2U, "supersedes", 5U, 100U, 5U, 2U, S3Elem::rot1()},
    };
    L.J = {
        {0U, "reconciliation_precedent", {{0U, 1}, {1U, 1}, {2U, -1}}, 5U, 100U, 5U},
    };
    const auto s_t2 = L.slice_at(2U, 2U);
    const auto s_t6 = L.slice_at(6U, 6U);
    s.require("Bitemporal legal complex slices cleanly with d1*d2==0 across amendment timestamps",
              s_t2.vertices.size() == 2U && s_t2.faces.empty() &&
                  verify_boundary_squared_zero(s_t2) == 0 &&
                  s_t6.vertices.size() == 3U && s_t6.faces.size() == 1U &&
                  verify_boundary_squared_zero(s_t6) == 0);
  }

  // 50. Non-monotonic defeasible override vs monotonic contradiction & CIC versioned-lens proof.
  {
    const auto def = verify_defeasible_override_vs_monotonic();
    s.require("Defeasible override breaks raw monotonic encoding but succeeds via CIC versioned lens",
              def.raw_monotonic_contradiction && def.versioned_lens_t0_consistent &&
                  def.versioned_lens_t1_consistent && def.verdict_at_t0 && !def.verdict_at_t1 &&
                  def.lean_versioned_kernel_checked &&
                  def.emitted_lean4.find("LegalLens.owesTax") != std::string::npos);
  }

  // 51. Three-register (O / R / M) epistemic boundary verifier.
  {
    const std::vector<RegisterMorphism> clean = {
        {"empirical_update", EpistemicRegister::Ontic_O, EpistemicRegister::Ontic_O, false},
        {"fact_to_statute_bridge", EpistemicRegister::Ontic_O, EpistemicRegister::Relational_R, true},
        {"statute_to_lean_bridge", EpistemicRegister::Relational_R, EpistemicRegister::MetaFormal_M, true},
    };
    const std::vector<RegisterMorphism> leaky = {
        {"illegal_O_to_M_shortcut", EpistemicRegister::Ontic_O, EpistemicRegister::MetaFormal_M, true},
        {"unbridged_R_to_O", EpistemicRegister::Relational_R, EpistemicRegister::Ontic_O, false},
    };
    const auto r_clean = verify_three_register_boundaries(clean);
    const auto r_leaky = verify_three_register_boundaries(leaky);
    s.require("Three-register O/R/M verifier passes bridged pipeline and catches category conflations",
              r_clean.boundaries_clean && r_clean.valid_bridged_cross_count == 2U &&
                  !r_leaky.boundaries_clean && r_leaky.category_conflation_violations == 2U);
  }

  // 52 & 53. Coupled Bow-Tie evolution: Lean conservative kernel vs biological niche construction.
  {
    BowTieConfig lean_cfg;
    lean_cfg.regime = EvolutionRegime::LeanConservativeKernel;
    lean_cfg.n_base_attractors = 4U;
    lean_cfg.n_novel_attractors = 4U;
    lean_cfg.n_steps = 50U;
    lean_cfg.deep_invariant_I0 = 1.0;
    const auto r_lean = simulate_bowtie_evolution(lean_cfg);

    BowTieConfig bio_cfg = lean_cfg;
    bio_cfg.regime = EvolutionRegime::BiologicalNicheConstruction;
    bio_cfg.neutral_slack_eps = 0.25;
    bio_cfg.constraint_drift_eta = 0.08;
    bio_cfg.exaptation_threshold = 0.15;
    const auto r_bio = simulate_bowtie_evolution(bio_cfg);

    s.require("Lean conservative kernel preserves I_0 with zero semantic escape outside Sem(K_0)",
              r_lean.conservative_within_K0 && r_lean.max_invariant_drift < 1e-14 &&
                  r_lean.final_novel_mass == 0.0 && r_lean.novel_attractors_unlocked == 0U);
    s.require("Biological niche construction conserves I_0 while unlocking novel exaptation attractors",
              r_bio.max_invariant_drift < 1e-14 && !r_bio.conservative_within_K0 &&
                  r_bio.novel_attractors_unlocked >= 2U && r_bio.final_novel_mass > 0.15 &&
                  r_bio.final_shannon_diversity > r_lean.final_shannon_diversity + 0.1);
  }

  // 54 & 55. Digital/open-source protocol ecosystem: SemVer H^1 cohomology & maintainer attention floor.
  {
    const auto compat = analyze_digital_protocol_ecosystem({1U, 2U, 0U}, {1U, 5U, 3U}, 2.0, 4.0, 20U);
    const auto conflict = analyze_digital_protocol_ecosystem({1U, 2U, 0U}, {2U, 0U, 0U}, 6.0, 3.0, 20U);
    const double exact_semver_lmin = 2.0 * (1.0 - std::cos((0.5 * std::numbers::pi) / 4.0));
    s.require("Compatible SemVer diamond has flat cohomology (dim H^0=2) & subcritical 1-fork maintenance",
              !compat.semver_conflict_detected && compat.semver_cohomology.dim_H0 == 2U &&
                  !compat.maintainer_overloaded && compat.active_forks == 1U &&
                  compat.backlog_size < 1e-12);
    s.check("Breaking SemVer diamond cohomology exact frustration eigenvalue",
            std::fabs(conflict.semver_cohomology.lambda_min - exact_semver_lmin), 1e-13);
    s.require("Breaking SemVer fork triggers frustrated H^1 conflict, overload speciation, & Landauer floor",
              conflict.semver_conflict_detected && conflict.semver_cohomology.dim_H0 == 0U &&
                  conflict.maintainer_overloaded && conflict.active_forks > 1U &&
                  conflict.thermodynamic_review_floor_joules > 0.0);
  }

  return s.done();
}
