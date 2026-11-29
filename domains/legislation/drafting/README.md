# Drafting

*Module `legislation::drafting` (`domains/legislation/drafting`).* Pure header-only C++20 legislative and treaty-protocol drafting impact analyser bridging `domains/law` (via `legislation::treaties`), `domains/policy` (`policy::change`), `foundations/hermeneia`, and `foundations/kategoria`.

## 1. Multi-Dimensional Impact Analysis

Given a candidate `AmendmentProposal` transforming baseline UNCLOS Article 121(3), `analyze_amendment_impact(...)` produces an auditable, SHA-256-sealed `AmendmentImpactReport` covering six orthogonal dimensions:

1. **Normative Standing Shifts:** diffs `clear` / `arguable` / `untenable` standings across all canonical maritime feature profiles (including newly created legal regimes such as `joint_stewardship_zone`).
2. **Disturbed Doctrinal Packages:** identifies every existing `InterpretationPackage` whose load-bearing assumptions are invalidated by the proposed text.
3. **Legacy Registry Sufficiency and Schema Upgrade:** verifies via `kategoria::factorization::verify_sufficiency` whether existing maritime records suffice after enactment, and computes the exact post-amendment coarsest stable refinement (`H/~`).
4. **Multilingual Gluing Shift:** tests whether the protocol resolves or preserves EN/FR/ZH VCLT Article 33 overlap obstructions.
5. **Epistemic Procedural Justice Diff:** compares stakeholder consultation `ReasoningTrajectory` objects (`compare_trajectories`) to report exactly which voices gain or lose formal consultation.
6. **Evidence-Based Policy Appraisal (`policy::change::assess`):** checks acyclicity, strongest causal pathway, and necessary evidence gaps linking statutory enactment to downstream maritime governance outcomes.

## 2. Included UNCLOS Article 121(3) Drafting Protocols

- **Protocol P1 (`UNCLOS_Protocol_P1_DisjunctiveClarity`):** clarifies disjunctive sustainable artisanal economic life and bars artificial reclamation; resolves all ambiguity and multilingual obstructions, yet reveals that the legacy coarse coastal registry loses sufficiency and requires a 3-class schema upgrade.
- **Protocol P2 (`UNCLOS_Protocol_P2_NaturalCapacity`):** codifies the 2016 Tribunal's natural-capacity standard; preserves legacy registry sufficiency, yet leaves a necessary `policy::change` evidence gap on excluded community compliance while blocking two local community voices.
- **Protocol P3 (`UNCLOS_Protocol_P3_JointStewardship`):** maintains strict unilateral EEZ boundaries while creating a binding `joint_stewardship_zone` for natural artisanal islets with mandatory stakeholder consultation; unblocks both excluded local voices and satisfies all multilingual and policy causal checks.
