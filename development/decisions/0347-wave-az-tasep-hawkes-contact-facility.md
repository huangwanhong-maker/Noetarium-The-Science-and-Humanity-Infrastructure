# ADR 0347: Wave AZ — Open-Boundary TASEP Matrix Product Ansatz, Hawkes Branching, 5D Contact Thermodynamics, and Strategyproof Facility Location

- **Status:** Accepted
- **Date:** 2026-12-26
- **Context:** Advances the Octal-256 foundational expansion by implementing four exact algebraic-physics primitives across `klimax`, `phainein`, `ploke`, and `hermeneia`.
- **Decision:** Add header-only, zero-I/O C++20 modules `klimax::tasep_matrix_product`, `phainein::hawkes_self_exciting`, `ploke::contact_thermodynamics`, and `hermeneia::facility_location_no_money`, certified by Lean 4.36.0 pure-`Init` libraries #56 (`TasepAndHawkesLaws.lean`, 35 theorems) and #57 (`ContactAndFacilityLaws.lean`, 35 theorems).
- **Consequences:** All four modules satisfy strict `-Wall -Wextra -Werror -Wpedantic` compilation, exact closed-form conservation and approximation bounds, and zero external dependencies.
