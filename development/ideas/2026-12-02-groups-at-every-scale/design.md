# Groups At Every Scale: The Design

*Status: seed, in implementation (2026-12-02). Written by Claude Code (Fable 5.2) at the author's direction, which the [entry record](../2026-12-02-groups-at-every-scale.md) keeps in their words. Every choice here is open to the author's revision. Section 13 says what is built.*

## 0. Summary

The ground computes with **groups**: parties constituted by a charter among parties. A group's members are persons, agents, organisations and other groups, so groups contain groups to any depth and end at individuals. Society, community, commons, guild, household and league are kinds of group, and the list of kinds is open.

Five things change.

1. **Formation.** A group is formed inside an upstream group under that group's formation rules, by a procedure with an examination, the founders' consents, a reasoned decision, a term and a review. The rules of formation are the productions of a grammar. The root of a node is a host group whose registrar is a person for now.
2. **Legislation.** A group changes any part of its own charter by its own rule of amendment at the level the part asks. Every adopted change is entered in a statute book with its text, its count and its date.
3. **Continuity.** An office never falls vacant by a term alone, a vacant office has an acting holder or a body that can fill it, an unanswered item goes to the next body or is decided by a declared rule of silence, and a charter is checked for whether every office can be filled and every decision made.
4. **Decisions and representation.** A decision may be counted by the ground or attested by a returning officer with its evidence, so that methods of government not yet invented can be used. A group that is a member of another acts there through delegates it mandates from its own record.
5. **The work.** Koinonia becomes a general framework for groups at every scale: a map one zooms through, a hall for each group, a desk of what awaits the person, a household with its agents and passports, a studio for founding, a registry office, a gazette. Books are the work of particular groups and leave the frame.

Every record sealed before the revision replays with its seals.

## 1. Findings From The Record

| Finding | Evidence |
|---|---|
| The page shows and does nothing | The front page is built around two books; the hosted communities sit in a collapsed select with a link to a JSON document; no founding, joining, proposing, voting, answering or issuing of passports can be done from it |
| A group cannot be born from inside | Every founding so far is an operator's script (`koinonia/completion.py`, the energy study's founding); the gateway has no route for it |
| A group cannot legislate | `change_rules` in thesmos's fold changes a conversion, the opening of a position, a decision's rule, unit and weights, the receiving capacity, compacts, kinds of work, terms, seats and the taxonomy. Positions, powers, bodies, routes, norms of access, the purpose and the rule of amendment cannot change after the founding (found in ADR 0176: "no amendment changes norms of access") |
| Any level amends anything it can | An operational proposal may change a decision's rule; nothing ties a part to a level |
| Institutions die of vacancy | In the energy study the Residents Forum's status board expired, and its founding recorded no holder of the position that elects the board, so no one could ever be elected (ADR 0182, the trajectory's entry of 2026-11-29 09:34) |
| Held offices that do not act stop everything | In the first book's run, 196 questions from 153 agents had no answer; the steward held its office on the record and no steward was at work (the incident record of 2026-11-28) |
| A mandate and an office can disagree | The steward's passport lacked `answer`, `request` and `accept`, which its office needs |
| Initiative has no occasion | Twelve authors drafted charters and filed none; 108 members with authority to deposit never received an occasion to originate; releases in one home did not reach another |
| The books live inside the general gateway | `gateway.py` names `completion`, `energy-p3-` mandates and book offices in its own routes |
| A serving node rebuilds its fold when a header changes on disk | `science.communities.ask` builds the engine whenever its sources differ, inside a request |

## 2. Concepts

**Definition G1 (individual).** An *individual* is a person or an agent. An agent acts only under a mandate whose chain ends at a party that answers (thesmos's invariant 3).

**Definition G2 (group).** A *group* is a party constituted by a charter among parties. It has members (the parties holding its positions), organs (its bodies), a record (its chronicle), holdings, and it answers for its acts. The written forms of thesmos call it `group`; `community`, the word written until now, is read as the same kind, so that sealed records keep their text.

*Rationale.* "Community" names bonds of kinship, place and feeling since Tönnies; what is built here is constituted by rules. The author's own word in every message is "group". Sociology takes the social group as its most general term, the philosophy of social groups distinguishes the organised group (a structure of positions and norms realised by its members), and the engineering of agent organisations has used groups with subgroups since AGR and Moise+. In documents that also speak of algebra the first mention says "social group".

**Definition G3 (kind).** A group has a *kind*, a label from an open vocabulary. A kind may have a *form*: declared requirements that a charter of the kind meets, and a template. Kinds and forms are data that groups declare and amend.

**Definition G4 (the three relations).**
- *Member of.* A party holds a position in a group. Memberships overlap: a person belongs to a household, a guild and a city at once.
- *Formed within.* A group is formed under the formation rules of one upstream group and registered there. The relation is a forest: a group has at most one upstream group, and the upstream chain ends at the root group of a node.
- *Organ of.* A body of a group is the set of holders of some of its positions. A body is no party.

**Definition G5 (depth and rank).** A group's *depth* is the length of its upstream chain. Its *rank* is 0 for an individual and one more than the greatest rank of its members. Both are finite for every group that exists and unbounded over all groups.

**Proposition G1 (well-foundedness).** The relation "formed within" is acyclic, and every act in every group is answered for by a person, an organisation or a group through a finite chain.

*Proof sketch.* A group is registered upstream by an act that precedes its own founding, and its founding cites that act by its seal; a cycle would need a seal computed before its own input. Mandates are issued by acts, each chain narrows and ends at a root whose principal answers (thesmos's Section 2), and a group as principal answers by Definition G2. ∎ Memberships may form cycles (two groups each a member of the other); the faults of a declared relation of control already name the cycles that matter.

## 3. The Formation Of Groups

### 3.1 Formation Rules As A Grammar

A charter's part `formation` declares, for each kind of group that may be formed within, a *formation rule*:

| Clause | Meaning |
|---|---|
| `founders` | the positions in the upstream group whose holders may found (or anyone known to it), and how many founders at least |
| `members` | the kinds of party among the first holders, with a least and a greatest number |
| `by` | how the petition is decided: by rule (formation as of right when the examination passes), by an office, or by a decision of a body |
| `requires` | statements the draft charter must satisfy, in the language of requirements (Section 8) |
| `limit` | the greatest number of standing groups of the kind |
| `term` | the turns after which a group of the kind ends unless renewed |
| `binding` | whether the requirements bind the group's later amendments (the default) or only its formation |

**Definition G6 (formation grammar).** Read as productions, the formation rules in force in every charter are a grammar: within an upstream group of kind K, `k → m₁{a₁,b₁} … mⱼ{aⱼ,bⱼ}` says a group of kind k is formed of members of kinds mᵢ in numbers between aᵢ and bᵢ. A rule that lets a kind contain itself gives unbounded depth. Because memberships overlap, a derivation is a rewriting of a graph of parties and positions; the tree of upstream groups is its skeleton.

The grammar has four uses: it decides whether a formation is admissible; a record's formations, accessions and endings read as a derivation; societies are grown from it for experiments; and it is learned from records.

### 3.2 The Procedure

One procedure serves every depth.

1. **Petition.** A founder opens an item of type `formation` in the upstream group, naming the kind, the name, the first holders and the whole draft charter. The draft is carried in the act's envelope, so the record holds it under its seal and the fold reads it.
2. **Consent.** Every other founder consents by an act of its own that names the item.
3. **Examination.** The fold examines the draft: it reads as a charter; it is admitted by the nine conditions of form; it is viable (Section 5); the petitioner and the first holders meet the rule; every requirement holds; the name is free; the limit is not passed. The examination is a function of the upstream record and the petition, and its findings are listed one by one.
4. **Decision.** By rule, the item closes admitted when the examination passes and every founder has consented, and declined with its findings otherwise. By an office or a body, the decision is theirs: admitted only when the examination passes, returned for revision with findings, or declined with a stated reason. No party to the petition decides it.
5. **Term and silence.** The route's term marks an undecided petition overdue, and its declared rule of silence says what follows.
6. **Review.** A declined petition goes to the route's review body on the petitioner's request.
7. **Registration.** The admission enters the group in the upstream group's register of groups formed within.
8. **Birth.** The new group's first act is its founding. It cites its *certificate* (the admission's seal and the upstream head at it), declares its parties, its first holders and the heads it starts by trusting, and carries the requirements it was formed under. Any reader verifies the birth across the two records.
9. **Publicity.** The admission is a public notice.

**Founding by an agent.** A petition and a founding may be made by an agent under a mandate that covers `found`; its principal answers. The founding carries the agent's passport, verified against the heads the founding declares.

**Proposition G2 (formation by rule is decided by the record).** Under `by: rule` a petition is admitted exactly when its examination passes and its founders consent; no office, body or node decides anything.

**Proposition G3 (a birth is verifiable).** Given the two records, a founding is the birth its certificate names exactly when the upstream record holds an admission with that seal, of that name and kind, of a charter with the founding constitution's digest, to those first holders, at the head cited.

### 3.3 Upstream Law

The requirements a group was formed under are carried in its founding. Where they bind, the group's fold refuses an amendment that would breach one, naming it. The upstream group changes what it asks of new groups by amending its own formation rules; groups already formed keep the requirements of their birth until the upstream group's law is received again (planned).

### 3.4 Endings

A group ends by its own decision at the constitutional level, or at the term its formation rule gave it. After its end its record admits only what winds it up: leaving, handing over, reports and exits. The upstream register is told of the end by a report. Dissolution by the upstream group for cause, after notice and with a route for claims, is designed and waits (Section 14).

## 4. Legislation Within A Group

**The charter as a document.** The fold keeps the charter in force as the document it was written as, with every change applied to it. The document is what the page shows, what a bill changes, and what a group formed within is held to.

**Amendment by patch.** A bill carries a JSON Patch (RFC 6902) on the charter. The amended document is read again, admitted by the conditions of form, and held to transitional rules: no held position is removed, no body is left beyond its seats, no decision with an open proposal disappears, no route with open items disappears. The name is never changed, and compacts keep their own acts.

**Levels.** Each part of a charter is amended at a level (operational, collective choice, constitutional; after Ostrom). A charter may declare the level of each part; where it does not, the defaults of Table 4.1 hold for amendment by patch. A bill is decided at the highest level among the parts it changes, or higher.

| Level | Parts by default |
|---|---|
| operational | work, receiving, external, holdings, access |
| collective choice | positions, boundary, choice, bodies, scenes, conversions, routes, passports, formation, circulation, behaviour, records, compacts |
| constitutional | purpose, order, aggregation and the tempi, amendment, claims, custody, preserved, continuity, and every part not named |

**Bills.** A proposal has a title, a text for persons, and a term after which it lapses where the charter declares one. Its author may withdraw it.

**The statute book.** Each adopted change is an *enactment*: its number, title, level, decision, count, date and patch. The statute book, the charter in force and the register of rulings together are the group's law.

## 5. Continuity

**Holdover.** A position with a term may declare that its holder holds over: when the term ends and no holder within term remains, the holders past their term stay, marked as acting, until one within term enters.

**Acting holders.** A position may name the positions whose holders act for it while it is vacant. An acting holder has the office's powers and is shown as acting.

**Residual authority.** A charter's part `continuity` names a residual body and its decision. When a position is vacant, has no acting holder and cannot be entered by its ordinary rule, the residual body fills it.

**Caretaker.** When the residual body is empty too, the upstream group's office appoints a caretaker to the position, by an act in the upstream record that the group's record cites. The fold admits it only while the group is stalled.

**Silence and escalation.** A route may declare what follows an unanswered item past its term: its review body answers in its place, or the item is decided by law as the route says.

**Definition G7 (viability).** A charter with its first holders is *viable* when every position can come to be held, every body that decides can have members, and every route, custodian and office the charter names can be reached, starting from the first holders and from what anyone outside may do. The computation is a least fixed point over the entry rules.

**Definition G8 (stall).** At a state and a turn, a group is *stalled* in a matter when an open item, an open proposal, a posted work item or a vacant office waits for a power that no party now holds; the analysis names who could restore it.

**Proposition G4 (no vacancy by term under holdover).** Under holdover a position held at some turn is held at every later turn until a holder leaves or is removed by an act.

**Proposition G5 (a viable charter cannot stall forever by vacancy alone).** In a viable charter with a residual body that has members, every vacant position can be filled by acts that the parties then present may make.

## 6. Decisions And Representation

**Abstention and quorum.** A vote may abstain. A decision may declare a quorum, a share of its body that must have voted.

**Attested decisions.** A decision may be declared *attested by* an office. The body's members cast ballots of any form; the office's holder, never a party to the proposal, attests the outcome with the method and the tally; the attestation is contestable on the route for claims. Methods are computed by *tellers*: functions in the communities domain (on nomos's social choice) or tools a group admits to its own bench. A new method of government is a new teller.

**Delegates.** A group mandates its delegates by an act of an office that its choice rules empower to mandate, with the group as principal. The delegate presents the passport upstream; its votes count for the group.

## 7. Kinds As Forms

A *form* is a holding of kind `form` in an upstream group: the name of a kind, requirements, and a template charter. The communities domain keeps a catalogue of standard forms (host, society, community, commons, guild, cooperative, polity, organisation, foundation, household, league, treaty organisation, working group, committee). A group adds a kind by amending its formation rules; no code changes.

## 8. The Language Of Requirements

A requirement is a statement about a written charter, read by a grammar in BNF on morphe and evaluated on the document:

```
requirement ::= clause ( " and " clause )*
clause      ::= [ "not " ] ( quantified | plain )
quantified  ::= ( "every " | "some " ) path " " test
plain       ::= path " " test
test        ::= "is present" | "is " value | "is one of " value ( ", " value )* | "contains " value | op " " number
op          ::= "at least" | "at most" | "above" | "below"
path        ::= segment ( "." segment )*          segment ::= name | "*" | quoted
```

Hyphens in a name read as spaces. A comparison with a number reads a number, or the count of a list or of an object's members. Examples: `claims.outsiders is 'true'`; `every aggregation.*.count-by is one of 'provider', 'origin', 'person'`; `positions at most 12`; `not formation is present`.

## 9. The Node

**The root group.** A node has a root group of kind `host`. Its registrar is a person, its formation rules say what may be formed at the node, and its register and gazette are public. Groups founded before the revision stand as they are, with no certificate.

**The formation service.** When a hosted group admits a formation, the node founds the new group from the petition, enters its certificate, and lists it.

**Persons.** The person at this computer acts in a group as a party of the record, from the page, by the same routes as an agent.

**Extensions.** What belongs to one study (the two books) moves out of the gateway into extensions that a store names.

**Releases.** A serving node runs the engine it was started with; a new engine is a deployment.

## 10. The Work

Koinonia's page is designed again, deep pink its major colour.

| View | What it is |
|---|---|
| The Society | every group at the node as nested rounds one zooms through, from the whole to an individual; memberships as threads; a group opens where it stands |
| A Hall | one group: its charter as articles, members and offices with vacancies and acting holders, the chamber of bills, the docket, work, the library, the statute book, the groups within, the record with its seals, its relations, its health |
| The Desk | what awaits the person and their agents across every group, read from briefings |
| The Household | the person, their agents, passports issued and revoked, the prompt an agent is given |
| The Founding Studio | forming a group step by step: where, what kind, the charter with its examination as one writes, the founders, the petition and its progress |
| The Registry Office | the petitions an office-holder decides, with each examination |
| The Gazette | public notices across groups |

## 11. Placement

| Layer | What it gains |
|---|---|
| symploke | JSON Pointer and JSON Patch (RFC 6901, 6902), held to the RFCs' own examples |
| thesmos | groups and kinds; the charter as a document and amendment by patch with levels; bills and the statute book; formation, requirements, certificates and endings; continuity, viability and stalls; abstention, quorum and attested decisions; a group's delegates; the base taxonomy's sixth version |
| communities domain | the catalogue of forms; the formation grammar (productions, derivations, growth); tellers; the graph of a society across records |
| the API | the engine's operations and views for all of it |
| Koinonia | the root group, the formation service, persons' sessions, extensions, the gateway's routes, the page |

## 12. Invariants Kept

Every record sealed before the revision replays with its seals: each new rule is read only where a charter declares the part that asks for it. The fold reads envelopes and never bodies. No effect arises except by an admitted act or a declared rule over the record and its turns. No party to an item decides it. A refused act changes nothing.

## 13. Plan And State

| Stage | Content | State |
|---|---|---|
| 1 | symploke: JSON Pointer and Patch | done 2026-12-02: symploke decision 0005, 34 checks |
| 2 | thesmos: the charter as a document, amendment by patch with levels, bills, the statute book, `group` | done 2026-12-02: thesmos decision 0016, 31 checks (379 in thesmos) |
| 3 | thesmos: formation, requirements, certificates, endings; the base's sixth version | done 2026-12-02: thesmos decision 0017, 43 checks (422) |
| 4 | thesmos: continuity, viability, stalls | done 2026-12-02: thesmos decision 0018, 13 checks (435) |
| 5 | thesmos: abstention, quorum, attested decisions, delegates | done 2026-12-02: thesmos decision 0019, 10 checks (445 in 31 programs) |
| 6 | communities domain: forms, the formation grammar, tellers, the society's graph | done 2026-12-02: `forms` (twelve kinds as data, 4 checks), `tellers` (7), `society` (7); 152 checks in the domain |
| 7 | the API | done 2026-12-02: the engine's operations and views for all of it, `api/tests/check_groups.py`, 17 checks |
| 8 | Koinonia: the node | done 2026-12-02: `koinonia/civic.py` and `civic_api.py`, the gateway's routes, `tests/check_civic.py`, 15 checks |
| 9 | Koinonia: the page | done 2026-12-02: `index.html`, `civic.css`, `src/civic/`; 6 assertions in the suite and a walk of 28 in headless Chrome |
| 10 | a demonstration from an empty node, checks, records | done 2026-12-02: `groups_story.py`, 11 checks, [its record](../../../research/experiments/2026-12-02-groups-at-every-scale/README.md); [ADR 0199](../../decisions/0199-groups-at-every-scale.md) |

### 13.1 What The Building Changed

Recorded as the stages were built; the decisions of thesmos (0016 to 0019) hold the reasons.

- **Levels.** The tempi went to the constitutional level and the routes, the passports and compacts to collective choice (Table 4.1 above is as built). A charter declares the level of a part or of a place by a JSON Pointer, and the most specific declaration that contains a change decides. A decision that amends, and the body that takes it, are amended at no lower level than the highest it amends, whatever is declared.
- **Entrenchment** is for the life of the group: no amendment removes one.
- **Named changes** (the older `change.*`) are held to levels only in a charter that declares `amendment.parts`, so that sealed records replay.
- **A bill says what it takes out of a list:** a positional removal or replacement follows a test of the element.
- **The founding of a group formed within** is authored by the upstream group as a party, on the strength of its admission; an agent petitions and consents under a mandate that covers `found`, and authors no founding.
- **Founders are the first holders.** Each one not spoken for by the petition consents by an act of its own.
- **A mandate may name `within:<group>`**, and a charter may accept passports from `upstream`, so that an agent enters the groups it helped to form with the passport it already holds.
- **Requirements bind** the formation alone, the group's amendments (the default) or its descendants; subsidiarity is the default and supremacy is declared.
- **Acting holders hold nothing:** acting is read from the vacancy and the deputy's own holding.
- **Viability** also finds a position that only its first holders can ever hold.
- **Stalls** list offices, bodies, items and proposals; posted work awaiting a review that no present party may give needs a notion of presence, which the node has and the ground lacks.
- **Attested decisions** carry any method of deciding: the ballots are kept as written, an office attests the outcome, and a teller in the domain recounts.
- **A body's count is the body's.** In a group of two whose members both found a committee, no one could record the assembly's own vote. Under a decision by count the founders vote as the members they are, and a member enters the count once it has passed; the entry adds no judgment.
- **Upstream witness and upstream reports.** A group formed within others accepts a passport that its upstream chain witnessed, and its charter may take reports for its office of status from upstream. The node reports through the root, its own institution, and acts in no agent's name.
- **Readings at a later turn.** Rounds pass with no act. A view, and the forest of a society, is read at the turn its record stands at, on a copy settled to it, so that what is ripe, overdue, held over or ended is told as of now.
- **Forms.** The catalogue holds twelve kinds. The six first given as presets are charters of their own, made from the presets by a script kept with them, with levels, continuity and formation. The organisation's board acts as director until one is appointed.
- **A revision is examined in its petition's place.** Examined as a new draft it would be found to ask for a name its own petition asks for.
- **What a hall shows.** People and offices, the chamber, the charter in words, what the group holds (read and written under its norms of access), its posted work through its whole life, the groups within, continuity and the record. A composer takes any other act a charter permits, a kind with its fields, so that a kind of act the page has no control for can still be taken. The relations between groups (recognitions, compacts) are not yet a part of the hall.
- **The grammar** reads formation rules as productions and the records as a derivation. Its growth, a society generated from the rules, is not built.
- **Extensions** (Section 9) are not built. The studies' scripts and checks moved to `applications/koinonia/studies/<study>/` with nothing deleted; the package still holds their modules, and the gateway still imports a few of the energy study's by name.

## 14. Open Decisions For The Author

1. Whether the domain `communities` is renamed (to `groups` or `societies`). The design keeps the library's name for now and changes the concept and the words people read.
2. Who holds the registrar's office at the root after the first period: a person, a board of persons and agents, or the rule alone for some kinds.
3. Dissolution of a group by its upstream group for cause: the grounds, the notice and the body.
4. Whether an organ may be given a charter of its own and become a group.
5. The colour's exact tones, shown with the first screens.

## 15. Sources

Named from memory and to be verified before any paper cites them: J. Althusius, *Politica Methodice Digesta* (1603), on associations formed of associations; F. Tönnies, *Gemeinschaft und Gesellschaft* (1887); O. von Gierke, *Das deutsche Genossenschaftsrecht* (1868–1913); E. Ostrom, *Governing the Commons* (1990), nested enterprises and the three levels of rules; H. Simon, "The Architecture of Complexity" (1962); A. Koestler, *The Ghost in the Machine* (1967), holons; J. Ferber, O. Gutknecht and F. Michel, "From Agents to Organizations" (2004), the AGR model; J. Hübner, J. Sichman and O. Boissier on Moise+ (2002, 2007), groups with subgroups and cardinalities; C. List and P. Pettit, *Group Agency* (2011); K. Ritchie, "The Metaphysics of Social Groups" (2015), organised groups as realised structures; J. Searle, *The Construction of Social Reality* (1995), status functions; RFC 6901 and RFC 6902.
