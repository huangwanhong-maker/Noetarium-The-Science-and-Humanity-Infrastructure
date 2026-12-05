# Global Report on Generative Wealth in Urban Design

Book-length global report scaling the Generative Relational theory of urban Generative Wealth ($\GW$) across 217 countries, 2,367 cities, and 989\,MB of official cloud and local datasets.

## Structure

- `paper.tex` — main book-length XeLaTeX report source (`report` class).
- `chapters/` — front matter, Executive Summary, Chapters 1--8, and Technical & Data Provenance Appendix.
- `code/analyze_global_cloud.py` — reproducible empirical engine analyzing all six cloud archives (`UNSD SDG 11/16`, `UNDP HDR 2025`, `BIS Property Prices & DSR`, `World Bank PIP & 1,000 IBRD/IDA Projects`, `IMF Fiscal Space`, `Eurostat Housing Overburden & Local S1313 COFOG`, `ND-GAIN 2026`, `INFORM`, `IDMC`, `ERA5`, `CMIP6 SSP2-4.5`) plus local `WDI_CSV.zip` and `eurostat-s1313.json`.
- `data/global_metrics.json` — complete audited quantitative record backing every table, figure, and statistical claim.
- `figures/` — eight publication-grade multi-panel empirical and scenario figures.
- `build.ps1` — automated Python + XeLaTeX + BibTeX build script producing `paper.pdf` and `Global Report on Generative Wealth in Urban Design.pdf`.
