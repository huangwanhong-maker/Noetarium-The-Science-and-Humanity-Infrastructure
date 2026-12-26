# ADR 0331: Wave AJ Meta-Foundations — Stabilizer-Dissipative Relays, Embodied Participation, Cotranscriptional Dual-Fields & Metapopulation Windows

- **Status:** Accepted (`2026-12-26`)
- **Scope:** `klimax::stabilizer_dissipative_relay`, `hermeneia::embodied_participation_interfaces`, `ploke::cotranscriptional_dual_field`, `phainein::metapopulation_coupling_window`
- **Formal Proofs:** `formal/lean/Noetarium/RelayParticipation/RelayAndParticipationLaws.lean` (`P01`–`P35`), `formal/lean/Noetarium/CotranscriptionalMetapop/DualFieldAndMetapopLaws.lean` (`D01`–`D35`)

## Context & Decision
Mechanize the core domain-neutral algebraic and nonequilibrium-physics operators of Noetarium's Pillar 3 programme (`ADR 0279`, `ADR 0305`, `ADR 0306` v2.0, `ADR 0307` v2.0) directly inside the non-submodule pure-C++20 meta-foundation layer (`foundations/{klimax, hermeneia, ploke, phainein}`), with standalone pure-`Init` Lean 4.36.0 certification (`+70` theorems -> `1,370`).
