# Testing Urban Generative Wealth Across Comparative City Cases

Comparative empirical testing, quasi-experimental street-activation panels, strictly bounded policy counterfactuals, and live C++20 cross-verification accompanying *Generative Wealth and Meta-Structure in Urban Design* (Paper 1A) and preceding the 205-page expanded companion monograph *Global Report on Generative Wealth in Urban Design* (Global Report 1C, extending the 45-page initial Global Report draft).

## Structure

- `paper.tex`: Main LuaLaTeX manuscript source styled to the `Legal_Interpretation_Meta_Framework` academic template (`11pt`, `a4paper`, `margin=25mm`, `NimbusRoman` / `NimbusSans` / `DejaVu Sans Mono`, `\pagestyle{plain}` with no running header or top rule, `#983765` citation and URL links, unruled black section headings, understated neutral callout boxes).
- `sections/`: Modular manuscript sections (Abstract, Frontmatter, Sections 1--10, and Appendix A provenance and cryptographic audit).
- `references.bib`: 92 verified scholarly entries (8.7% programme self-citations, 100% cited, 0 BibTeX warnings).
- `code/analyze_cities.py`: Reproducible Python + live C++20 verification pipeline (Master Seed `20261201`) auditing ten official municipal, electoral, census, time-use, platform, property-sales, and street-sensor archives across six analytical suites (with 18-district-stratified Warsaw bootstrap, 1,000-draw Rademacher wild-cluster bootstrap, and Sun--Abraham 2021 staggered-DiD checks) and a formal twelve-test falsification scorecard (`H01--H12`: 8 Supported, 4 Partial / Scale-Dependent).
- `code/plot_figures.py`: Generates all eight multi-panel 300-DPI vector PDF figures in `figures/`.
- `data/city_metrics.json`: Sealed 100%-finite empirical, econometric, counterfactual, and C++20 verification payload (`932,908` B, SHA-256 `c1cb765dfa5bb65782a310da9e8b20a90fadfecb4bb62265d8476e09d86fd41e`).
- `build.ps1`: Reproducible WSL `lualatex` + `bibtex` build script (`-SkipAnalysis` skips re-running `code/analyze_cities.py`), producing byte-identical `paper.pdf` and `Testing Urban Generative Wealth Across Comparative City Cases.pdf` with strict `0/0/0/0/0/0` log hygiene verification (`0` errors, `0` Overfull, `0` Underfull, `0` LaTeX/package/font/BibTeX warnings).
