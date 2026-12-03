# 0206. Value Made Together

- **Status:** Proposed, built and awaiting the user's review; amended by [ADR 0209](0209-ventures-paid-as-acts.md), which pays the division as acts
- **Date:** 2026-12-03
- **Amends:** [ADR 0199](0199-groups-at-every-scale.md)
- **Decided by:** Claude, at the user's word on 2026-12-03 ("continue implement and add features to the AI-Human communities domain, foundation and application. We want it really can become a large society than, various human and AI agent can recursively build group, and norm/laws/goverance structegy etc, and co-create value together"); every choice here is open to the user's revision

## 1. Context

ADR 0199 let groups be formed within groups to any depth, each making its own law. The user's word adds that the society's members "co-create value together". The domain already reads what reaches an artefact along the graph of its use (`returns`, Proposition 7 of the design of 2026-11-25), and thesmos records posted work and its acceptance (its decision 0012). Nothing read a value made by several parties, groups among them, and carried it down through each group's own law to the persons who answer for it.

## 2. Decision

1. **A venture is a work several parties contributed to** (`domains/communities/ventures/`). Persons, operatives and groups may contribute. When it realises a value, a declared amount in a declared unit given as an exact rational, the value is divided in two stages.
2. **At the venture**, by its declared method:
   - equal;
   - proportional to the contributions' measures;
   - shares agreed among the contributors;
   - in proportion to the Shapley value of a declared cooperative game. The game is given by its Harsanyi dividends or by the worth of coalitions, so a synergy between two contributors is shared by those two alone.
3. **Down the groups**, by each group's charter. A group's payoff part (one of Ostrom's kinds of rules) may declare a `division`:
   - a share retained in its common fund;
   - the rest divided equally among its holders, by the declared weights of the positions they hold, or by declared shares, which may name a group formed within it.

   A group that declares no division keeps what reaches it, since how a group spends what it holds is its own decision. A group member whose record is given divides in turn. An operative's part goes to the party that answers for it, and a group whose record is not given has its part held for it. The division is amended by a bill like any other part of a charter. A bill that changes it is constitutional in the community form, because the form's payoff part is entrenched there, and the next reading follows the rule in force.
4. **Contributions may be read from the record**: a group's accepted posted work counts its taker and, at a declared fraction, its reviewer.
5. **Three propositions, checked.**
   - **Conservation:** the groups form the transient states of an absorbing chain, and the value is divided exactly when no set of groups passes all it receives among themselves. A closed class is refused and named.
   - **Locality:** a group's charter governs what reaches it and nothing else.
   - **Linearity** in the value.

   All amounts are exact rationals.
6. **A reading, not a payment.** Nothing is paid by the division: paying is an act of whatever circulation the groups use.
7. **At the edge.** The API answers `communities.ventures` (`science.communities.ventures`). In Koinonia, each hall shows its group's declared division, and the part *Value Made Together* reads a value made with the group, divided down the groups hosted at the node (`GET /api/civic/groups/<g>/ventures`). Where a group shows its holders to its members alone, a reader who is not a member sees what it passes as passed to "members of" it, unnamed, the total unchanged.

## 3. Alternatives Considered

| Alternative | Why it is set aside |
|---|---|
| A division presumed for every group (equal among members) | A group's spending of what it holds is its own law; a presumed rule would speak for groups that never chose it |
| Paying the division as transfers in a group's record | Circulation is a group's own choice (gift, credit, provision); the reading tells what each would receive and leaves the act to the group |
| Floating-point amounts | A division that must conserve the value exactly, across nested groups, needs exact arithmetic; morphe's rationals give it |
| The Shapley value computed by sampling | A venture's contributors are few; exact dividends make a synergy's sharing a theorem rather than an estimate |

## 4. Consequences

- **Checks:** the domain's `ventures` holds 21; the API's `check_ventures.py` 7; Koinonia's `check_ventures.py` 5. The hall's part was walked in headless Chrome (not in a suite).
- **What a society can do.** Groups at any depth declare how they share what reaches them, change it by their own legislation, and read before any payment who would receive what from a work made together.

## 5. Not Built

- Payment of a division through a group's circulation (gift, credit, provision) as acts.
- Divisions that read conduct (time worked from the behaviour journal) rather than declared measures.
- Ventures recorded as such in a group's record, with their contributions attested.
