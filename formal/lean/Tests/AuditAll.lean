import Noetarium

/-!
# Noetarium Axiom Audit Suite

Prints the exact Lean 4 kernel axiom dependencies for every core theorem in the
Noetarium library so `science.lean` and `apodeixis::lean::parse_certificate`
can machine-verify zero `sorryAx` and zero custom axioms.
-/

#print axioms Noetarium.Kernel.underInterpretation_sound
#print axioms Noetarium.Logic.clear_implies_arguable_of_nonempty
#print axioms Noetarium.Logic.untenable_iff_not_arguable
#print axioms Noetarium.Category.existsUnique_factor_of_surjective
#print axioms Noetarium.Category.contextual_natural_factorization
#print axioms Noetarium.Category.update_sequence_judgment_preservation
#print axioms Noetarium.Category.ThreeStateCounterexample.no_deterministic_update
#print axioms Noetarium.Category.ThreeStateCounterexample.path_0_0_1_spurious
#print axioms Noetarium.Category.gluing_unique_of_separated
#print axioms Noetarium.Category.coboundary_cycle_holonomy_zero
#print axioms Noetarium.Category.FourPatchRing.twist_is_nontrivial_h1
#print axioms Noetarium.Category.DeterministicProceduralSemantics.evalPath_comp
#print axioms Noetarium.Category.RelationalProceduralSemantics.evalRel_comp
#print axioms Noetarium.Category.deduct_cap_noncommutative
#print axioms Noetarium.Category.lipschitz_enclosure_certificate
#print axioms Noetarium.Category.lipschitz_threshold_certificate
#print axioms Noetarium.Semantics.evalTree_natural
#print axioms Noetarium.Semantics.evalTreeWithChecks_fst_eq_evalTree
#print axioms Noetarium.Semantics.sound_hook_implies_trace_clean
#print axioms Noetarium.Semantics.failure_localizes_to_event
#print axioms Noetarium.Semantics.NonMetricDemo.restrictive_to_permissive_aligned
#print axioms Noetarium.Semantics.NonMetricDemo.permissive_to_restrictive_incommensurable
