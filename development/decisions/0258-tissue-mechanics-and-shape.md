# 0258. Tissue mechanics and shape

- **Status** Proposed
- **Date** 2026-12-18
- **Scope** [Developmental biology](../../domains/developmental-biology/), following [0061](0061-the-domains-of-life.md)

## Context

The planned domain includes morphogenesis and growth. The same planar
positions can describe a mechanical configuration in physical units or a
specimen whose shape is compared across sizes and orientations. These
uses require different invariances. A scaling changes the mechanical
energy, while geometric morphometrics removes scale and keeps centroid
size as a separate measurement.

## Decision

1. Place the oriented sheet model, its energy derivatives and explicit
   changes to cell boundaries in [tissues](../../domains/developmental-biology/tissues/).
   Reuse planar predicates from physis. Validate each trial geometry.
2. Place the quotient geometry of labelled landmarks, fitted tangent
   components and allometry in [growth](../../domains/developmental-biology/growth/).
   Use the calx symmetric eigensolver. Fit the reference shape on the
   training sample and preserve it when projecting new observations.
3. Keep both C++20 targets usable on their own with these foundations.
   Retain the declared relationship to cell biology for future model
   coupling. Derive test cases from small synthetic configurations and
   provide a separate symbolic and numerical calculation.

## Consequences

A caller can inspect energy changes across a neighbour exchange or cell
division. A landmark fit can preserve left and right differences. Neither
operation chooses a biological time scale or establishes that landmarks
correspond across specimens. Three-dimensional mechanics, automatic
event timing and inferred correspondences require additional models.
