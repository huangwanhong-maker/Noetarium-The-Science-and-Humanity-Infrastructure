# Chronotope Studio

*Status: draft (2026-12-05; [ADR 0214](../../development/decisions/0214-gis-urban-relational-history-corpus-and-archeion-events.md)).* A project-based, GIS-integrated urban generative-relational history material database and complex-spacetime visualization workbench. Port 9160.

## 1. Purpose

Chronotope Studio organizes urban historical materials, cultural heritage records, and relational dynamics as event-centered corpora:

- **Project-based corpus management.** Create, open, duplicate, export, and archive independent corpus projects backed by SQLite metadata, an immutable content-addressed material vault (`holdings/<sha256>`), and an append-only `archeion` hash-chained JSONL journal (`journal.jsonl`).
- **Event-based items in plurimetric 3D+1D and complexified spacetime.** Every event item records space `(x, y, z)` (with explicit vertical height datum `agl_m`, `msl_m`, `floor_level`, `subsurface_m`, or `abstract_z`), spatial uncertainty, temporal bounds `[t_start, t_end]`, optional complex-spacetime memory depth `beta_imag` ($\tau = t + i\beta$), participating persistent entities, typed relational assertions (with valence, strength, complex phase $\theta$, epistemic grade `A`/`B`/`C`, standing, and attribution), state transitions, interpretive conventions, and multimodal holdings.
- **Multimodal materials.** Attach, verify by SHA-256 fixity, inspect, and preview images, audio (native player + waveform), video (native player), RDF documents (Turtle / JSON-LD parsed into triples & graph), PDFs, and texts without conflating stored manifestations with historical subjects.
- **GIS, 2-Complex, and Complex-Spacetime Dynamics Visualization.**
  - Interactive 2D / 2.5D isometric GIS map with vertical $z$-height extrusion pillars, historical epoch time scrubber, click-to-place event authoring, Helmholtz-Hodge flow currents (gradient vs. reciprocal curl circulation), and live metric switcher (`WGS-84 3D`, `Cartesian 3D`, `Manhattan 3D`, `Chebyshev 3D`, `Spherical S2`, `Poincaré Hyperbolic`, `Weighted Graph`, `Complex Spacetime`).
  - Interactive rotatable 3D Worldline 2-Complex ($\mathcal{K}$ / $\hat{\mathcal{K}}$) and Complex-Spacetime $(t, \beta)$ canvas showing entity worldlines, relational 2-cell lenses, $H_1$ archival silence count, frustrated triangles, $U(1)$ phase holonomy, and propagator $U(t, \beta) = \exp(-i H_{\mathrm{rel}} t - \beta L_0)$.
  - Linked-data RDF / CIDOC-CRM 7.1.3 / RiC-O / GeoSPARQL 1.1 graph inspector & exporter, BagIt RFC 8493 packager, and non-scalar seven-axis **Plural Preservation Profile** dashboard.

## 2. Running It

```bash
python3 applications/chronotope-studio/serve.py --port 9160
```

Open `http://127.0.0.1:9160/`. Includes starter project generators built from real cached non-CN, non-JP urban heritage corpora (Melbourne Hoddle Grid Victorian Heritage Register & CLUE 3D events; New York Financial District LPC landmarks, film permits, and civic events; Freetown coastal flood-resilience wards) plus blank projects.

## 3. Checks

```bash
python3 applications/chronotope-studio/tests/test_chronotope_studio.py
```

Verifies project creation, event & multimodal upload (image/audio/video/RDF), SHA-256 fixity & tampering detection, hash-chained journal verification, live C++20 `urban_history_corpus` audit, 2-complex homology, plurimetric verticality ablation, Helmholtz-Hodge + complex-spacetime dynamics, CIDOC-CRM/GeoSPARQL RDF export, and BagIt RFC 8493 packaging.
