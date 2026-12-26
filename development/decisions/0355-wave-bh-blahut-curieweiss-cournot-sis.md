# ADR 0355: Wave BH — Blahut-Arimoto Water-Filling Capacity, Curie-Weiss Mean-Field Herding, Singh-Vives Oligopoly Duality, and Spectral SIS Hub Fragility

- **Status:** Accepted
- **Date:** 2026-12-26
- **Context:** Advances the Octal-256 foundational suite to 248 modules with four information-theoretic, statistical-mechanics, oligopoly-duality, and network-epidemiology primitives across `phainein`, `klimax`, `hermeneia`, and `ploke`.
- **Decision:** Add header-only, zero-I/O C++20 modules `phainein::blahut_arimoto_capacity`, `klimax::curie_weiss_mean_field`, `hermeneia::cournot_bertrand_duality`, and `ploke::spectral_sis_epidemic_control`, certified by Lean 4.36.0 pure-`Init` libraries #64 (`CapacityAndCurieWeissLaws.lean`, 35 theorems) and #65 (`CournotAndSisLaws.lean`, 35 theorems).
- **Consequences:** All four modules satisfy strict `-Wall -Wextra -Werror -Wpedantic` compilation, exact closed-form fixed-point and duality theorems, and zero external dependencies.
