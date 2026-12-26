# ADR 0370: Wave BW — Blackwell Garbling Information Dominance & Tiebout Fiscal-Sorting KL-Divergence Theorem

- **Status:** Accepted
- **Date:** 2026-12-26
- **Milestone:** Phase IV — 320-Module / 160-Room / 2,900-Theorem Expansion (`Ops 151–152`, Modules `301–304`)

## Context

Blackwell's (1953) comparison of statistical experiments establishes that an experiment $P$ yields weakly higher expected utility than $Q$ for every decision problem if and only if $Q = G P$ for a stochastic garbling channel $G$, strictly contracting both zonoid determinants ($\det Q = \det G \det P$) and mutual information. In urban public finance, Tiebout (1956) foot-voting separates heterogeneous taste groups into homogeneous municipalities where both groups strictly gain over uniform-tax Samuelson pooling—and the exact per-capita welfare dividend equals mean taste times the KL divergence of preference heterogeneity from uniformity.

## Decision

Author four strictly pure, zero-I/O, header-only C++20 modules:

1. `phainein::blackwell_garbling_order` — Exact binary-symmetric Blackwell garbling engine certifying matrix factorization $Q = G P$, multiplicative zonoid contraction $(1-2p)(1-2\epsilon)$, Bayes decision-value dominance, and mutual-information contraction.
2. `economics::blackwell_information_dominance` — Disclosure-noise auditing realization tracking decision-value retention and information bits destroyed.
3. `hermeneia::tiebout_fiscal_sorting` — Exact two-group logarithmic public-goods sorting engine certifying strict Pareto gains for both high- and low-demand groups, Samuelson optimality, and the exact identity $\Delta W_{\mathrm{Tiebout}} = \bar{\theta}\, D_{\mathrm{KL}}(p_\theta \| \mathrm{Unif})$.
4. `urban::tiebout_jurisdiction_sorting` — Municipal fiscal-sorting realization reporting per-capita sorting dividends, heterogeneity KL divergence, and fiscal divergence ratios.

## Verification

- **Lean 4.36.0 (`#81`):** `formal/lean/Noetarium/BlackwellTiebout/BlackwellGarblingAndTieboutSortingLaws.lean` (35 pure-`Init` theorems, 0 Mathlib, 0 `sorry`, 0 warnings).
- **C++20 / SymPy / Workbench:** `-std=c++20 -O2 -DNDEBUG -Wall -Wextra -Werror -Wpedantic`, zero I/O, exact SymPy parity & Rooms `151–152`.
