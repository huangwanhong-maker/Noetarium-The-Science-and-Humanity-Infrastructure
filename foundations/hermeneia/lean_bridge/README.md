# hermeneia::lean_bridge

Pure C++20 codec bridging `hermeneia::kernel::InterpretationPackage` to Lean 4 proof obligations and axiom-audited verdicts:

- `export_package_obligations(...)` emits self-contained Lean 4 files importing `Noetarium`, in either explicit-hypothesis mode (zero custom axioms) or tagged-axiom mode (one declared axiom per `AssumptionTag`),
- `verify_package_certificate(...)` parses Lean 4 output via `apodeixis::lean::parse_certificate` and converts it into a provenance-bearing `apodeixis::kernel::Verdict` plus structured `FeedbackLog` entries on error, `sorryAx`, or undeclared custom axioms.
