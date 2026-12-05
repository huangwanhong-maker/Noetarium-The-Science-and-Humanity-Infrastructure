# 0214. GIS-Integrated Urban Generative-Relational History Material Database, `archeion::{events,preservation}`, and Complex Spacetime Integration

- **Status:** Accepted and implemented
- **Date:** 2026-12-05
- **Extends:** [ADR 0113](0113-archeion-and-the-law-domain.md), [ADR 0119](0119-the-archive-studio.md), [ADR 0120](0120-the-archive-studio-continued.md), [ADR 0123](0123-evidence-in-space-and-time.md), [ADR 0207](0207-the-record-of-events-and-its-spin-spacetime.md)
- **Decided by:** the user (requesting a project-based, event-centered, plurimetric 3D+1D GIS-integrated urban generative-relational history material database with multimodal holdings, relational dynamics visualization, complex spacetime integration, and `archeion` reuse/extension) and Antigravity.

## 1. Context

Historical material preservation, urban heritage stewardship, and living cultural dynamics are fragmented across static file vaults, 2D GIS shapefiles, and disconnected RDF catalogs. Reusing `foundations/archeion` (fixity, holdings, arrangement, provenance, custody, retention, access, packages, datasets) and `foundations/morphe` (worldline 2-complexes, cellular homology, spin-labeled spacetime) provides the exact three-register discipline of Wanhong Huang's Generative Relational Theory: holdings stay strictly in the manifestational register $M$, relations and persistent entities reside in $R$, and ultimate ontology $O$ remains open.

## 2. Decision

1. **Extend `foundations/archeion` (Decision 0006) without relaxing any invariant:**
   - `archeion::events`: plurimetric 3D+1D and complexified spacetime stamps (`wgs84_3d`, `cartesian_3d`, `manhattan_3d`, `chebyshev_3d`, `spherical_s2`, `hyperbolic_poincare`, `weighted_graph`, `complex_spacetime`; explicit height $z$ with vertical datum; Wick-rotated complex time $\tau = t + i\beta$), event-based corpus verification without silent repair, unmerged manifesting coincidences, and cellular 2-complex / spin-spacetime lowering via `morphe::topology`.
   - `archeion::preservation`: six target families, six preservation modes, historical witness verification, Proposition 10.1 trace-fibre identifiability, Grounds of Restriction (Req. 2.4 mandatory non-empty residue & Claim 3.1 non-rivalry of records), and seven-axis non-scalar Plural Preservation Profiles compared strictly via Pareto partial orders.
2. **Add C++20 Composition Engine and Python Bridge (`api/cpp/science/urban_history_corpus.hpp`, `api/python/science/urban_history_corpus.py`):**
   - Composes `archeion::{fixity, holdings, custody, provenance, packages, events, preservation}` with plurimetric GIS spatial fields, discrete Helmholtz-Hodge flow decomposition ($F = F_{\mathrm{grad}} + F_{\mathrm{curl}} + F_{\mathrm{harm}}$), $U(1)$ complex-phase gauge holonomy, Wick-rotated complex-spacetime propagator $U(\tau) = \exp(-i H_{\mathrm{rel}} t - \beta L_{\mathrm{Hodge}})$, order-sensitivity commutators, CIDOC-CRM / RiC-O / GeoSPARQL JSON-LD & Turtle RDF serialization, and BagIt RFC 8493 packaging.
3. **Add Project-Based Web GIS Application (`applications/chronotope-studio/`, port 9160):**
   - Project CRUD with content-addressed multimodal vault (`image/*`, `audio/*`, `video/*`, `text/turtle`, `application/ld+json`, `application/pdf`, `text/plain`), append-only `archeion` hash-chained journal, 2.5D/3D vertical-height GIS map with metric switcher and time scrubber, rotatable 3D worldline 2-complex and complex-spacetime $(t, \beta)$ visualizer, RDF linked-data graph inspector, and seven-axis Plural Preservation Dashboard.
4. **Enforce Standing Covenants:**
   - Zero CN or JP datasets; zero personal PII of living individuals (strictly public historical/civic/heritage/artistic entities); zero cross-unit scalar rankings; UNSD Australia and New Zealand strictly separated from Oceania excluding ANZ.
