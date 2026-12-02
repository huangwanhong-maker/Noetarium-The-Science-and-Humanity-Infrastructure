# Generative Wealth and Meta-Structure in Urban Design (Paper 1A)

**Author:** Wanhong HUANG (`huangwanhong@serendip.ngo`)

Formal theoretical treatise defining urban **Generative Wealth** ($G_W$) and open civic **meta-structures** within the Generative Relational (GR) research programme. Proves and deterministically verifies nine formal results across eight mathematical, stochastic, ablation, sensitivity, and live C++20 multi-scale suites (Master Seed `20261201`):

- **Theorem 1:** Stratum-labelled probabilistic generative bisimulation / exact Markov lumpability (24-state, 3-stratum GTS; Paige-Tarjan quotient), second-order stability on margin-$\eta$ cores, and zero-diagonal-projected endogenous multi-coalition consensus contraction.
- **Theorem 2 & Corollary 2.1:** Exact multi-stratum equivalence capture threshold ($p_{\mathrm{dom}} \ge 1 - \varepsilon/\bar{\Delta}_{-\mathrm{dom}}$), directed non-regression stratified quasi-gauge ($D_{\mathrm{just}}$), and cumulative baseline-anchored veto ($D_{\mathrm{just}}^{\mathrm{cum}}$) arresting Sorites creeping enclosure.
- **Theorem 3:** Relational-Poverty Participation Paradox across general Hill-$n$ cooperativity, exact scaffolding flux $s_{\mathrm{crit}}$, convex mobilization frontier, and Euler-Maruyama SDE Kramers escape ($N_{\mathrm{MC}} = 500$, multiplicative Lamperti/Freidlin-Wentzell quasipotential $38.6\times$ vs. additive reference $52.5\times$).
- **Theorem 4:** Unconditionally $[0, 1]$-invariant two-stratum competitive exclusion and strictly land-conserving protected reserves ($g_1 + g_2 \le 1$, zero hidden cross-subsidies) with 4-way policy ablation.
- **Theorem 5 & Proposition 6:** Exact bistable self-reproducing urban helix (exactly two simple positive equilibria proven via strict convexity of $Q(r)$), exact saddle separatrix, closed-form Bendixson-Dulac limit-cycle exclusion, Menck basin stability ($N = 2{,}500$), 3D slow-fast Tikhonov pacing-layer decoupling ($\nu_s > 0$ fixed, $\nu_f \to \infty$, $\gamma_{\mathrm{fast}} = 10.0, \beta_{\mathrm{wear}} = 0.08$, $O(\nu_s/\nu_f)$), and mean-centered Saltelli-Sobol global sensitivity ($N = 2{,}048$).
- **Theorem 7:** Nonconvex municipal allocation under continuous scaffolding production $K_i(s_i)$ across coupled binding-separatrix KKT ($N = 2$, $\nu_2 = 0.0866$) and dynamic-programming ($N = 12$ heterogeneous districts) benchmarks.
- **Proposition 8:** Live compiled C++20 cross-verification across `klimax::rg`, `klimax::normflow`, `klimax::registers` (subcritical quintic zombie normal form $m_s = 1.3715046$), `ploke::multilayer`, and `phainein::field` (broken-symmetry $r_v = +1.2$ urban 2-complex with non-trivial cultural matter field and Noether relational flux), paired with the Constitutional Anti-Manipulation Scope Firewall (Wanhong Huang's *Declaration of Permanent Political Neutrality*, Sections 3.5 and 3.6) refusing population-level behavioural steering.

## Companion Suite

- **Paper 1B:** *Testing Urban Generative Wealth Across Comparative City Cases* (`docs/discussion/2026-12-01-testing-urban-generative-wealth/`)
- **Global Report 1C:** *Global Report on Generative Wealth in Urban Design* (`docs/reports/2026-12-01-global-report-urban-generative-wealth/`)
- **Paper 2:** *The Gift as Generative Wealth in Relations and Diplomacy* (`docs/discussion/2026-12-01-gift-as-generative-wealth/`)

## Sealed SHA-256 Provenance Digests (Master Seed `20261201`)

| Artefact | SHA-256 |
| --- | --- |
| `data/metrics.json` | `e240a85e3353d988b4bba5f89e0e9b7f89cbc3e0dcba53bbd30b171a461d2b45` |
| `figures/fig_equivalence_capture.pdf` | `29ef1159d19cdaa91802b11060c98193bf4e9b2b79c165aaa59edc5f05a8e834` |
| `figures/fig_poverty_scaffolding.pdf` | `8a4f011e46ec5b582507e7ff1ad2033a18dc0224d2accc89b63dea40b5f6a416` |
| `figures/fig_exclusion_reserves.pdf` | `f2b9f870e99a4ce649302e4cf1d9efe9b853fe0cd76df2563fc11335bd6d853c` |
| `figures/fig_helix_reproduction.pdf` | `6013e6a3aa471ee79cbfeb61dde9cf02a743d20ec4fa92742017b33de3fe226f` |
| `figures/fig_urban_allocation.pdf` | `a9fedcd44556597c51e4c6d69ada84e38f69c47b9ce3e12726dd1b225680094e` |
| `figures/fig_cpp_klimax_ploke.pdf` | `df133bc75b2aeefac330d4a2a1c3608c0e9767ccac8f35da9e6c6e8a6f4b2535` |
| `figures/fig_cpp_phainein_ethics.pdf` | `1d917b91ef0d99d48c97740a922e5a5daf7c3572f62f945171dcbf1f97286a29` |

## Reproducing Verification and LuaLaTeX PDF Build

```powershell
# Full 8-suite verification + 7 vector PDF figures + WSL LuaLaTeX/BibTeX build:
powershell -NoProfile -File .\build.ps1

# Recompile PDF only from sealed data/metrics.json and figures/:
powershell -NoProfile -File .\build.ps1 -SkipSim
```

Outputs are written identically to `paper.pdf` and `Generative Wealth and Meta-Structure in Urban Design.pdf` (styled to the `Legal_Interpretation_Meta_Framework` academic template: `11pt`, `a4paper`, `margin=25mm`, `NimbusRoman` / `NimbusSans` / `DejaVu Sans Mono`, `\pagestyle{plain}`, `#983765` citation and URL links, unruled black section headings, and strict `0/0/0/0/0/0` LuaLaTeX + BibTeX log verification).
