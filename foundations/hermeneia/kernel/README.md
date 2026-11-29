# hermeneia::kernel

Core epistemic data structures for space-agnostic semantic reasoning:

- `Grade` (`A` theorem-proved, `B` structurally/empirically audited, `C` unverified proposal / heuristic / LLM output),
- `AssumptionTag` (named, typed interpretive assumption with interpreter, canon, source reference, and grade),
- `InterpretationPackage` (7-component auditable package carrying semantic space id, interpreter identity, assumptions, formal case text, procedural traces, metric-free categorical declarations, and provenance metadata),
- `package_digest` (deterministic SHA-256 content digest computed via `archeion::digest`),
- `FeedbackEntry` and `FeedbackLog` (bidirectional counterexample feedback loop from verification back to interpretation revision).
