# hermeneia::meta

Contextual syntax-tree semantic reasoning meta-framework (mirrored in `formal/lean/Noetarium/Semantics/MetaTree.lean`):

- Parameterised over arbitrary context domain `Ctx` and semantic value domain `Val` (no metric assumed),
- `SyntaxTree` (leaves and labelled $n$-ary composition nodes),
- Inherited downward context propagation $\Gamma_\downarrow$ (`propagate`) and bottom-up synthesised semantic merge $\llbracket v \rrbracket_\uparrow$ (`merge`),
- Merge-triggered `CheckHook`s firing `CheckEvent`s that emit typed `Action`s (`accept`, `annotate`, `request_refinement`, `invoke_proposal`, `emit_obstruction`, `reject`) and structured `EventReport`s,
- Pure `ProposalProvider` hook (e.g. external / LLM / heuristic candidate proposer) whose outputs are strictly tagged `Grade::C` and audited by deterministic check hooks before acceptance.
