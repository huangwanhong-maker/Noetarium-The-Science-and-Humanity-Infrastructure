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
#print axioms Noetarium.Category.assemble_epi
#print axioms Noetarium.Category.factor_unique_epi
#print axioms Noetarium.Category.natural_factor_iff
#print axioms Noetarium.Category.contextual_natural_factorization
#print axioms Noetarium.Category.update_sequence_judgment_preservation
#print axioms Noetarium.Category.ThreeStateCounterexample.no_deterministic_update
#print axioms Noetarium.Category.ThreeStateCounterexample.path_0_0_1_spurious
#print axioms Noetarium.Category.stable_summary
#print axioms Noetarium.Category.atDepth_iff
#print axioms Noetarium.Category.all_depths_iff
#print axioms Noetarium.Category.operation_descent_iff
#print axioms Noetarium.Category.algTerm_preserved
#print axioms Noetarium.Category.equation_transferred
#print axioms Noetarium.Category.survives_iff
#print axioms Noetarium.Category.joint_universal
#print axioms Noetarium.Category.Diagram.CollisionWitness.refutes_factor
#print axioms Noetarium.Category.gluing_unique_of_separated
#print axioms Noetarium.Category.coboundary_cycle_holonomy_zero
#print axioms Noetarium.Category.FourPatchRing.twist_is_nontrivial_h1
#print axioms Noetarium.Category.DeterministicProceduralSemantics.evalPath_comp
#print axioms Noetarium.Category.RelationalProceduralSemantics.evalRel_comp
#print axioms Noetarium.Category.deduct_cap_noncommutative
#print axioms Noetarium.Category.preservesReadout_comp
#print axioms Noetarium.Category.image_covered
#print axioms Noetarium.Category.envelope_mono
#print axioms Noetarium.Category.singleton_transfer
#print axioms Noetarium.Category.SupportStatus.join_lub
#print axioms Noetarium.Category.lipschitz_enclosure_certificate
#print axioms Noetarium.Category.lipschitz_threshold_certificate
#print axioms Noetarium.Semantics.evalTree_natural
#print axioms Noetarium.Semantics.evalTreeWithChecks_fst_eq_evalTree
#print axioms Noetarium.Semantics.sound_hook_implies_trace_clean
#print axioms Noetarium.Semantics.failure_localizes_to_event
#print axioms Noetarium.Semantics.Sorted.eval_unique
#print axioms Noetarium.Semantics.Sorted.eval_transport
#print axioms Noetarium.Semantics.Sorted.eval_substitute
#print axioms Noetarium.Semantics.Sorted.CategoryInterpretation.evalMap_id
#print axioms Noetarium.Semantics.Sorted.CategoryInterpretation.evalMap_comp
#print axioms Noetarium.Semantics.AuthorizedGate.schedule_idempotent
#print axioms Noetarium.Semantics.AuthorizedGate.changed_requires_gate
#print axioms Noetarium.Semantics.AuthorizedGate.replay_stale
#print axioms Noetarium.Semantics.AuthorizedGate.unresolved_erasure_refutes_update
#print axioms Noetarium.Semantics.Trajectory.evalTreeWithTrajectory_fst_eq_evalTree
#print axioms Noetarium.Semantics.Trajectory.same_value_distinct_trajectory_possible
#print axioms Noetarium.Semantics.relationReport_possible_iff
#print axioms Noetarium.Semantics.relationReport_gap_iff
#print axioms Noetarium.Semantics.NonMetricDemo.restrictive_to_permissive_aligned
#print axioms Noetarium.Semantics.NonMetricDemo.permissive_to_restrictive_incommensurable
