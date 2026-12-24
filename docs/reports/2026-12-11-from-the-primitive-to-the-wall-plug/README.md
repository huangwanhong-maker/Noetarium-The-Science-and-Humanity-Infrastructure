# Technical Note: Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View

A technical note by Wanhong HUANG. Status: `draft`, prepared on 11 and 12 December 2026 and academically revised on 12 December for the author's review. The main title retains the author's selected form. The revision develops the argument, headings, abstract, mathematical conditions and diagrams while preserving the recorded study outputs.

- [Read the revised PDF](paper.pdf), 104 pages.
- The LaTeX source is [paper.tex](paper.tex), with the argument in [sections/](sections/).
- The text and diagrams use CC BY-NC 4.0; see [REPORT_LICENCE.md](REPORT_LICENCE.md).

## Scope and contribution

The paper examines energy claims for computing with physical dynamics. It relates an abstract task to a substrate through restricted encoding and readout, then accounts for the supporting processes required to produce an accepted result. Uncertainty, missing terms, reference algorithms, utilisation and accuracy remain explicit in the comparison.

The formal development distinguishes computational correctness, numerical verification, conditional energy accounting and empirical validation. It states the assumptions needed for monotone endpoint bounds and dependency-aware enclosures, examines biased and correlated repetitions, and specifies feasible parameter domains and shared variables. Worked examples derive representation-error bounds, refrigeration costs, lifetime allocation and the evidential meaning of finite confirmation samples.

The empirical material consists of the previously recorded simulator studies. The revised interpretation makes the core-share midpoint summaries explicit, qualifies first-order RMS error estimates and separates a nominal analogue-error target from unmodelled digital output error. Profile and device accounts remain conditional on declared inputs and their evidence grades.

## Academic revision

Headings identify analytical operations and structural roles. The abstract foregrounds the research problem, methods, principal findings and scope. Inventory counts remain where they identify the experimental design or quantitative evidence. Implementation identifiers that interrupted the main argument are collected in a traceability appendix.

Formal corrections address the sufficient role of contraction in reservoir stability, universality hypotheses, nonzero repetition counts, persistent error, bounded fabrication allocation, positive-load refrigeration, complementary-stage share bounds and the assumptions behind scaling and noise propositions. The paper also distinguishes real-arithmetic range results from the ordinary floating-point calculations used by the present implementation.

The representation diagram now separates abstract spaces from approximate agreement of their values. Signal, heat and supply paths are distinguished in the hardware schematic. Tall plots are divided into readable panels, with top-positioned floats and flowing catalogue tables. The AI disclosure records the original Claude workflow and Codex's parallel editorial and technical review, retaining the human author's sole scholarly responsibility.

## Source organisation

| Path | Role |
|---|---|
| `paper.tex`, `sections/` | Argument, formal results, interpretation, limitations and reproducibility |
| `sections/05a-verification.tex` | Task contracts, stochastic assumptions, feasible domains and comparative evidence |
| `sections/16-validation.tex` | Analytical worked examples, validation protocol and experiment-level traceability |
| `values.py`, `numbers.tex`, `tables/` | Numerical macros and result tables generated from the stored study record |
| `figures.py`, `figures/` | Figures drawn from the same stored results |
| `checks/verify_formal_examples.py` | Exact-rational and numerical checks of the constructed analytical examples |
| `checks/audit_revision.py` | Workspace source, compilation, density and frontmatter audit using native PDF extraction |
| `references.bib` | Scholarly references, including the added source for the echo-state-property clarification |
| `build.sh` | Example checks, result assertions, figure generation, bibliography, deterministic typesetting and audit |
| `paper.pdf` | Revised manuscript and its byte-identical human-titled companion |

The [study record](../../../research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/README.md), [theory note](../../../domains/physical-computing/theory/physical-computation.md) and decisions [0218](../../../development/decisions/0218-a-simulator-for-every-family.md), [0223](../../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md) and [0224](../../../development/decisions/0224-hardware-and-its-surroundings.md) document the underlying software and research design.

## Build and verification

From the repository root:

```sh
sh docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug/build.sh
```

The build reads the stored results. Rerunning the scientific experiments is needed when their models or inputs change; this editorial revision does not rerun them. The required environment includes XeLaTeX, BibTeX, the TeX Gyre and Latin Modern fonts, Python, matplotlib and Poppler's `pdftotext`.

The analytical examples receive reproducible arithmetic checks. Numerical macros and generated result tables are compared with their pre-revision versions. Source and compilation audits check the manuscript, bibliography, references, notices and page density. Figure and table pages receive separate visual inspection at 150 DPI. Temporary previews are kept outside the report and removed after inspection.

`SOURCE_DATE_EPOCH` defaults to 12 December 2026 at 00:00 UTC. After bibliography generation and cross-reference convergence, the last three typesetting passes must produce identical PDF hashes. The build synchronises `paper.pdf` and its titled copy. Auxiliary files and audit records remain in `.build/`.

The revised draft passes the source and layout audit with zero compilation warnings. All 20 analytical-example checks pass, the 76 cited keys match the compiled bibliography, and 55 pages received visual inspection at 150 DPI. The numerical macros and 26 generated result tables are byte-identical to their pre-revision versions. The final three PDF passes are byte-identical. These checks concern the revised document and its analytical examples; scholarly acceptance remains with the author. The local validation record is `.build/revision-validation.json`.
