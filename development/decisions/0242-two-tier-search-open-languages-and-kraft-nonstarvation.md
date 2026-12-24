# 0242. Two-Tier Search-Oriented Self-Evolving Open Languages, Four-Tag Reply Firewalls, and Kraft--Chaitin Non-Starvation (`science.search_open_language` and `Noetarium.Semantics.SearchOpenLanguage`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 5 of the Open Formalisms research program (`P17`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library),
  - [ADR 0228](0228-open-cic-maintained-claims-accuracy-transport-and-succession.md) (`Noetarium.Semantics.OpenCIC` external currency and staged micro-kernel succession),
  - [ADR 0232](0232-mortal-invariants-redundancy-floors-and-quarantine-membranes.md) (`Noetarium.Semantics.MortalInvariants` observation-fiber breaches and blast-radius membranes),
  - [ADR 0238](0238-humanist-evolutionary-algorithms-standing-and-amendment-firewalls.md) (`Noetarium.Social.HumanistGovernance` standing firewalls and constitutional bounds).

## 1. Context

Formal languages built solely as static post-hoc proof checkers encounter five structural obstructions when coupled to open search loops, self-evolving macro libraries, and live external environments:

1. **Depth-vs.-Branching Reversal (`2,047` vs. `69,905` nodes):** Naive macro learning adds every observed sub-derivation into a flat search dictionary to shorten proof depth. Because complete `b`-ary tree volume obeys `(b - 1) * treeNodes b d = b^(d + 1) - 1`, raising branching `b` to shave depth `d` frequently inflates total search volume catastrophically. Specifically, cutting `6` levels of depth (`d = 10 -> 4`) by inflating branching `b = 2 -> 16` expands the search tree from `2,047` nodes to `69,905` nodes (a `34.15x` blowup). More generally, whenever `b >= 2` and `b^(d + 1) <= b'^d'`, the shallower high-branching tree strictly exceeds the deeper low-branching tree.
2. **Exponential DAG-to-Tree Macro Expansion Blowup:** An `n`-stage duplicating macro chain (`m_0 = atom`, `m_{k+1} = pair m_k m_k`) requires only `n + 1` shared definitions as an acyclic macro telescope (`dupDAG n`), yet unfolds eagerly into `2^n` expanded leaves and `2^(n + 1) - 1 = treeNodes 2 n` total AST nodes (`15` shared DAG nodes vs. `16,384` expanded leaves and `32,767` AST nodes at `n = 14`, a `1,092.3x` leaf blowup). Structure-sharing DAG elaboration is mandatory to prevent elaboration-time blowups.
3. **Conservative Core Fragility Under Macro Elaboration (`E(t[theta]) = E(t)[E(theta)]`):** Extending a language with Tier-2 surface macros (`letMacro`, `dupBranch`) breaks existing Tier-1 core tactics unless the elaboration functor `E : SurfTerm -> CoreTerm` preserves obligation telescopes conservatively, retracts the Tier-1 core identically (`E(embedCore c) = c`), and commutes strictly with simultaneous typed substitutions (`E(t[theta]) = E(t)[E(theta)]`).
4. **External Reply Conflation Across Deduction and Abduction (`hint / cert / obs / attrib`):** Coupling formal search to neural proposers, simulators, and physical instruments mixes four epistemically incompatible reply types. Without a strict four-tag firewall restricting kernel theorem admission exclusively to trusted-checker-verified `cert` replies, plausible unverified `hint` or raw `obs` shortcut claims leak unsound theorems into the kernel, whereas overly rigid closed kernels discard `obs` signals needed for open-world abductive discovery and staged signature extension.
5. **Best-First Queue Starvation vs. Kraft--Chaitin Online Non-Starvation (`s_i + 2^{l_i} T_i`):** Single-queue greedy best-first schedulers (`Aesop`-style) suffer tail-latency starvation whenever heuristic traps or sign-flipping empirical transitions assign poor priority scores to the true branch. Mapping online branch allocations with code lengths `l_i` (`sum 2^{-l_i} <= 1`) via constructive prefix-free binary codes into least-significant-bit dyadic arithmetic progressions `t = s_i + 2^{l_i} * m` (`s_i < 2^{l_i}`) yields collision-free online scheduling where every branch receives exactly `k` execution slots within `2^{l_i} * k` ticks (and at least `k` slots in every shifted window `[t_0, t_0 + 2^{l_i} * k)`).

## 2. Decision

Adopt a Two-Tier Search-Oriented Open Language architecture paired with a genuine `F2` Lean 4.36.0 formalization and a reusable Python scientific engine inside the Science workspace:

1. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Semantics/SearchOpenLanguage.lean`](../../formal/lean/Noetarium/Semantics/SearchOpenLanguage.lean) (`namespace Noetarium.Semantics.SearchOpenLanguage`)
   - Contains `20` machine-checked, zero-`sorry`, zero-`F0`-lookup-table, zero-custom-axiom theorems (`propext`, `Classical.choice`, `Quot.sound` only, with `obs_lawfully_updates_abductive_priority` depending on zero axioms; verified read-only via `lake env lean` with `0` errors and `0` warnings):
     - *Depth-vs.-Branching Reversal (4 theorems):* `treeNodes_geom_formula`, `treeNodes_strictMono_depth`, `branching_beats_depth_saving`, and `depth_branching_reversal_exact` (`treeNodes 2 10 = 2047 < 69905 = treeNodes 16 4`, strictly between `34x` and `35x`).
     - *Exponential DAG-to-Tree Macro Expansion Blowup (3 theorems):* `dag_to_tree_exponential_blowup` (`expandedSize (macroChain n) = 2 ^ n`), `macroChain_ast_nodes_eq_binary_tree` (`totalAstNodes (macroChain n) = treeNodes 2 n = 2 ^ (n + 1) - 1`), and `shared_dag_linear_vs_tree_exponential` (`(dupDAG n).length = n + 1` vs. `2 ^ n` for all `n >= 2`).
     - *Typed Obligation-Telescope Branch Substitution Commutativity (4 theorems):* `elab_ren_commute`, `eval_subst_commute` (`elabTerm (substSurf theta t) = substCore (elabSubst theta) (elabTerm t)`), `core_embed_retract`, and `core_subst_comp`.
     - *Strict Four-Tag External Reply Firewall (4 theorems):* `kernelAdmitsBool_iff`, `unverified_hint_obs_never_admitted` (none of `hint`, `obs`, `attrib`, or checker-rejected `cert` can ever forge kernel admission or mutate `kernelTheorems`), `firewall_stream_soundness` (inductive soundness across arbitrary reply streams), and `obs_lawfully_updates_abductive_priority`.
     - *Kraft--Chaitin Online Non-Starvation Theorem (5 theorems):* `dyadic_schedule_disjoint`, `kraft_sum_le_one` (finite Kraft inequality `sum 2^{-l_i} <= 1`), `kraft_online_prefix_feasible` (constructive online allocator succeeding on arbitrary unsorted length streams with Kraft sum `<= 1`), `kraft_nonstarvation_wait_bound` (exact slot count `k` in `Finset.range (2 ^ l_i * k)`, shifted-window lower bound `k` in `Finset.Ico t_0 (t_0 + 2 ^ l_i * k)`, and strict completion before `s_i + 2 ^ l_i * T_i`), and `kraft_chaitin_online_nonstarvation`.
2. **Reusable Python engine:** [`api/python/science/search_open_language.py`](../../api/python/science/search_open_language.py)
   - `tree_search_volume(b, d)`, `check_depth_branching_tradeoff(b_base, d_base, b_new, d_new)`, and `macro_chain_dag_vs_tree(n)`: exact arbitrary-precision combinatorics and compression gating.
   - Typed de Bruijn calculus (`CoreTerm`, `SurfTerm`, `elab_term`, `verify_substitution_commutativity`) checking `E(t[theta]) == E(t)[E(theta)]` structurally before Tier-2 macro promotion.
   - `ReplyTag`, `ExternalReply`, and `FourTagFirewall`: strict four-tag kernel admission firewall with telemetry accounting.
   - `KraftChaitinScheduler`: constructive online dyadic prefix allocator using exact `Fraction` Kraft accounting, LSB-first binary-trie tick dispatch, work-conserving slack donation, and per-branch non-starvation window verification.
   - `TwoTierOpenLanguage` and comparative baselines (`FixedDictionaryBestFirst`, `NaiveUnboundedMacroLearner`, `RetrievalOnlyBaseline`) operating over the non-commutative typed obligation algebra `B_4 (x) Z^4`.

## 3. Empirical Verification

Evaluated reproducibly via `knowlege-dissimulation-space/02-proposals-and-reports/paper-search-oriented-self-evolving-open-languages/experiments/run_p17_benchmarks.py` with full numerical outputs in `results/p17_results.json` and visually verified 300-DPI classical serif vector PDFs (`figures/fig_p17_depth_branching_and_kraft.pdf`, `figures/fig_p17_deductive_abductive_benchmark.pdf`):

- **Analytical and Structural Audits:**
  - Exact depth-vs.-branching reversal confirmed (`tree_search_volume(2, 10) = 2,047` vs. `tree_search_volume(16, 4) = 69,905`, inflation ratio `34.150x`, break-even depth at `b = 16` is `d = 2`).
  - Duplicating macro DAG at `n = 14`: `15` shared DAG nodes vs. `16,384` expanded leaves (`1,092.3x` leaf blowup) and `32,767` unshared AST nodes.
  - Typed substitution commutativity audit: `200 / 200` (`100.0%`) randomized nested `SurfLetMacro` + `SurfDupBranch` expressions satisfy exact structural `E(t[theta]) == E(t)[E(theta)]`.
  - Strict 4-tag firewall stress audit (`400` mixed replies, `80` per category): admitted exactly `80 / 80` valid `cert` replies, blocked `80 / 80` forged `cert`, `80 / 80` `hint`, `80 / 80` `obs`, and `80 / 80` `attrib` replies (`0` unsound admissions), while lawfully raising abductive hypothesis priority from `1` to `81`.
  - Online Kraft--Chaitin trace on unsorted code lengths `[3, 1, 4, 2, 4]` (exact Kraft sum `1`): prefix-free verified, `0` idle ticks, `5 / 5` branches satisfy exact `k = 6` slots in every shifted window `[29, 29 + 2^{l_i} * 6)` with `max_gap = 2^{l_i}`.
- **Benchmark 1A: Deductive Synthesis (`120` tasks across `6` recurring macro clusters, strictly equal budget `550` nodes / `3,300` child evals):**
  - **Two-Tier Open Language:** `85.8%` verified solve rate (`103 / 120`, 95% Wilson CI `[78.5%, 91.0%]`), `0.0%` unsound admission, `0.0%` tail-latency starvation, final effective branching bounded at `b_eff = 10` (`120.2` mean nodes, `87.9 ms` total).
  - **Fixed-Dictionary Best-First (`Aesop`-style):** `72.5%` solve rate (`87 / 120`, CI `[63.9%, 79.7%]`), `0.0%` unsound admission, `24.2%` tail-latency starvation (`29 / 120`), `b_eff = 6` (`222.7` mean nodes, `108.3 ms` total).
  - **Naive Unbounded Macro-Learning (Untagged):** `38.3%` verified solve rate (`46 / 120`, CI `[30.1%, 47.3%]`), `25.0%` unsound admission (`30 / 120`), `22.5%` starvation (`27 / 120`), with effective branching exploding to `b_eff = 206` (empirical depth-vs.-branching reversal).
  - **Retrieval-Only Baseline:** `17.5%` solve rate (`21 / 120`, CI `[11.7%, 25.3%]`), `0.0%` unsound admission, `0.0%` starvation, `b_eff = 6`.
- **Benchmark 1B: Abductive Environment-Coupled Discovery (`120` tasks: `80` novel-symbol + `40` in-signature, strictly equal budget `450` nodes / `2,700` child evals):**
  - **Two-Tier Open Language:** `91.7%` verified solve rate (`110 / 120`, CI `[85.3%, 95.4%]`), `88.8%` novel-symbol abductive discovery recall (`71 / 80`, CI `[80.0%, 94.0%]`), `97.5%` in-signature solve rate, `0.0%` unsound admission, `0.0%` starvation, `b_eff = 8`.
  - **Fixed-Dictionary Best-First (`Aesop`-style):** `30.0%` solve rate (`36 / 120`, `87.5%` in-signature, `1.25%` novel-symbol), `0.0%` abductive symbol discovery recall (`0 / 80`), `0.0%` unsound admission, `30.8%` starvation (`37 / 120`).
  - **Naive Unbounded Macro-Learning (Untagged):** `36.7%` verified solve rate (`44 / 120`), `10.0%` novel-symbol discovery recall (`8 / 80`), `30.0%` unsound admission (`36 / 120`), `18.3%` starvation (`22 / 120`), `b_eff = 20`.
  - **Retrieval-Only Baseline:** `11.7%` solve rate (`14 / 120`), `0.0%` abductive discovery recall (`0 / 80`), `0.0%` unsound admission, `0.0%` starvation.
- **Benchmark 2: Honest Matched Adverse Control (`120` Pure Shallow Fixed-Signature Deductive Tasks, depth `2..3`, `7` repeated timing passes):**
  - **Fixed-Dictionary Best-First (`Aesop`-style):** `100.0%` solved (`120 / 120`), `3.57 +- 0.06 ms` total wall-clock time (`10.1` mean nodes, `10.1` dispatch ops, `2.96 us/node`).
  - **Two-Tier Open Language:** `100.0%` solved (`120 / 120`), `7.73 +- 0.16 ms` total wall-clock time (`11.8` mean nodes, `32.4` dispatch ops, `5.43 us/node`).
  - **Honest Overhead Finding:** On shallow deductive tasks requiring zero new signature symbols, zero external observations, and zero heuristic-trap recovery, Fixed-Dictionary Best-First matches `100.0%` solve rate while running `2.16x` faster in wall-clock time (`1.84x` lower per-node dispatch overhead) than the Two-Tier Kraft--Chaitin scheduler.

## 4. Consequences

- All self-evolving formal search engines in Noetarium MUST isolate a protected Tier-1 conservative typed core from Tier-2 macro and signature extensions, gate macro promotions on both exact `check_depth_branching_tradeoff` compression and substitution commutativity (`E(t[theta]) = E(t)[E(theta)]`), and elaborate duplicating macros over shared DAGs.
- All external oracle, neural, and sensor interfaces MUST tag replies strictly under `hint / cert / obs / attrib` and route kernel theorem admission exclusively through trusted-checker-verified `cert` replies, permitting `obs` replies to modulate abductive priorities and staged signature proposals with zero kernel forgery.
- Multi-branch search schedulers operating under uncertain heuristics or open-world observations MUST allocate branch budgets through the constructive online Kraft--Chaitin dyadic scheduler (`sum 2^{-l_i} <= 1`) to guarantee zero tail-latency starvation (`<= 2^{l_i} * k` ticks for `k` slots).
- Workloads restricted strictly to shallow deductive synthesis inside a fixed signature with trustworthy heuristics may legitimately select lightweight Fixed-Dictionary Best-First execution to avoid the documented `2.16x` (`1.84x` per-node) two-tier dispatch overhead.
