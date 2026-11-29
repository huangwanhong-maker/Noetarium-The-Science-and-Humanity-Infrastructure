// Checks of hermeneia::reasoner: capability-gated ReasonerRegistry (metric-free deductive, qualitative sheaf,
// relational/procedural, and open-dynamical attractor adapters run on non-metric spaces while metric Lipschitz adapter
// is refused on non-metric spaces and succeeds on opt-in metric space), plus cross-interpreter functorial comparison
// and epistemic procedural trajectory analysis!

#include <hermeneia/reasoner/adapters.hpp>

#include <calx/verification/check.hpp>

#include <memory>

using namespace hermeneia;
using namespace hermeneia::reasoner;
using namespace hermeneia::spaces;
using kategoria::finite::Index;

int main() {
  calx::verification::Suite s;

  // Build non-metric poset semantic space: denied (0) -> permitted (1).
  const auto norm_cat = kategoria::finite::chain(2);
  SemanticSpace nonmetric_sp;
  nonmetric_sp.id = "nonmetric_norm_poset";
  nonmetric_sp.family = CarrierFamily::order_lattice;
  nonmetric_sp.category_spec.name = "NormPoset";
  nonmetric_sp.category_spec.category = norm_cat;
  const auto adm_nonmetric = admit_space(nonmetric_sp);

  // Build opt-in metric space.
  SemanticSpace metric_sp;
  metric_sp.id = "metric_embedding";
  metric_sp.family = CarrierFamily::metric_lipschitz;
  metric_sp.category_spec.name = "MetricSlice";
  metric_sp.category_spec.category = kategoria::finite::discrete({"z", "zhat"}, "M");
  metric_sp.category_spec.capabilities.metric_lipschitz = true;
  metric_sp.category_spec.metric = kategoria::spaces::MetricCarrier{"M", {"z", "zhat"}, {{0.0, 0.02}, {0.02, 0.0}}, 1e-12};
  const auto adm_metric = admit_space(metric_sp);

  ReasonerRegistry reg;
  reg.register_adapter(std::make_shared<DeductiveInterpretationAdapter>());
  reg.register_adapter(std::make_shared<LipschitzEnclosureAdapter>());

  // ---- 1. Metric-free deductive adapter runs cleanly on non-metric poset space -------------------------------------------
  {
    kernel::InterpretationPackage pkg;
    pkg.package_id = "pkg_park";
    pkg.space_id = adm_nonmetric.space.id;
    pkg.candidate_reading = "broad";
    pkg.retained_rivals = {"narrow"};
    pkg.provenance = {"panel", kernel::InterpreterKind::panel, "1.0", kernel::Grade::B, {}};
    pkg.formal_case_text =
        "engine classical\n"
        "open vehicle: broad | narrow\n"
        "formula [vehicle=broad] ∧ bicycle → prohibited\n"
        "formula bicycle\n"
        "query prohibited\n";

    const auto out = reg.run("deductive_interpretation", adm_nonmetric, pkg);
    s.require("deductive adapter runs on non-metric space and classifies open query as arguable with feedback",
              out.verdict.undecided() && out.standings.at("prohibited") == "arguable" && !out.feedback.empty());

    // Metric Lipschitz adapter MUST be cleanly refused by capability gate on the non-metric space!
    const auto refused = reg.run("lipschitz_enclosure", adm_nonmetric, pkg);
    s.require("capability gate refuses metric Lipschitz adapter on non-metric space",
              refused.verdict.fails() && !refused.feedback.empty());
  }

  // ---- 2. Opt-in metric Lipschitz adapter succeeds on metric space -------------------------------------------------------
  {
    kernel::InterpretationPackage mpkg;
    mpkg.package_id = "pkg_embed";
    mpkg.space_id = adm_metric.space.id;
    mpkg.candidate_reading = "dependency_high";
    mpkg.provenance = {"llm_probe", kernel::InterpreterKind::neural_llm, "v1", kernel::Grade::C, {}};
    mpkg.obligations.push_back({"obl_lip", "lipschitz", "threshold check",
                                {{"L", "2.0"}, {"eps", "0.02"}, {"a", "0.85"}, {"b", "0.90"}, {"threshold", "0.75"}}});

    const auto out = reg.run("lipschitz_enclosure", adm_metric, mpkg);
    s.require("Lipschitz adapter certifies f(z) > 0.75 on metric space (0.85 - 0.04 = 0.81 > 0.75)",
              out.verdict.holds() && out.standings.at("obl_lip") == "holds");
  }

  // ---- 3. Cross-interpreter functorial comparison: directional alignment & full incommensurability -----------------------
  {
    const auto pt = kategoria::finite::discrete({"provision"}, "SingleProvision");
    // In chain(2): obj 0 = denied, obj 1 = permitted; arrow 0 = id_0, 1 = id_1, 2 = (0 ≤ 1).
    const kategoria::functors::Functor F_restrict{"Restrictive", {0}, {0}};
    const kategoria::functors::Functor F_permit{"Permissive", {1}, {1}};

    const auto dir = compare_interpreters(pt, adm_nonmetric, F_restrict, F_permit);
    s.require("restrictive → permissive is directionally aligned (1 forward, 0 backward)",
              dir.classification == AlignmentClassification::directionally_aligned &&
              dir.nat_1_to_2 == 1 && dir.nat_2_to_1 == 0);

    // In discrete({"rock", "island"}): two rival functors mapping provision to rock vs island are INCOMMENSURABLE!
    SemanticSpace disc_sp;
    disc_sp.id = "discrete_status";
    disc_sp.category_spec.name = "Status";
    disc_sp.category_spec.category = kategoria::finite::discrete({"rock", "island"}, "Status");
    const auto adm_disc = admit_space(disc_sp);

    const kategoria::functors::Functor F_rock{"TribunalRock", {0}, {0}};
    const kategoria::functors::Functor F_island{"StateIsland", {1}, {1}};
    const auto inc = compare_interpreters(pt, adm_disc, F_rock, F_island);
    s.require("rival functors into distinct discrete objects are certified incommensurable with feedback",
              inc.classification == AlignmentClassification::incommensurable &&
              inc.nat_1_to_2 == 0 && inc.nat_2_to_1 == 0 && inc.verdict.fails() && !inc.feedback.empty());
  }

  // ---- 4. Concrete Non-Metric Adapter 1: QualitativeSheafReasoner (Presheaf Gluing + Abelian Čech H¹) --------------------
  {
    // Build a Grothendieck site with global object U (0), two patches A (1), B (2), and overlap W (3).
    kategoria::finite::Category C;
    C.name = "TreatySite";
    C.objects = {"U", "A", "B", "W"};
    // Identities: 0..3, inclusions: 4: A->U, 5: B->U, 6: W->A, 7: W->B, 8: W->U.
    C.arrows = {
        {"id_U", 0, 0}, {"id_A", 1, 1}, {"id_B", 2, 2}, {"id_W", 3, 3},
        {"iA", 1, 0},   {"iB", 2, 0},   {"pA", 3, 1},   {"pB", 3, 2},   {"iW", 3, 0},
    };
    C.identity = {0, 1, 2, 3};
    const std::size_t m = C.arrows.size();
    C.table.assign(m * m, kategoria::finite::none);
    auto set_comp = [&](Index g, Index f, Index gf) { C.table[g * m + f] = gf; };
    for (Index f = 0; f < m; f++) {
      set_comp(f, C.identity[C.dom(f)], f);
      set_comp(C.identity[C.cod(f)], f, f);
    }
    set_comp(4, 6, 8);  // iA ∘ pA = iW
    set_comp(5, 7, 8);  // iB ∘ pB = iW

    kategoria::sheaves::Site site{"TreatySite", C, {{"AB_cover", 0, {4, 5}}}};

    SemanticSpace sheaf_sp;
    sheaf_sp.id = "nonmetric_sheaf_space";
    sheaf_sp.family = CarrierFamily::site_sheaf;
    sheaf_sp.category_spec.name = "TreatySiteSpace";
    sheaf_sp.category_spec.category = C;
    sheaf_sp.category_spec.capabilities.site_sheaf = true;
    sheaf_sp.category_spec.site = site;
    const auto adm_sheaf = admit_space(sheaf_sp);
    s.require("non-metric site_sheaf semantic space is admitted", adm_sheaf.admitted && !adm_sheaf.space.is_metric());

    // Presheaf of local readings: U has {"consensus_strict", "consensus_open"}, A has {"strict", "open"},
    // B has {"strict", "open"}, overlap W has {"strict", "open"}.
    Presheaf P;
    P.name = "LocalReadings";
    P.sections = {{"consensus_strict", "consensus_open"}, {"strict", "open"}, {"strict", "open"}, {"strict", "open"}};
    P.restrict = {
        {0, 1}, {0, 1}, {0, 1}, {0, 1},  // ids
        {0, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 1},
    };

    QualitativeSheafReasoner sheaf_reasoner(P, LocalFamily{0, {0, 0}});
    // Case 4a: compatible local sections (strict, strict) glue uniquely!
    const auto glued = sheaf_reasoner.evaluate_local_gluing(adm_sheaf, P, LocalFamily{0, {0, 0}});
    s.require("QualitativeSheafReasoner glues compatible local sections uniquely with clean trace",
              glued.verdict.holds() && glued.gluing.kind == "glued" && glued.trace.is_clean() &&
              glued.trace.root_value.label == "consensus_strict");

    // Case 4b: incompatible local sections (strict on A, open on B) trigger overlap_mismatch + halt_obstruction!
    const auto blocked = sheaf_reasoner.evaluate_local_gluing(adm_sheaf, P, LocalFamily{0, {0, 1}});
    s.require("QualitativeSheafReasoner halts with gluing obstruction on overlap mismatch",
              blocked.verdict.fails() && blocked.gluing.kind == "overlap_mismatch" && blocked.trace.halted &&
              !blocked.feedback.empty());

    // Case 4c: Abelian Čech H¹ non-trivial holonomy cycle on 3 authentic language patches (EN, FR, ZH),
    // comparing an unblocked trajectory vs a trajectory blocking patch ZH (same terminal H¹ obstruction!).
    CechCover nerve{"MultilingualNerve", {"EN", "FR", "ZH"}, {{0, 1}, {1, 2}, {0, 2}}};
    CechCocycle1 twist{{1, 1, 0}, 0};  // 1 + 1 - 0 = 2 ≠ 0 over ℤ (note: cocycle fails if triple exists, use 4-cycle nerve!)
    CechCover cycle4{"FourForumNerve", {"EN", "FR", "ZH", "ES"}, {{0, 1}, {1, 2}, {2, 3}, {0, 3}}};
    CechCocycle1 hol_twist{{1, 0, 0, 0}, 0};  // Valid 1-cocycle (no triangles), holonomy = +1 ≠ 0 ∈ H¹!
    const auto cech_full = sheaf_reasoner.evaluate_cech_h1(adm_sheaf, cycle4, hol_twist, {}, {0, 1, 2, 3});
    const auto cech_silenced = sheaf_reasoner.evaluate_cech_h1(adm_sheaf, cycle4, hol_twist, {"ZH"}, {0, 1, 2, 3});
    const auto traj_cmp = meta::compare_trajectories(cech_full.trace.trajectory, cech_silenced.trace.trajectory);
    s.require("QualitativeSheafReasoner detects non-trivial Čech H¹ holonomy cycle and escalates to Lean",
              cech_full.verdict.fails() && cech_full.cech.is_cocycle && !cech_full.cech.is_coboundary &&
              cech_full.cech.holonomy != 0 && !cech_full.trace.lean_escalations().empty());
    s.require("same Čech H¹ terminal verdict but silencing ZH produces epistemic trajectory divergence",
              traj_cmp.verdict.undecided() && traj_cmp.same_terminal_value && !traj_cmp.same_blocked_sources &&
              traj_cmp.blocked_only_in_right.size() == 1 && traj_cmp.blocked_only_in_right[0] == "patch:ZH");

    // Registry gating: qualitative_sheaf runs on adm_sheaf, refused on adm_nonmetric; lipschitz refused on adm_sheaf!
    reg.register_adapter(std::make_shared<QualitativeSheafReasoner>(P, LocalFamily{0, {0, 0}}));
    kernel::InterpretationPackage spkg;
    spkg.package_id = "pkg_sheaf";
    spkg.space_id = adm_sheaf.space.id;
    spkg.candidate_reading = "consensus_strict";
    spkg.provenance = {"panel", kernel::InterpreterKind::panel, "1.0", kernel::Grade::B, {}};
    s.require("registry dispatches qualitative_sheaf on site_sheaf space and refuses it on plain poset",
              reg.run("qualitative_sheaf", adm_sheaf, spkg).verdict.holds() &&
              reg.run("qualitative_sheaf", adm_nonmetric, spkg).verdict.fails() &&
              reg.run("lipschitz_enclosure", adm_sheaf, spkg).verdict.fails());
  }

  // ---- 5. Concrete Non-Metric Adapter 2: RelationalProceduralReasoner (Noncommutativity + H/~ + Joint Archive) -----------
  {
    SemanticSpace rel_sp;
    rel_sp.id = "nonmetric_relational_space";
    rel_sp.family = CarrierFamily::relational_rel;
    rel_sp.category_spec.name = "RelProc";
    rel_sp.category_spec.category = kategoria::finite::discrete({"Record"}, "RelProc");
    rel_sp.category_spec.capabilities.relational = true;
    const auto adm_rel = admit_space(rel_sp);
    s.require("non-metric relational semantic space is admitted", adm_rel.admitted && !adm_rel.space.is_metric());

    // Concrete histories H = {h0, h1, h2, h3}:
    //   f ("amend_text"): 0->1, 1->1, 2->3, 3->3
    //   g ("seal_record"): 0->2, 1->1, 2->2, 3->3
    // Observe g(f(0)) = g(1) = 1 ≠ 3 = f(2) = f(g(0)) => NONCOMMUTATIVE!
    FiniteSet H{"H", {"h0_raw", "h1_amended", "h2_sealed_raw", "h3_sealed_amended"}};
    FiniteMap f_map{"amend", H, H, {1, 1, 3, 3}};
    FiniteMap g_map{"seal", H, H, {2, 1, 2, 3}};
    // Coarse record q : H -> {R0, R1} collapses h0 and h1 into R0, h2 and h3 into R1:
    //   q(h0)=R0, q(h1)=R0, yet q(g(h0))=q(h2)=R1 ≠ R0=q(h1)=q(g(h1)) => update commutation FAILS!
    FiniteSet R{"R", {"R0_unsealed", "R1_sealed"}};
    FiniteMap q_map{"q", H, R, {0, 0, 1, 1}};
    // Two rival readouts: r_tribunal : H -> {rock, island} and r_state : H -> {rock, island}.
    // Realisable pairs on H: (rock,rock), (rock,island), (island,island) — 3 of 4 Cartesian pairs!
    FiniteSet Status{"Status", {"rock", "island"}};
    FiniteMap r_trib{"r_tribunal", H, Status, {0, 0, 0, 1}};
    FiniteMap r_state{"r_state", H, Status, {0, 1, 1, 1}};

    ProceduralSystemSpec pspec;
    pspec.name = "EvidenceProcedure";
    pspec.quiver = EventQuiver{"ProcQ", {"State"}, {{"amend", 0, 0}, {"seal", 0, 0}}};
    pspec.semantics = DeterministicSemantics{"I_proc", {H}, {f_map, g_map}};
    pspec.left_path = Path{"seal_after_amend", 0, 0, {0, 1}};   // amend then seal
    pspec.right_path = Path{"amend_after_seal", 0, 0, {1, 0}};  // seal then amend
    pspec.record_quotient = q_map;
    pspec.concrete_updates = {g_map, f_map};
    pspec.primary_readout = r_trib;
    pspec.rival_readout = r_state;

    RelationalProceduralReasoner proc_reasoner(pspec);
    const auto prep = proc_reasoner.analyze(adm_rel, pspec, 0);
    s.require("RelationalProceduralReasoner detects noncommutative paths with witness h0_raw",
              prep.path_commutation.verdict.fails() && prep.path_commutation.witness_input == 0);
    s.require("RelationalProceduralReasoner detects update commutation failure and refines to coarsest stable H/~",
              prep.primary_update_commutation.has_value() && prep.primary_update_commutation->verdict.fails() &&
              prep.relational_soundness.has_value() && prep.relational_soundness->holds() &&
              prep.coarsest_refinement.has_value() && prep.coarsest_refinement->verdict.holds() &&
              prep.coarsest_refinement->quotient_set.size() > R.size());
    s.require("RelationalProceduralReasoner builds exact joint realisable archive (3 of 4 Cartesian pairs)",
              prep.joint_archive.has_value() && prep.joint_archive->verdict.holds() &&
              prep.joint_archive->pairs.size() == 3);
    s.require("procedural path trajectories diverge at terminal values (h1_amended ≠ h3_sealed_amended)",
              prep.trajectory_diff.verdict.fails() && !prep.trajectory_diff.same_terminal_value);

    reg.register_adapter(std::make_shared<RelationalProceduralReasoner>(pspec));
    kernel::InterpretationPackage ppkg;
    ppkg.package_id = "pkg_proc";
    ppkg.space_id = adm_rel.space.id;
    ppkg.candidate_reading = "order_preserving_record";
    ppkg.provenance = {"formal_checker", kernel::InterpreterKind::formal, "1.0", kernel::Grade::A, {}};
    const auto reg_proc = reg.run("relational_procedural", adm_rel, ppkg);
    s.require("registry executes relational_procedural adapter on relational space and exposes refinement metadata",
              reg_proc.verdict.fails() && reg_proc.standings.at("paths_commute") == "no" &&
              reg_proc.standings.at("joint_archive_pairs") == "3");
  }

  // ---- 6. Concrete Non-Metric Adapter 3: DynamicalAttractorReasoner (OpenSystemSpec Bifurcation & Voice Filtering) --------
  {
    // Coupled open dynamical interpreter:
    //   Z = {0: open_inquiry, 1: textual_strict_lockin, 2: contextual_inclusive_basin, 3: consensus_rock}
    //   U = {0: strict_canon, 1: local_community_voice, 2: confirm_evidence}
    //   If strict_canon arrives FIRST: 0 --strict_canon--> 1 (absorbing lock-in that FILTERS local_community_voice!).
    //   If local_community_voice arrives FIRST: 0 --local_community_voice--> 2 (inclusive basin, stays in 2 under strict_canon).
    //   Under confirm_evidence: 1 -> 1 (rock), 2 -> 2 (island).
    OpenSystemSpec sys;
    sys.name = "InstitutionalInterpreterDynamics";
    sys.internal_states = {"open_inquiry", "strict_lockin", "inclusive_basin", "deferred_rock"};
    sys.inputs = {"strict_canon", "local_community_voice", "confirm_evidence"};
    sys.observations = {"obs_open", "obs_rock", "obs_island"};
    sys.semantic_elements = {"undetermined", "rock_121_3", "full_island"};
    sys.transition = {
        /* 0 open_inquiry    */ {{1}, {2}, {3}},
        /* 1 strict_lockin   */ {{1}, {1}, {1}},
        /* 2 inclusive_basin */ {{2}, {2}, {2}},
        /* 3 deferred_rock   */ {{3}, {3}, {3}},
    };
    sys.observe = {{0}, {1}, {2}, {1}};
    sys.adapter = {{0}, {1}, {2}};

    SemanticSpace dyn_sp;
    dyn_sp.id = "nonmetric_open_dynamical";
    dyn_sp.family = CarrierFamily::open_dynamical;
    dyn_sp.category_spec.name = "DynSpace";
    dyn_sp.category_spec.category = kategoria::finite::discrete({"Interpreter"}, "DynSpace");
    dyn_sp.category_spec.capabilities.open_dynamical = true;
    dyn_sp.open_system = sys;
    const auto adm_dyn = admit_space(dyn_sp);
    s.require("non-metric open_dynamical semantic space is admitted", adm_dyn.admitted && !adm_dyn.space.is_metric());

    DynamicalAttractorReasoner dyn_reasoner;
    dyn_reasoner.mark_channel_filter(1, "local_community_voice");  // strict_lockin silences local_community_voice!

    // Case 6a: Arrival-order bifurcation: [strict_canon, local_community_voice] vs [local_community_voice, strict_canon]
    const auto bif = dyn_reasoner.compare_trajectories_dynamics(adm_dyn, 0, {0, 1, 2}, 0, {1, 0, 2});
    s.require("DynamicalAttractorReasoner detects arrival-order semantic bifurcation (rock_121_3 ≠ full_island)",
              bif.verdict.fails() && bif.bifurcated_semantics &&
              bif.left_run.trace.root_value.label == "rock_121_3" &&
              bif.right_run.trace.root_value.label == "full_island" &&
              bif.left_run.fixed_point_attractors.count(1) == 1 &&
              bif.right_run.fixed_point_attractors.count(2) == 1);

    // Case 6b: Same terminal basin (rock_121_3), DIFFERENT epistemic justice trajectory!
    //   Left:  0 -> [strict_canon, local_community_voice] => enters strict_lockin, BLOCKS local_community_voice, outputs rock_121_3.
    //   Right: 0 -> [confirm_evidence, local_community_voice] => enters deferred_rock (no channel filter), CONSULTS local_community_voice, outputs rock_121_3.
    const auto epj = dyn_reasoner.compare_trajectories_dynamics(adm_dyn, 0, {0, 1}, 0, {2, 1});
    s.require("DynamicalAttractorReasoner catches voice silencing even when both trajectories reach rock_121_3",
              epj.verdict.undecided() && !epj.bifurcated_semantics && epj.trajectory_diff.same_terminal_value &&
              !epj.trajectory_diff.same_blocked_sources &&
              epj.trajectory_diff.blocked_only_in_left.size() == 1 &&
              epj.trajectory_diff.blocked_only_in_left[0] == "input:local_community_voice");

    // Registry dispatch & capability gating:
    reg.register_adapter(std::make_shared<DynamicalAttractorReasoner>(dyn_reasoner));
    kernel::InterpretationPackage dpkg;
    dpkg.package_id = "pkg_dyn";
    dpkg.space_id = adm_dyn.space.id;
    dpkg.candidate_reading = "full_island";
    dpkg.provenance = {"dyn_model", kernel::InterpreterKind::dynamical, "1.0", kernel::Grade::B, {}};
    dpkg.obligations.push_back({"obl_dyn", "dynamical_trajectory", "inclusive first",
                                {{"initial_state", "open_inquiry"}, {"inputs", "local_community_voice, strict_canon, confirm_evidence"}}});
    const auto reg_dyn = reg.run("dynamical_attractor", adm_dyn, dpkg);
    s.require("registry dispatches dynamical_attractor on open_dynamical space and refuses on non-dynamical space",
              reg_dyn.verdict.holds() && reg_dyn.standings.at("terminal_basin") == "full_island" &&
              reg.run("dynamical_attractor", adm_nonmetric, dpkg).verdict.fails());
  }

  return s.done();
}
