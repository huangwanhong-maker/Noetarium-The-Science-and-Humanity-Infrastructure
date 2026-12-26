# ADR-0393: Gibbs-Helmholtz Logit Partition & Leontief Perron-Frobenius IO (Wave CT, Ops 197–198)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Modules:** `klimax::gibbs_helmholtz_partition` -> `economics::logit_gibbs_discrete_choice` (Op 197); `ploke::leontief_perron_frobenius` -> `economics::leontief_input_output_multiplier` (Op 198)
- **Lean Spine:** `formal/lean/Noetarium/GibbsLeontief/GibbsPartitionAndLeontiefIoLaws.lean` (#108, 70 pure-Init theorems)

## Decision
Formalize exact McFadden-Gibbs log-sum consumer surplus (`F = E[u] + H/beta`, `Var(u) = d^2 ln Z / d beta^2`) alongside closed-form Hawkins-Simon Leontief inverse and 40-term Neumann series convergence verified against exact Perron-Frobenius spectral radius.
