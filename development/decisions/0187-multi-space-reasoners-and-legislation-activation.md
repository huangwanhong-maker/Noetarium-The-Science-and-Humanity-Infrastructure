# 0187. Concrete Multi-Space Semantic Reasoners, Offline Neural/LLM Grade-C Edge Adapters, and Activation of `domains/legislation`

- **Status:** Accepted, provisionally
- **Date:** 2026-11-29
- **Decided by:** Antigravity, executing Steps 4 and 5 on branch `legislation-formal-semantics` atop [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) and [the formal design record](../ideas/2026-11-29-formal-semantic-verification-and-legislation/design.md).

## 1. Context

[ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) established the Lean 4 + Mathlib4 verification bridge (`formal/lean/Noetarium/`), extended `foundations/kategoria` with factorisation, sheaves, procedural paths, and algebraic semantic-space contracts, and founded `foundations/hermeneia` with its contextual syntax-tree meta-framework and `ReasoningTrajectory` recording. Two milestones remained before humanist evolutionary legislation (Step 6):

1. **Step 4 — Concrete Multi-Space Semantic Reasoners:** demonstrating that heterogeneous reasoning models—both strictly non-metric algebraic/dynamical reasoners and real neural-network / local small-LLM prototypes—plug cleanly into `hermeneia`'s space-agnostic architecture without sacrificing formal verification, epistemic safety, or procedural-justice auditability.
2. **Step 5 — International Law Case Study (Juridical Reasoning and Legislative Drafting):** activating `domains/legislation` as a height-1 bridge over `domains/law` and `domains/policy`, and testing the complete stack end-to-end on a genuine, contested international-law regime: UNCLOS Article 121(3) read under VCLT Articles 31–33.

## 2. Decision

1. **Add three concrete non-metric multi-space reasoner adapters in pure C++20 (`foundations/hermeneia/reasoner/include/hermeneia/reasoner/adapters.hpp`).**
   - `QualitativeSheafReasoner` (`site_sheaf`, metric-free): evaluates FinSet presheaf local-to-global gluing and exact abelian Čech $\check{H}^1$ holonomy cycles while recording ordered patch-consultation `ReasoningTrajectory` traces.
   - `RelationalProceduralReasoner` (`relational`, metric-free): evaluates typed procedural path noncommutativity, coarse-record update-commutation obstructions vs minimal `Rel` lifting, spurious abstract trajectories, automatic coarsest stable refinement ($H/{\sim}$), and joint realisable archives.
   - `DynamicalAttractorReasoner` (`open_dynamical`, metric-free): performs exact relational reachability over `OpenSystemSpec` $(\Delta, \Omega, A)$, detecting absorbing basins, arrival-order semantic bifurcation, and channel-filtering voice silencing even when rival proceedings reach the same terminal ruling.
   - All three adapters declare `metric_lipschitz = false` and are capability-gated by `ReasonerRegistry`.

2. **Add real offline neural-network and local small-LLM semantic reasoners strictly at the Python edge (`api/python/science/neural_reasoner.py`).**
   - Pure C++20 foundations remain free of I/O, subprocesses, and neural dependencies.
   - `LocalEmbeddingLipschitzReasoner` executes cached local transformer encoders (`sentence-transformers/all-MiniLM-L6-v2` and `thenlper/gte-small`, `HF_HUB_OFFLINE=1`, `local_files_only=True`, zero downloads) on the unit sphere $\mathbb{S}^{383}$, bounds the cosine-margin diagnostic $f(z) = \langle w_+ - w_-, z \rangle$ by its exact Cauchy–Schwarz Lipschitz constant $L = \|w_+ - w_-\|_2 \le 2$, compares independent encoders via readout-preserving relation checks, and emits machine-checked Lean 4 theorems invoking `Noetarium.Category.lipschitz_threshold_certificate` / `lipschitz_enclosure_certificate`.
   - `LocalSmallLLMReasoner` executes a locally cached small LLM (`t5-small` by default, with optional larger cached models) under a `science.models`-compatible provider interface, clamps every output unconditionally to `Grade::C`, refuses silent repair when statutory disjuncts are omitted (routing to explicit `needs_review` referrals), and audits proposals via SHA-256 request-bound provider verification (`science.semantics.check_provider_submission`).

3. **Activate `domains/legislation` from `planned` to `draft` as a pure C++20 height-1 bridge over `domains/law` and `domains/policy`.**
   - `legislation::treaties` formalises UNCLOS 1982 Article 121(3) and VCLT 1969 Articles 31–33 (authentic EN/FR/ZH Grothendieck site, rival 7-component interpretation packages keeping institutional `AdoptionRecord` separate, normative subsumption via `law::norms` and `law::sources`, sheaf gluing and 4-forum Čech $\check{H}^1$ obstructions, survey-vs-reclamation noncommutativity and $H/{\sim}$ refinement, joint realisable archives, epistemic procedural-justice trajectories, and Lean 4 obligation export).
   - `legislation::drafting` models three concrete UNCLOS amending protocols (`P1` Disjunctive Clarity, `P2` Natural-Capacity Codification, `P3` Joint Maritime Stewardship Zone) and evaluates each across normative shifts, disturbed doctrinal assumptions, legacy registry sufficiency (`verify_sufficiency`), multilingual gluing, stakeholder voice trajectories, and `policy::change::assess` causal chains.
   - Keep `formal/lean/Noetarium/` strictly domain-independent by placing the Lean 4 international-law theorems under a separate `CaseStudies` library (`formal/lean/CaseStudies/UNCLOS121.lean`, 12 axiom-audited theorems, zero `sorry`).
   - Keep `api/cpp/science/semantics.hpp` domain-independent by placing the legislation JSON engine in `api/cpp/science/legislation.hpp`, `api/cpp/engines/legislation/main.cpp`, and `api/python/science/legislation.py`.

## 3. Alternatives Considered

- **Embedding neural inference inside `api/cpp/engines/semantics` or `foundations/hermeneia`.** Rejected: violates Noetarium's pure-core C++20 invariant and conflates probabilistic neural proposals with verified algebraic checks. Keeping neural and LLM adapters at the Python edge (`api/python/science/neural_reasoner.py`) with mandatory `Grade::C` clamping and Lean 4 Lipschitz / SHA-256 provider checks keeps verification strictly separate from search/proposal.
- **Merging UNCLOS theorems into `formal/lean/Noetarium/` or `api/cpp/science/semantics.hpp`.** Rejected: domain-specific legal models must not pollute domain-independent mathematical libraries. Separate `CaseStudies` Lean library and `api/legislation` engine preserve strict modularity.

## 4. Consequences

- `foundations/hermeneia` grows to 61 verified C++20 checks across its five modules.
- `domains/legislation` becomes an active `draft` height-1 bridge domain with 30 verified C++20 checks and zero dependency violations (`check-dependencies.mjs`).
- Real offline neural encoders, a local small LLM, pure C++20 jurisprudence and policy appraisal, real Lean 4 + Mathlib4 kernel verification, and standalone SVG proof diagrams now operate end-to-end on international law, leaving the architecture cleanly prepared for Step 6 (humanist evolutionary legislation via `heuresis` and `thesmos`).
