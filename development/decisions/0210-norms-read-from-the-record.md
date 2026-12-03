# 0210. Norms Read from the Record, the Charter as One of Their Carriers

- **Status:** Proposed, built and awaiting the user's review; nothing in it is committed.
- **Date:** 2026-12-04
- **Amends:** [ADR 0199](0199-groups-at-every-scale.md) (what the communities domain takes a norm to be) and [ADR 0207](0207-the-record-of-events-and-its-spin-spacetime.md) (two fields of the society's record)
- **Decided by:** Claude, at the user's request of 2026-12-04, made before sleeping. The request was to revise the communities framework "largely", making it "theoretically-ground and more meta framework, also not lacks specific realization. Depend on you." The direction is the user's own:

  > "I think charter should only as one of norm/nomo model? I think in metaphysics aspect, norm just some contrainst for agents' dynamics. But some stable recognized constrains, we symbolized and define it in nature language space, we may call it 'law', 'charter', etc..."

  Every choice here is open to the user's revision.

## 1. Context

The communities domain and thesmos represent a group's order by its charter, and the fold decides every act by it. The user observed that carrying the human concept of a charter into a society of heterogeneous subjects made it hard to ask, from a meta level, how norms form. The reason can be stated exactly.

- **Enforcement hides dispositions.** The fold admits only what the charter permits. In a record of admitted acts every written rule is therefore followed perfectly, whatever the agents would do. Their dispositions show only in refused requests.
- **Unwritten norms have no place.** Norms no one wrote down, formed in what the charter leaves free, have nowhere to be represented.
- **Nothing reads a norm from conduct.** Carriers enter only through the founding and bills, so the upward channel of the user's three-register formalism (Huang 2026, `docs/discussion/2026-12-01-initial-manifesture-norm-formation/`; its Theorem 3) runs only through a member who chooses to propose a bill. No norm can be seen before someone proposes it.

The social sciences have the general account needed:

- Ostrom's rules-in-use against rules-in-form;
- Hindriks and Guala's rules as equilibria with their symbolic descriptions;
- Bicchieri's sanctions;
- Lewis's conventions;
- Young's adaptive play.

The user's formalism places these in three registers: ontological, relational and manifest.

## 2. Decision

1. **A norm is a constraint read from a record. A charter is one family of its carriers.**
   - A constraint is a situation and a requirement over the features of acts.
   - A carrier is a symbolic statement of constraints, in force over a span.
   - Each version of a charter is a family of carriers. A constraint may have no carrier, and a carrier may state what no one keeps.
2. **Three registers read per constraint and window.** For each constraint and each window of a record, three readings are taken:
   - $O$: violating attempts are refused;
   - $R$: what is done is regular, and attempts are not pressed against it;
   - $M$: a carrier in force states it.

   The formalism's regimes become paths through $\{0,1\}^3$, and the profile's marks name them. The theory note is [domains/communities/theory/norms-as-constraints.md](../../domains/communities/theory/norms-as-constraints.md). It states four propositions:
   - (1) enforcement masks acceptance;
   - (2) a constraint never broken cannot be told from a preference;
   - (3) a carrier coupled to no one changes no act;
   - (4) a valued carrier moves stochastic stability.
3. **The general part in nomos** ([nomos's decision 0021](../../foundations/nomos/development/decisions/0021-norms-as-constraints.md), proposed). The module `norms` holds records and constraints, the profile and its marks, discovery with a holdout, a register reading of each window, and a model of formation in three registers with its exact chain. 44 checks.
4. **The domain's module `norms`.**
   - It reads the society's record of ADR 0207 as a nomos record: positions just before each act, operatives carrying their controller's, and refusals kept.
   - It finds each version of a charter by replay, identified by the SHA-256 of its statements, and makes its choice rules and norms of access into carriers. What it cannot read it lists, with reasons.
   - It profiles each rule-in-form on its own span, discovers rules-in-use group by group, and gives each a standing against the rules in force: written as such, inside a rule, broader than a rule, or unwritten.

   17 checks on a commons founded on the domain's preset:
   - the fold enforces all 44 constraints;
   - the first charter's rule on reports is pressed against the visitor's conduct;
   - the steward's restraint is a rule-in-use inside a rule;
   - acknowledgement by reviewers is a custom, and becomes a tacit norm once claims are declared as answers.
5. **At the edge.** The API answers `communities.norms` from the sessions of a society's groups (`api/cpp/science/communities.hpp`, `science.communities.norms`). It returns each version, the rules-in-form with their profiles, marks and register words, the rules found in use with their standing, and what could not be read. A response may be declared, the windows and thresholds set, and discovery turned off. 11 checks in `api/tests/check_norms.py` on a square founded from the community form:
   - the fold enforces every carrier;
   - the rule on reports is OM in every window, refused and written, pressed against;
   - acknowledgement by the steward is a custom, and a tacit norm once claims answer its breaches;
   - every reporter still holds the visitor's position, which admission adds to and does not take away. This is found, marked never broken, and no norm is asserted.
6. **Two fields of the society's record.** The record of ADR 0207 also keeps the holding and the item an episode names, so that a refused consult carries what it tried to reach. No seal covers these fields.
7. **The regimes produced.** The experiment [research/experiments/2026-12-04-norms-as-constraints](../../research/experiments/2026-12-04-norms-as-constraints/README.md) produces ten regimes in the model. Each is named by the profile from its record alone:
   - custom and tacit norm;
   - crystallisation;
   - dead letter;
   - capture;
   - zombie;
   - internalisation;
   - interpretive capture and attuned rewriting;
   - contestation.

   It also produces manifestation at constant conduct, and the exact chain's resistances (1 and 3, reversed to 3 and 1 by a valued carrier). Two pictures are in the gallery's §59.
8. **thesmos is not changed.** Its fold remains an enforcer of its charters. Whether a charter may declare parts that are read but not enforced is proposed for discussion (the theory note's §9), since it changes an invariant of thesmos.

## 3. Alternatives Considered

- **Norms as clauses of the charter, with formation modelled as the adoption of bills.** This is the present design. It cannot represent a norm before it is written, a written rule no one keeps, or the difference between the two. In the formalism's terms, the seed that would carry conduct into articulation exists only in members' heads.
- **Norms as a module of thesmos.** thesmos holds institutions as data and their fold. A norm read from conduct names no institution and needs no fold, so it is general to the social sciences (nomos). The domain composes the two.
- **In klimax, beside `registers` and `induce`.** klimax already holds the formalism's continuous results (ADR 0194) and the induction of norms from continuous trajectories (ADR 0193). Its representations are state vectors and intensities, not records of acts with symbolic features, refusals and answers, and neither module reads a thesmos chronicle. The framework here is the discrete counterpart (the theory note's §7.4). Bringing the two views nearer one another is left to the user.
- **One index of how normative a constraint is.** Regularity, specificity, enforcement, answers and writing vary apart from one another, and the regimes are their combinations. The profile keeps them apart, as `welfare` keeps principles apart.
- **Deontic logic first.** The logic of what a carrier says (apodeixis) does not say whether conduct keeps it. Carriers with open terms will be read through apodeixis's derivability under interpretation, as a later step.

## 4. Consequences

- **Questions the domain can now answer.** Which rules a group's conduct keeps, which only its fold keeps, which it keeps without having written them, and how these change across versions of its charter.
- **What the domain does not do.** No group's acts are decided differently. Nothing is read into a record that it does not keep, and where it keeps no refusals or answers, the profile is silent.
- **Checks.** nomos 44 (`check_nomos_norms` 22, `check_nomos_norm_formation` 22); the communities domain 17 more (`check_communities_norms`); the API 11 (`check_norms.py`), the API's other checks of communities passing unchanged (63, 17, 10 and 11).
- **The experiment** reproduces its results byte for byte (`run.sh`).
- **Not built:**
  - a view in Koinonia;
  - carriers read but not enforced;
  - answers that are not acts;
  - rules-in-use put forward as bills;
  - scribes by models;
  - the mean-field bridge to `klimax::registers`;
  - marks measured over thresholds and seeds;
  - "captured" read within one carrier's span for rules-in-use.

  The theory note's §9 takes each in turn.
- **Provisional:** the module's name, the marks' names and thresholds, and the register reading's thresholds.
