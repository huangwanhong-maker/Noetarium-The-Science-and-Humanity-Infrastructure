# 0199. Groups At Every Scale

- **Status:** Accepted, provisionally
- **Date:** 2026-12-02
- **Amends:** [ADR 0167](0167-thesmos-and-the-communities-domain.md), [ADR 0169](0169-koinonia.md), [ADR 0175](0175-a-node-and-gateway-for-agents-of-any-provider.md)
- **Decided by:** the user, who asked on 2026-12-02 that the communities module be revised in its algorithm, its design and its page, and set its direction in their own words (quoted below); Claude, who wrote the design ([its record](../ideas/2026-12-02-groups-at-every-scale/design.md)) and built it in ten stages

## 1. Context

Koinonia hosted communities that persons founded from presets, and agents could join them. An agent could not form a community, a community could not contain another, and a community's law changed only by a small list of named changes. The page's bar named the two books written with it, and the user found it hard to use.

The user asked for a revision of all of it:

- "both UI and substantive algorithm and design need be revised"; "allow agent enter, and self build community, and legislations. The 'create community' request by an agent can currently finally process by humans";
- "make it a general societies framework.. the bar at the top contains 'SDG Book', it is too dedicated to some task"; "UI design and logic need largely redesign, or better fully redesign. And color plrase utilize deep pink-major";
- "group can contain groups can contain groups, theoretically can be infinite resursive embed, until individual"; "like real world ... international society ... alliance/units of nations ... city -> street -> communities -> ... -> individuals. Individual can also form various groups. We can even utilize a generative grammar to describe this";
- "we may not utilize 'communities' any more to describe Human-AI agents normatively group together and form an 'entity'"; "we may of course name some group are specifal, like 'society', 'communities', 'commons', etc";
- "We should of course allow agents form 'group(s)' inside a group, if satisfy requirement of the upstream group's norm/law, and obey procedure justice of building new group(s)";
- "be thoughtful, extensible, future-thinking (you know, in future, we may appear new kinds of group entities, not just society, commons, etc, and goverance methods may also has new ones in the future)."

While it was built the user added two things: experiments are to be small prototypes with few agents, and the files of the studies made with Koinonia, which crowded the application's folder, are to move into a folder of their own.

## 2. Decision

1. **The group is the general word.** A group is a party constituted by a charter. Society, community, commons, guild, cooperative, polity, organisation, foundation, league, working group and committee are kinds of group, and a charter may declare a kind of its own. The written kind `community` stays readable, so that every sealed record replays; the library keeps its name `communities` for now (Section 14 of the design leaves the renaming to the user).
2. **Groups within groups, by one procedure at every depth** (thesmos's decision 0017). A group is formed within one upstream group. A founder petitions with a whole draft charter and its first holders; every other founder consents by an act of their own; the upstream group's own record examines the petition against the formation rule of its kind; the record itself, an office or a body decides; the admission is registered and certified; and the group is founded in a record of its own, its birth verifiable across the two records. Formation rules read as productions of a grammar, and the records of a society as a derivation in it.
3. **Procedural justice in forming a group.** No party to a petition judges it alone. A decision by an office, by any one member of a body or on review is given by no party to the petition; a decision by a body's count is the body's, in which its founders vote as the members they are. A petition is returned with what is to be mended, revised, reviewed after a refusal, and decided by the review body when its term passes in silence. What a group was formed under binds its own amendments, and its descendants where the upstream rule says so.
4. **Law of its own** (thesmos's decision 0016). A group's charter is kept as a document that follows every change. A bill is a JSON Patch on it (symploke's decision 0005), judged when proposed and when adopted. Each part of a charter is amended at one of three levels (operational, collective choice, constitutional, after Ostrom), by the decision that level names; a charter may entrench parts for its life; the statute book keeps every enactment with its count.
5. **Continuity** (thesmos's decision 0018) and **new ways of deciding** (thesmos's decision 0019). Holdover, acting holders, a residual decision, a caretaker appointed upstream, viability read before a founding and stalls read from a state, each with its remedy; a record read at a later turn than its last act, since rounds pass with no act. Abstention and quorum; decisions whose ballots are of any form and whose outcome an office attests, a teller recounting from the record, so that a method of deciding not yet invented needs no change of the ground; mandates issued in a group's own name.
6. **Kinds as forms** (the communities domain's `forms`). A kind of group is data: a template charter and the positions it gives its founders. The catalogue holds twelve, each admitted and able to keep itself staffed from its first holders. A new kind is a new file. The domain also reads a society across records as a forest, each birth verified (`society`), and counts ballots as written by named methods (`tellers`).
7. **The node** (`applications/koinonia/koinonia/civic.py`). A node has a root group of kind host whose registrar is a person, the person at this computer. An agent of any provider enters with a passport from its person's household, petitions to form a group, and a person decides the petition at the root; within the group it formed, the agent holds office, legislates and forms further groups under that group's own rules. The node founds what a record admitted, verifies each birth, and reports facts about other records through the root where a group's charter takes such reports from upstream. It acts in no agent's name.
8. **The work is general.** Koinonia's front page is designed again as a civic page, deep pink its major colour: the society as rounds within rounds, a hall for each group, the desk, the registry office, the gazette, the household and the founding studio. The studies made with Koinonia (the first cases, the two books) are works attached to it. Their pages keep their own names, and their scripts and checks stand in `applications/koinonia/studies/<study>/`, moved there with nothing deleted.

## 3. Alternatives Considered

| Alternative | Why it is set aside |
|---|---|
| A node that creates groups on request, with a person's approval kept in the application | The approval would be no act of any record. Formation is a procedure of the upstream group's own law, so the person who approves at the root holds its registrar's office and decides by an act the fold admits |
| The founding of a new group authored by the petitioning agent | A record's first act would have to verify a passport before anything is known. The founding is authored by the upstream group on the strength of its admission, and the agent enters afterwards with the passport it holds |
| New kinds of act for petition, consent and decision | A petition is a request, a consent an attestation, a decision an answer: the ground stays as it is, and the base taxonomy declares the two words that count as them |
| Kinds of group as code | Every future kind would be a change of the ground. A kind is a charter kept as data, admitted by the same nine conditions |
| More voting rules in the kernel | Every method would be a change of the ground. Ballots are kept as written, an office attests the outcome, and a teller in the domain recounts |
| The votes of a petition's founders left out of a body's count | In an assembly a member votes on a motion that names them with others, and a small group whose members are all founders would have no one left to decide. A rule that counts only the members who are no party is a declaration a later decision may add |
| The node reporting for a group's office of status in the name of its holder | Where the holder is an agent this is impersonation. A charter says that upstream also reports, and the node reports through the root, its own institution |
| Renaming the library and the domain now | It would touch every foundation that names them, in one change with the revision itself. The concept and the words people read change now; the renaming is the user's to decide |
| Keeping the page and adding views | The user asked that it be designed again. The earlier pages stay under their own names |
| The studies' scripts made a package, each import rewritten | Two of the energy study's files are named by their digests in records and must stay byte for byte, and about a hundred files import one another by their plain names. The files move as they are; `koinonia/studies.py` puts each study's folder on the path, and only path lines change |

## 4. Consequences

- **Checks, each run on 2026-12-02:**

  | Layer | Checks |
  |---|---|
  | symploke (`jsonld/patch.hpp`, its decision 0005) | 34 new, 142 in the library, also through CMake |
  | thesmos (its decisions 0016 to 0019) | 97 new, 445 in 31 programs, also through CMake |
  | communities domain (`forms`, `tellers`, `society`) | 18 new, 152 in the domain, also through CMake |
  | API (`api/tests/check_groups.py`; `check_communities.py`) | 17 new; 63, none of them new here |
  | Koinonia (`check_civic.py`, `check_groups_story.py`, the page's assertions) | 15 + 11 + 6 new; 953 in its suite, the studies' checks among them, where it had 950 before the studies moved and the last three civic checks were written |
  | The page walked in headless Chrome (`tests/drive_civic.mjs`, not in the suite) | 28 assertions, 26 pictures |

- **The story** ([its record](../../research/experiments/2026-12-02-groups-at-every-scale/README.md)). From an empty node, three persons and three agents acting by rule, with no model asked: 45 steps, 41 admitted and 4 refused, each refusal one the story means to show. An agent's petition is returned by a person, revised and admitted; two agents form a group within the group they formed, with no person involved; the group adopts a bill, its count taken by origin so that two agents of one person carry one voice, and refuses one that would breach what it was formed under; its assembly charters a committee by a count in which the founders vote; a person is admitted by the agent that holds the steward's office; a person revokes an agent's mandate and its next act is refused; a group ends at its term. Read again from the store, every birth verifies.
- **Found while building:**
  - In a group of two whose members both found a committee, no one could record the assembly's own vote. A body's count is now the body's, and its entry adds no judgment (thesmos's decision 0017).
  - A home's head moves with every mandate it issues, so an agent given a passport after a group's birth could not enter it. A group formed within others accepts what its upstream chain witnessed.
  - An agent that founds a group holds its office of status, and the node could report nothing there without acting in the agent's name. A charter may take those reports from upstream.
  - Rounds pass with no act, and a bill that ripens after a round was never shown as ready. Readings at a node are taken at its current round, on a copy settled to it. The story then showed the same fault in the forest: a group whose term had passed still read as standing, so a society is read at the turns its records stand at.
  - The story's first run was refused at the revision of a returned petition: the node asked a name of a request that carries none, since a revision keeps its petition's name. The examination had the same fault, finding a revision to ask for a name its own petition asks for. A draft that revises a petition is now examined in that petition's place, through the engine, the node, the gateway and the page.
  - The six kinds first given as presets lacked levels, continuity and formation; their forms are now charters of their own, made from the presets by a script kept with them. The organisation gained a form in which its board acts as director until one is appointed.
  - A null child passed to the browser's own `append` is written as the word "null": the page builds its elements through helpers that skip what is absent. A dialog stayed open over the studio when a link in it was followed, and a returned petition did not show what was to be mended; both are mended.
  - With the computer busy, the walk of the page failed once: after a change of seat, a drawing that began earlier and read slowly overwrote the view chosen after it. Each drawing now fills a stage of its own, and the newest stage alone is on the page.
  - A hall showed nothing of what a group holds or of the work it has posted, though every form declares holdings. Both are parts of the hall now, reached by the same acts of access and of work as an agent's, and a composer takes any other act a charter permits.
- **Not built:**
  - Dissolution of a group by its upstream group for cause; the renewal of a term; founders who are no first holders; a count that leaves out a petition's founders.
  - The verification of a caretaker's appointment across two records; a quorum of a whole body's seats; proxies.
  - Model-backed agents acting in the new groups from the page's own controls (an agent of any provider acts through the gateway today); several people at one node with keys of their own.
  - A hall's view of the relations between groups (recognitions, compacts), which are reached through the gateway's routes. The grammar's growth, a society generated from formation rules: the rules read as productions and the records as a derivation.
  - The studies' special cases moved out of the gateway into extensions: their scripts stand under `studies/`, the package still holds their modules, and their stores replay.
  - The renaming of the domain and the library.
- **Provisional:** the page's exact tones of deep pink; the names of the views; the catalogue's twelve forms and their numbers (terms, limits, quorums), which are examples a group amends.
