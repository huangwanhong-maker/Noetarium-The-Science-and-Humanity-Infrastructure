# 0207. The Society's Record of Events and Its Spin Spacetime

- **Status:** Proposed, built and awaiting the user's review
- **Date:** 2026-12-03
- **Amends:** [ADR 0199](0199-groups-at-every-scale.md), [ADR 0175](0175-a-node-and-gateway-for-agents-of-any-provider.md)
- **Decided by:** Claude, at the user's words on 2026-12-03: "I not sure whether event-based archieve/recorder already exist. We should have such."; "Then, based on events, we then can constract 2-complex spin-labeled spacetime, which event details encouded to spin."; "Also append such visualizer in the application page". Every choice here is open to the user's revision.

## 1. Context

Every group already keeps two sealed series:

- its chronicle of admitted acts (thesmos);
- its behaviour journal of episodes of conduct, joined to the chronicle act by act (thesmos's decision 0008, ADR 0174).

Koinonia keeps them for every group it hosts, and its archive of conduct holds them with retention and access by each group's policy (ADR 0175). What did not exist was one record of the society: every group's acts, together with the requests the groups refused and the conduct that constituted no act, in one sealed order across groups whose clocks of turns are their own. That record is what makes a history of the whole society readable.

The infrastructure also reads histories as 2-complexes. The history domain's foam has occasions as vertices, lives as edges and ties as faces, with spins in ℤ₂ (ADR 0041). Urban science reads a city's event spacetime (ADR 0067, ADR 0168). The user asked for the society's record to be read the same way, with each event's details encoded in spins.

## 2. Decision

1. **The society's record** (`domains/communities/events/record.hpp`). `read` takes the groups' chronicles and journals and returns one record of events. Each event is one of three kinds:
   - an admitted act, with the episode that constituted it where there was one;
   - a refused request, with the fold's reason;
   - an observation that constituted no act.

   Each event carries:
   - its attendants and their roles: author, the group itself, holders, the parties its fields name, a group it admitted (formed), the group a new group was formed within (upstream), and parties whose positions it changed without naming them (affected);
   - the positions it left each changed party holding, found by replaying the group's record act by act and checking every seal;
   - the recognitions it set;
   - a digest.

   The events are merged across groups in the order of the node's shared instants, falling back to turns and then to rank. A group's acts come after the act that admitted it. The record is sealed as a journal with a Merkle root. Three propositions hold:
   - **E1:** every admitted act and every unconstituted episode is in the record once.
   - **E2:** each group's own order is kept.
   - **E3:** the head and root do not depend on the order in which the groups' series are given.

   `select` takes the events of a participant, a group, a kind or a span of turns.
2. **A reader's view** (`shown`). A view keeps:
   - the events of some sources (act, refused, observed);
   - every event whose author is among some given authors.

   It hides positions in groups whose holders the reader may not see, and it is numbered again from zero. The head and root stay the whole record's, so a view names the record it was taken from.
3. **Spins on a worldline complex** (morphe's decision 0023). A record is closed at a moment where everyone meets once more, so every meeting opens one face. A spin is an element of ℤ₂^N, a set of atoms. The boundary is computed along each worldline. Cut just after any event, the complex gives a spin network whose node defects equal the boundary on their segments. Pushforwards along partial maps of codes commute with both.
4. **The society's spacetime** (`events/spacetime.hpp`):
   - The participants are the parties and the groups.
   - The vertices are the events and the moment.
   - The edges are each participant's segments between the events it attends.
   - The faces are each pair's relation from one meeting to the next.

   A face's spin is the set of atoms that say two things:
   - what the event that opened it was: its kind, outcome, group, force, and each one's role;
   - what the pair's relation stood at after it, each atom directed from the first participant (→) or the second (←): holds=⟨position⟩, within, recognises=⟨level⟩, controls.

   Three propositions are checked:
   - **S1:** every event joining two participants is read back from its faces' spins.
   - **S2:** relation atoms change only at admitted acts.
   - **S3:** after any event, the links between a party and a group carry exactly the positions the group's record gives at that point.

   A view that keeps every admitted act and hides no group satisfies S1 to S3.
5. **At the API.** `communities.events` and `communities.spacetime` read the sessions of the groups given (`science.communities.events`, `spacetime`, `decode_spin`). Both take a reader's view, and `spacetime` takes the network after an event or at an instant.
6. **At Koinonia** (`GET /api/civic/events`, `/api/civic/spacetime`; the page's view *Record*, `#/record`). Who reads what:
   - The keeper, at the computer that keeps the place and reading as the keeper, reads every event, as the archive is kept.
   - Anyone reads the admitted acts, which the gazette and the halls already show.
   - A person, by a key or as a seat at the keeper's computer, also reads their own refused requests and readings, and those of the agents they answer for.
   - Where a group shows its holders to its members alone, a reader holding no position in it sees no positions in its events or faces.

   A reading is kept while the node's records stand.

   The page draws:
   - each participant's worldline rising through the events it attends, groups first;
   - each event as a join across its attendants: admitted acts in leaf, refusals dashed in rose with hollow marks, observations dotted in amber;
   - the chosen event's faces as tinted bands up to each pair's next meeting;
   - the cut just after the chosen event.

   Beside the drawing, the chosen event opens with:
   - what it was, its seal and episode;
   - each face it opens, with its spin drawn as a strip over the whole code and read back in words ("Ana holds steward in the bakery", "the ovens was formed within the bakery");
   - the network just after it, drawn as a round with no head: chords in pink where they carry a relation, each participant with a defect ringed.

   Beneath is every event, filtered by group and source.

## 3. Alternatives Considered

| Alternative | Why it is set aside |
|---|---|
| A new store of events written beside the chronicles | The chronicles and journals are already sealed and kept; a second store could drift from them. The society's record is read from them and sealed in its own journal, so it can always be read again and compared |
| Order by turns | Each group keeps its own clock of turns (Koinonia's groups advance separately); only the node's instants order events across groups. Turns are kept as each group's own |
| Labels on vertices instead of faces | A face says what holds between two participants from one meeting to the next; that is where a relation lives, and its boundary is then defined |
| Spins as modes of a field (the design note's first reading) | A mode needs a field theory the record does not give. A set of atoms read back to words is exact, and every proposition about it is checked |
| Showing everyone every event at Koinonia | The behaviour journal holds requests and readings the archive keeps by each group's access rules; the admitted acts are already public, and the rest is the reader's own or the keeper's |

## 4. Consequences

- **Checks:**
  - morphe's `check_morphe_spins`: 17 checks;
  - the domain's `events`: 20 (E1 to E3 and S1 to S3 on a worked society of three groups, with a petition, a birth, a working group, refusals, readings and a term that ends; a reader's view; 25 random societies of one to three groups on their own clocks), the domain at 193;
  - the API's `check_events.py`: 11;
  - Koinonia's `check_events.py`: 12.

  The Record view was walked in headless Chrome on a scratch node with refusals; that walk is not in a suite.
- **What one can do.** Read the whole society's history in one sealed order. See who met whom at every event and what each meeting left standing between them. Choose any moment and see the relations alive across it and where they do not cancel.

## 5. Not Built

- Windows at the engine. The record and spacetime are read whole and the page draws the last 160 events, so a node with tens of thousands of events will be slow.
- Faces drawn for every pair at once in the page; only the chosen event's are drawn.
- The record exported as a BagIt package or W3C PROV, or as linked data for the Archive Studio.
- Coarsenings of the code offered on the page (morphe's pushforward is ready).
- Amplitudes or weights over the spin foam (the history domain's spin foam computes them for ℤ₂).
- Sources beyond one node: events read from another node's records through its gateway.
