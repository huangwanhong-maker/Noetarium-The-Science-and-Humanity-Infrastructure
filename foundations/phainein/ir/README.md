# phainein::ir

GR Manifestational Intermediate Representation (IR): a typed 2-dimensional CW complex (`ManifestComplex`) unifying event topologies across Noetarium foundations without modifying upstream libraries.

## Key Abstractions

- **3 Pure GRT Primitive Face Kinds (`FaceKind`):**
  - `Coupling` — causal, observational, or interpretive link face,
  - `Stabilization` — corroboration, custody, or replication face anchoring couplings,
  - `BoundaryExclusion` — explicit boundary exclusion (`SilentGap`, `DefeatedRival`, `DeonticFence`, `PartialIdBound`).
- **Bulk–Boundary Duality (`ManifestBoundary`):** extracts the stable operational readout of the open boundary $\partial\mathcal{E}$ (`boundary_occasions`, `boundary_edges`, monotone meet `aggregate_grade`, cautious `aggregate_standing`, `max_vintage_lag`, `stabilized_fraction`, `has_silent_gap`, `deontic_clean`, and deterministic SHA-256 `digest_hex`).
- **Evolutionary Local Foam Moves:**
  - `split_face` — retriangulates a 2-cell along an interior chord into two closed oriented sub-faces, preserving cellular boundary sum and Euler characteristic $\chi$,
  - `flip_face_annotation` — updates grade, spin polarity, and standing while invalidating stale digests,
  - `glue` — topologically identifies shared occasions across two complexes, forming genuine glued cycles and surfacing cross-complex shared origins.
- **Diagnostics & Fixity (`StructuralDiagnostics`):** lossless projection `to_cw()` into `morphe::topology::CWComplex`, exact $\chi$ and Betti numbers via `morphe::topology::betti`, unstabilized coupling detection, shared-origin face pair detection, and 64-hex SHA-256 fixity via `archeion::fixity::sha256_hex`.
