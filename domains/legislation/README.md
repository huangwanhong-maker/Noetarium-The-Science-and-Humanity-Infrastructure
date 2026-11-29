# Legislation

*Status: planned (2026-11-29; [ADR 0185](../../development/decisions/0185-lean-categorical-verification-and-hermeneia.md)).* The domain of lawmaking, treaty drafting, statutory revision, and humanist evolutionary legislation. It stands as a bridge at height 1 over `law` (norms, sources, authority, precedent, doctrine) and `policy` (evidence-based impact appraisal and theories of change), on the foundations `hermeneia`, `kategoria`, `apodeixis`, `tekmerion`, `archeion`, `thesmos`, and `heuresis`.

## 1. Purpose

Legislation is not merely the static analysis of enacted texts; it is the historical, contested, versioned transformation of norms that compresses a relational world into syntax while projecting desired futures. Keeping `domains/law` at height 0 (pure jurisprudence and judicial reasoning without policy or institutional dependencies) and placing `domains/legislation` as a bridge over `law` and `policy` mirrors `domains/diplomacy` (ADR 0132) and preserves Noetarium's acyclic domain order.

## 2. Planned Modules

| Module | Holds | Status |
|---|---|---|
| `drafting` | Statutes, treaties, protocols, and amendments as versioned syntax trees and categories of revisions; automated structural, categorical, and Lean-verified impact checks reporting disturbed interpretive packages and gluing obstructions (Step 5) | planned |
| `treaties` | Multilingual treaty authentication and reconciliation (VCLT Articles 31–33), reservations, interpretive declarations, and cross-jurisdiction sheaf gluing (Step 5, anchored on UNCLOS Article 121(3)) | planned |
| `evolution` | Humanist evolutionary legislation: MAP-Elites search (`heuresis`) over candidate amendments under explicit plural evaluative criteria, gated by `hermeneia` + `kategoria` + Lean 4 verification and sealed in `archeion`/`thesmos` for human deliberation (Step 6) | planned |

## 3. Dependencies

- Domains: `law`, `policy`.
- Foundations: `calx`, `morphe`, `apodeixis`, `kategoria`, `archeion`, `tekmerion`, `thesmos`, `heuresis`, `hermeneia`.
