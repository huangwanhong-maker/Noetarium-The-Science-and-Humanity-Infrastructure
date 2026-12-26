# ADR-0389: Merton Continuous-Time ICAPM HJB & Kramers-Kronig Causal Dispersion (Wave CP, Ops 189–190)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Modules:** `klimax::merton_icapm_hjb` -> `economics::merton_consumption_portfolio` (Op 189); `ploke::kramers_kronig_causal_response` -> `economics::causal_macro_impulse_response` (Op 190)
- **Lean Spine:** `formal/lean/Noetarium/MertonKramersKronig/MertonHjbAndKramersKronigLaws.lean` (#104, 70 pure-Init theorems)

## Decision
Implement exact closed-form CRRA continuous-time HJB portfolio/consumption control (`pi* = (mu-r)/(gamma*sigma^2)`, exact HJB cancellation) paired with exact Lorentzian Kramers-Kronig causal dispersion (`chi'(0) = chi_0`, exact Hilbert-transform `f`-sum rule), strictly zero-I/O in C++20.
