# ADR 0335: Wave AN Meta-Foundations — Unbalanced Optimal Transport, Longitudinal Urban Scaling, Categorical Fenchel-Rockafellar Duality & Zipf-Heaps Tours

- **Status:** Accepted (`2026-12-26`)
- **Scope:** `klimax::unbalanced_sinkhorn_hellinger`, `phainein::longitudinal_urban_scaling`, `hermeneia::categorical_convex_duality` (`arXiv:2603.09429`), `ploke::tour_scaling_heaps_zipf`
- **Formal Proofs:** `formal/lean/Noetarium/UnbalancedScaling/UnbalancedOTAndScalingLaws.lean` (`U01`–`U35`), `formal/lean/Noetarium/FenchelTours/FenchelDualityAndTourLaws.lean` (`F01`–`F35`)

## Decision
Add four domain-neutral foundations for KL-relaxed unbalanced optimal transport, longitudinal vs cross-sectional urban scaling ergodicity breaking, lax-monoidal Fenchel-Rockafellar convex duality, and Zipf-Heaps urban mobility mixing (`+70` Lean theorems -> `1,510`).
