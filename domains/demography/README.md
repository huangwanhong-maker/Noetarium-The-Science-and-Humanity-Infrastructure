# Demography

*Status: draft (2026-11-08).* The domain of populations by age: their deaths, births and growth. It is the first domain on the foundation peira ([ADR 0085](../../development/decisions/0085-demography-on-peira.md)), whose designs and cohorts it uses. It is a field at height 0, standing on the foundations alone, C++ from the start.

## 1. Purpose

A population is a stock renewed by births and drained by deaths and migration, structured by age. Demography holds the objects that describe it:
- the life table, a population's mortality as a cohort would live it;
- the rates of reproduction;
- the projection of a population by age, and the stable population it tends to.

What is general belongs to peira's `cohorts` and is used here, not written again:
- the person-time and events of the Lexis diagram;
- rates with exact intervals;
- standardisation.

Its theory note, [theory/demography.md](theory/demography.md), states and proves what the code relies on.

## 2. Modules

| Module | Holds | Status |
|---|---|---|
| `lifetable` | The period life table from death rates (a_x by default, or exact for a constant hazard); rates read from peira's Lexis diagram; death rates standardised through peira; Arriaga's decomposition of a difference in life expectancy | draft: 9 checks |
| `fertility` | The total, gross and net reproduction rates; the mean ages at childbearing | draft: 4 checks |
| `projection` | The Leslie matrix (Keyfitz's first row), projection, the stable population (λ, r, its structure, R₀), Lotka's intrinsic rate | draft: 9 checks |
| `health` | Years lived in health and in dependency ([ADR 0105](../../development/decisions/0105-social-provision.md)): Sullivan's health expectancy from a life table and a prevalence by age bands, with its sampling error; the life course of an age-classified absorbing Markov chain of health, dependency and death, its expected years in each state by calx's fundamental matrix, which equals Sullivan's in a stationary population (checked exactly). On Eurostat's tables it reproduces the published healthy life years at 65 to a median of 0.10 years | draft (13 checks) |
| `mortality` | Parametric Gompertz–Makeham hazard, survival, exact modal age at death, doubling time, profiled parameter fitting, and Lee–Carter (1992) bilinear SVD log-mortality decomposition & random-walk-with-drift forecasting (`mortality/include/demography/mortality/mortality.hpp`) | draft (15 checks) |
| `migration` | Rogers–Castro (1981) 7/9-parameter multi-exponential migration age schedules (exact labor peak age, Gross Migraproduction Rate), exact demographic balancing equation, and open-population cohort-component step (`migration/include/demography/migration/migration.hpp`) | draft (10 checks) |
| `decomposition` | Kitagawa (1955) exact crude-rate rate/composition decomposition with Simpson's-paradox detection, Keyfitz (1977) life-table entropy $H$, and Vaupel–Canudas-Romo (2003) lifespan disparity $e^\dagger$ (`decomposition/include/demography/decomposition/decomposition.hpp`) | draft (11 checks) |
| `households` | UN (1973) headship-rate household projection ($\bar{s} H \equiv P$), square-root and OECD-modified equivalence scales, equivalized income, and exact subadditive pooling surplus (`households/include/demography/households/households.hpp`; [ADR 0292](../../development/decisions/0292-musical-form-households-pangenomes-and-biopolymers-wave9.md)) | draft (9 checks) |

## 3. Checks

`node domains/demography/tests/run-tests.mjs` builds and runs 22 checks against closed forms and exact identities:
- a constant hazard reproduced exactly (e_x = 1/m);
- the life table's identities;
- Arriaga's contributions summing to the difference in e_0;
- rates from peira's Lexis diagram of simulated lives;
- NRR = GRR without deaths;
- the characteristic equation, the stable eigenvector and ergodicity;
- λ > 1 exactly when R₀ > 1, and R₀ = NRR exactly;
- Lotka's r against the matrix's.

## 4. Dependencies

peira (`cohorts`), tyche (`probability`, through peira), calx (`solvers`, `verification`); morphe and physis as the siblings' order requires. No domain.

## 5. References

Graunt (1662); Halley (1693); Lotka (1939); Leslie (1945); Keyfitz (1964); Lopez (1961); Chiang (1984); Arriaga (1984); Breslow and Day (1987); Preston, Heuveline and Guillot (2001), *Demography: Measuring and Modeling Population Processes*; Keyfitz and Caswell (2005), *Applied Mathematical Demography*.

## 6. Open Questions

- Which real tables come first: the Australian Bureau of Statistics' life tables for Melbourne's state, or the UN's World Population Prospects for every country? The Earth Atlas and the Urban Science Workbench already hold populations on grids.
- Epidemiology, planned on demography, will need incidence and prevalence on the same Lexis diagram.
