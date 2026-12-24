# Editorial source record — peira, 8 November 2026

## Scope

- Baseline: d121463696c40b701c219dfde6dbf31527cf5fd8, the previous Studio article's reviewed endpoint.
- Reviewed root: 4702b286d40bc536dcfeaad276d70a79f6b1cb1f.
- One new root commit: peira: a foundation of designs and the mechanisms of observation (ADR 0082).
- Pinned peira submodule: f22f90fa521ae3d4c35c1e31388a9efec40ef4a8; local checkout matched that pin and was clean at inspection.
- Peira commit: peira founded: designs and the mechanisms of observation (decisions 0001-0003).
- Draft article only; no commit, push, publication or modifications to application/library code.

## Source review

Root sources read at the root commit:
- development/release-notes/2026-11-08.md
- development/decisions/0082-peira-designs-and-the-mechanisms-of-observation.md
- .gitmodules and git ls-tree for the submodule pin.

Peira sources read at its pinned commit:
- README.md and development/release-notes/2026-11-08.md
- design/README.md
- randomisation/README.md
- weighting/README.md
- surveys/README.md
- survival/README.md
- missing/README.md
- docs/theory.md
- design/include/peira/design/power.hpp (targeted inspection)
- randomisation/tests/check_randomisation.cpp
- weighting/tests/check_weighting.cpp (targeted inspection)
- missing/tests/check_missing.cpp
- survival/tests/check_survival.cpp (targeted inspection)
- survival/tests/fixtures/make_survival_fixtures.py
- survival/tests/fixtures/values.txt

These sources support the six-module scope, C++20/MIT/draft status, shared observation-mechanism framework, actual test structures, approximation limits, and planned-versus-implemented boundary.

## External primary and author-maintained sources

- Bang, H. and Robins, J. M. (2005), Doubly Robust Estimation in Missing Data and Causal Inference Models:
  https://onlinelibrary.wiley.com/doi/10.1111/j.1541-0420.2005.00377.x
  Supports the conditional robustness property. Article also retains the overlap/confounding assumptions stated in peira's theory note.
- Stef van Buuren, Flexible Imputation of Missing Data, Why and when multiple imputation works:
  https://stefvanbuuren.name/fimd/sec-whyandwhen.html
  Author-maintained account of Rubin pooling and within-/between-imputation uncertainty.
- Statsmodels duration documentation:
  https://www.statsmodels.org/stable/duration.html
  Confirms right-censored duration interpretation and standard survival methods.
- Lifelines survival documentation:
  https://lifelines.readthedocs.io/en/latest/Survival%20analysis%20with%20lifelines.html
  Consulted for Kaplan–Meier and censoring context.

Access date: 8 November 2026. Direct opening of https://github.com/huangwanhong-maker/peira returned a web-tool cache miss. Commit-pinned Git objects are verified locally; public HTTP availability is not asserted.

## Editorial interpretation and limits

- This release packages established statistical methods. No claim of discovering these estimators or proving novel theorems is made.
- The library is a draft foundation, not an already integrated graphical clinical, cohort or research-protocol application.
- Power/sample-size functions use normal approximations. The article does not give study-specific sample-size advice.
- Fisher tests enumerate only small enough designs; larger cases draw assignments.
- The doubly robust property's model-correctness conditions do not replace identification assumptions, including no unmeasured confounding and overlap.
- Survey weighting is not presented as automatically fixing all nonresponse or sampling biases.
- Missing-data procedures are described with their assumptions; they do not recover unknowable values with certainty.
- The 89-check total is project-reported. This writing task inspected tests and fixtures but did not build or rerun the C++ suite.
- No blanket 1e-14 precision claim: survival test tolerances range across methods (for example Kaplan–Meier survival 1e-14 relative, Cox reference comparisons as loose as 1e-7). Reference outputs also differ between packages. Agreement is implementation evidence, not independent study validation.
- Eight units, four assigned per arm, give 70 possible assignments; this is a synthetic exhaustive check, not an empirical experiment.
- Clinical fields are mentioned only as possible methodological users. No clinical effectiveness, certification or deployment is claimed.
- Quasi-experiments, graphs, cohorts, synthesis, sequential methods, sensitivity and protocols remain planned in peira. Existing methods in other libraries are not described as already migrated.
- Scientific, educational and public benefits are prospective editorial interpretations, not measured outcomes.
- No invented quotations, interviews, endorsements or peer-review claims.

## Cover illustration

The new root commit adds no gallery images and does not modify docs/gallery.md. Existing screenshots were not reused as evidence of new functionality.

An original explanatory diagram was created with matplotlib:
- assets/2026-11-08-peira-observation-mechanisms.py
- assets/2026-11-08-peira-observation-mechanisms.png
- assets/2026-11-08-peira-observation-mechanisms.svg

All marks are synthetic and illustrative. The graphic distinguishes observed from unobserved information in assignment, sampling, limited follow-up and missing measurements. It contains no study results and is explicitly labelled as an editorial illustration, not a screenshot.

The cover URL field is intentionally empty because this newly created local illustration has not been hosted. Metadata supplies the local PNG and SVG paths and an upload note.

## Validation

- Publishing JSON parses; title, summary, date, category and all end credits match.
- Approximate article-package word count: 1085; summary: 52 words.
- All 8 commit-pinned article links resolve to local Git objects; peira pin matches the root tree.
- Exactly one new root commit is in scope; HEAD remained at the reviewed endpoint.
- PNG opens and verifies at 2400 by 1500 pixels; SVG parses; final illustration visually inspected for labels, clipping and correct conceptual distinctions.
- Illustration hashes:
  - docs\news\assets\2026-11-08-peira-observation-mechanisms.png: SHA-256 `e8396c4b4a0dfe21594157cb1bcfff2f175dd35e87d44c7e3e6a8ff27df935d3`.
  - docs\news\assets\2026-11-08-peira-observation-mechanisms.svg: SHA-256 `cf8d01cad4743564d3343c7e895903d8e0533f9cd9f71f025e1edf75c57d7f59`.
  - docs\news\assets\2026-11-08-peira-observation-mechanisms.py: SHA-256 `7dd4cc14e405d5240a26a67e4c16f1834f357c49c8cd1ef9d80ac927bcc1277a`.
- The cover has a local file reference and no invented hosted URL.
- Only the new news package and its illustration/source files were created; existing drafts and library code were preserved.
- Editorial checks only: no new claim that the 89-check library suite was run in this task.
