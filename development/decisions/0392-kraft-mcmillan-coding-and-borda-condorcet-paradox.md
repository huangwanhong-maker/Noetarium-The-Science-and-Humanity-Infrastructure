# ADR-0392: Kraft-McMillan Optimal Source Coding & Borda-Condorcet Voting Paradox (Wave CS, Ops 195–196)

- **Status:** Accepted
- **Date:** 2026-12-26
- **Modules:** `phainein::kraft_mcmillan_source_coding` -> `urban::civic_telemetry_kraft_coding` (Op 195); `hermeneia::borda_condorcet_voting_paradox` -> `urban::ranked_choice_transit_vote` (Op 196)
- **Lean Spine:** `formal/lean/Noetarium/KraftBorda/KraftSourceCodingAndBordaVotingLaws.lean` (#107, 70 pure-Init theorems)

## Decision
Implement exact optimal 4-symbol prefix-free Huffman/Shannon source coding obeying the Kraft-McMillan inequality and Shannon entropy sandwich (`H <= L_huff < H + 1`), paired with exact 3-alternative Borda, plurality, and pairwise Condorcet cycle detection.
