# 0225. Revision Rights, Signed-Graph Balance, and Cycle-Space Fault Localization (`science.revision_rights` and `Noetarium.Category.RevisionRights`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 1 of the Open Formalisms research program (`P08`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library and categorical gluing),
  - [ADR 0219](0219-field-theoretic-dynamical-evolutionary-lean-and-social-facts.md) (field-theoretic verification and social facts),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/10-phase0-grounding-audit-and-wave1-kickoff.md`.

## 1. Context

When independently evolving formalisms, reference-frame catalogues, or anatomical atlases are merged along shared interface seams, pairwise translation conventions can be locally well-typed yet globally inconsistent (non-trivial signed-graph frustration or nonzero cycle holonomy). Prior workspace infrastructure checked individual frame transforms (`domains/navigation`, `domains/anatomy`) and categorical gluing (`Noetarium.Category.Sheaf`), but lacked a reusable library to:

1. compute linear and finite-field revision-space budgets `g = dim(BK) - dim(BK ∩ CU)` and order-3 interface tensor ranks;
2. compute signed-graph frustration indices, minimal revision menus, and symmetry-induced authority obstructions (`K3^-`);
3. partition every edge of an arbitrary convention graph into **silent bridges**, **visible 2-edge-cut ambiguous pairs**, and **uniquely localizable edges** via exact `F_2` cycle-space incidence;
4. evaluate checked-cell propagation thresholds (`f_c = 1 - 1/(b*l)`) for branching convention cascades.

## 2. Decision

Implement a dual Python + genuine `F2` Lean 4.36.0 infrastructure pair inside the Science workspace:

1. **Reusable Python module:** [`api/python/science/revision_rights.py`](../../api/python/science/revision_rights.py)
   - `analyze_linear_interface(B_cols, C_cols, p)`: exact `F_p` rank-revision duality `log_p rank_R(T_z) + g = dim(BK)` with feasible/uniform frozen-success fractions (`LinearInterfaceProfile`).
   - `analyze_signed_graph(vertices, signed_edges)`: exact signed-graph frustration index, balance potential, and enumeration of all minimal concession sets (`FrustrationReport`).
   - `analyze_fault_localization(vertices, edges)`: exact `F_2` fundamental-cycle basis incidence matrix classifying every edge into `silent_bridges`, `ambiguous_classes` (exact 2-edge-cut equivalence classes), or `uniquely_localizable` (`FaultLocalizationReport`).
   - `checked_cell_rg_step(...)`, `checked_cell_error_tolerance(...)`, and `seam_energy_and_repair(...)`: analytical branching propagation of silent sign flips and ambiguous faults plus equal-energy harmonic seam blast-radius analysis.
2. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Category/RevisionRights.lean`](../../formal/lean/Noetarium/Category/RevisionRights.lean)
   - 18 machine-checked zero-sorry theorems audited in `formal/lean/Tests/AuditAll.lean` using only standard Lean axioms (`propext`, `Classical.choice`, `Quot.sound`), covering arbitrary abelian-group revision adequacy (`revision_policy_adequate_iff`), dual infeasibility certificates (`dual_certificate_refutes`), odd-triangle `C_3`-equivariant authority impossibility (`oddTriangle_no_c3_equivariant_selector`), and arbitrary-graph coboundary vanishing, bridge silence, 2-edge-cut indistinguishability, and separating-cycle unique localization.

## 3. Empirical Verification

- Verified against live C++20 `domains/navigation` (`37/37` catalogue checks on JPL DE440 + NAIF lunar PCK + IERS EOP at `2022-09-30 TDB`: `IAU_MOON` vs. `MOON_ME` `52.85 m` lunar surface holonomy) and `domains/anatomy` (`21/21` measure checks on BodyParts3D 4.0 + HRA v1.8 catching `2/429` swapped *flexor pollicis brevis* parts).
- Applied to the real 24-node, 27-edge, `beta_1 = 4` solar-system reference-frame graph: exact classification yields `15` silent bridges, `9` visible 2-cut ambiguous edges in `4` equivalence classes, and only `3` uniquely localizable edges (rising to `4` with `MOON_PA <-> MOON_ME` and `9` under full lunar `K_4`).
- Evaluated on the parsed public MRI left-right orientation corpus of Glen et al. (2020, `PMC7263312`: `178` human scans across 8 sites; `19` macaque PRIME-DE scans across 5 sites, `7/9 = 77.8%` empirical flip-check rate).
- Verified on `60,073` linear `F_2`/`F_3` instances, `3,969` `S_3` pairs, `225` monoid `T_2` pairs, and equal-energy `1/3` Star-vs.-Path repair-radius controls (`127.5x` middle-seam blast ratio).
- Covered by automated unit tests in [`api/tests/check_wave1_open_formalisms.py`](../../api/tests/check_wave1_open_formalisms.py).
