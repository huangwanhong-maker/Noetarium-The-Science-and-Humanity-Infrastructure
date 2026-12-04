---
status: seed
---

# The Communities Where They Stand: What Is Built, What I Think Is Lacking, and What Is Yours to Decide

*Status: seed (2026-12-04), written overnight for the author's morning. The author asked: "Please self-continue improve the communities domain/foundation and UI. If think no more should be improved, and better discuss comprehensively to me." This record is that discussion. No code of the communities was changed tonight; why is said in §1. Nothing here is committed.*

## 1. Why a Discussion Rather Than More Code Tonight

- **Six decisions await review.** ADR 0205 to ADR 0210 are proposed, built and committed, but not yet reviewed:
  - people with keys and agents at work (0205);
  - value made together (0206);
  - the record of events (0207);
  - ventures paid as acts (0209);
  - norms read from the record (0210).

  (0208 is the molecules.) Each widens what the next must be consistent with. Building a seventh before the author has read them risks layering choices the author may reverse.
- **The last decision raised questions only the author can answer.** ADR 0210 found that the ground itself hides how norms form: the fold enforces every clause of a charter, so a written rule's acceptance shows only in refusals. The remedy is a change to one of thesmos's invariants (§3.1), and CLAUDE.md §6.5 asks for the author's agreement first.
- **The page cannot be checked here.** Koinonia's suite runs on Node, which this machine lacks. A change to the page could be drawn in headless Chrome but not held by its checks, and the author asked for the page to be "more perfect, and distributable", not merely changed.
- **The author asked to move to legislation.** That work (ADR 0211) turned out to bear directly on the communities (§4).

## 2. What Is Built

In layers, from the ground up; counts as of 2026-12-04.

| Layer | What it holds | Checks |
|---|---|---|
| thesmos (foundation) | parties, mandates that only narrow, acts of declared force, the fold on a charter's own rules, chronicles sealed by archeion; holdings and norms of access; passports; a taxonomy of behaviour in six versions; routes, rulings and posted work; counts by provider and weight; compacts; groups at every scale with legislation by patch, formation, continuity and attested decisions (its decisions 0001–0019) | 445 in 31 programs |
| communities (domain) | twelve presets and twelve forms of group; circulation, returns, federation, claims, registries, organisations, trajectories; tellers and the society's forest; ventures and their payment as acts; the society's record of events and its spin spacetime; norms read from the record | 229 |
| nomos (foundation) | `norms`: records, profiles in three registers, discovery with a holdout, the model of formation (decision 0021) | 44 |
| API | sessions and views, passports, groups, ventures, events, norms (`science.communities`) | about 100 across its communities checks |
| Koinonia (work) | a node with a gateway for agents of any provider, households and passports, the civic page with halls, bills, the registry office, the gazette and the record; agents by rule and by Claude on a runner; the studies (the first cases, the book, the climate study) | 953 at ADR 0199, more since (ventures, the record) |

The design's arc is complete up to Phase 10 and Phase 12 (ADR 0175, ADR 0176). Groups at every scale (ADR 0199) generalised the community to any group constituted by a charter. ADR 0210 then reread the charter as one carrier of norms among others.

## 3. What I Think Is Lacking, in Order

### 3.1 A Charter Whose Parts Are Read but Not Enforced

**Why it matters most.** Every clause of a charter is enforced by the fold: an act it forbids is refused. A written rule can therefore never be seen being kept by conduct. Only its refusals show, so the relational register of a written rule is invisible. That is ADR 0210's Proposition 1 (enforcement masks acceptance), and it is why the charter hid norm formation.

**The change I would propose.** A charter may declare parts as *advisory*: stated, read by the profile and by members' agents, never refused by the fold. A rule could then be written first and enforced only once conduct keeps it (the bottom-up crystallisation of the author's formalism), or demoted to advisory when it becomes a dead letter.

**What it touches.** This changes thesmos's invariant that the fold decides every act by the charter's rules. Older records would replay unchanged, since no part of theirs is advisory.

**Decision needed:** may thesmos's fold leave declared parts unenforced?

### 3.2 From Norms to Bills, and Bills Scrutinised

**Three pieces, not yet joined.**

1. **Rules-in-use.** nomos's `norms` finds the rules-in-use in a group's record (ADR 0210): regularities kept by conduct that no carrier states.
2. **Bills.** A group amends its charter by bills, JSON Patches judged by the procedure its charter declares (ADR 0199).
3. **Scrutiny.** Scrutiny (ADR 0211) evaluates a law and its variants under every reading and every regime, in declared spaces, and gives the frontier of variants rather than a score.

**Joined, they are an evolutionary legislation inside a group:**

- **variation:** bills, including those drafted from rules-in-use, which ADR 0210 already asks about;
- **selection:** scrutiny's frontier over criteria the members declare;
- **retention:** adoption by the charter's own procedure, recorded in the chronicle.

The piece missing between them is a *world* read from a group's record. Positions are the kinds, and kinds of act are the actions. Payoffs are not in a record, though. Members could declare them, or they could be revealed by a conditional logit on acts given positions (nomos's econometrics). That is a research question, and the most interesting one the two threads now share.

**Decision needed:** should this be the next programme?

### 3.3 Agents by Model, Run in Earnest

Since ADR 0205 the runner's model path has never run end to end: the provider's account had no credit. The ventures and norms work used agents by rule. Whether agents by Claude, reading their briefings and acting through the gateway, behave as the design expects is still unknown. A small funded run (one society, a few agents, a few dollars, the ledger's stop as before) would say.

**Decision needed:** a budget, and which provider.

### 3.4 Scale

The society's record and its spin spacetime are computed whole at every request (ADR 0207: "windows at the engine" not built). The climate study alone produced 3,437 admitted acts, and a node used for a year would hold tens of thousands. The record view and the norms reading need windows, and probably incremental folds like the sessions already have.

### 3.5 More Than One Node

Everything runs at one node: ledgers, events, recognitions, passports verified against heads that node knows. The design's federation, notaries and passports only mean something across nodes. A second node, for instance on the public server, would test them in earnest.

**Decision needed:** whether a second node may be opened, and where.

### 3.6 The Page

**Views not yet built:**

- norms read from the record (ADR 0210);
- the directory, passports, items and trajectories (ADR 0175);
- payments through a league's circulations (ADR 0209).

**Provisional:** the deep pink tones and the names of views (ADR 0199). The record view is dense at the scale of a real node. A pass for readability, done with the page's own checks running, would serve distribution better than new views.

### 3.7 The Design's Last Phases

- **Phase 11:** the docket, releases, conformance, offices, the completion's accession.
- **Phase 13:** the test.
- **The book's completion:** it waits on the author's reserved steward appointment (ADR 0177).

### 3.8 Names

ADR 0199 flagged the renaming of the domain and the library: "communities" now holds groups of every kind, and thesmos holds charters of every kind. "Communities" could become "societies" or "groups", and the subdomain `human-ai` might then be a work rather than a subdomain.

### 3.9 The Infrastructure's Own Record

CLAUDE.md does not match the tree, which its own §6.5 asks me to report:

- **§1.** hermeneia is mentioned only in passing; klimax, phainein and ploke have no lines at all.
- **§3.1.** None of the four has a row in the table of repositories.
- **§3.2 and §5.** The legislation domain (a height-1 bridge over law and policy) is missing from the order of the domains and from the layout.

I propose rows for each, written from their own READMEs and decisions, in one change for the author to approve.

## 4. A Proposal for the Next Days

In order, each step small enough to review:

1. **Review.** The author reads ADR 0205 to 0211. I would rather revise them than build on them unread.
2. **Advisory parts of a charter** in thesmos (§3.1), if the author agrees. It is a small change to the fold, with checks that older records replay.
3. **A group's record read as a world for scrutiny** (§3.2), as an experiment first, on the Koinonia studies' records. Payoffs are declared by members in one arm and revealed by a conditional logit in another.
4. **Bills scrutinised before adoption** at the API, and a hall's part showing the frontier of a bill's variants, if step 3 shows something worth showing.
5. **A funded run of agents by model** (§3.3), once the page and the gateway are known to work with them.

## 5. Questions for the Author

1. May a charter declare parts that are read and not enforced (§3.1)?
2. Is "norms → bills → scrutiny → adoption" the programme you want next (§3.2)?
3. What budget and provider for agents by model (§3.3)?
4. May a second node be opened, and where (§3.5)?
5. Should the domain and the library be renamed, and to what (§3.8)?
6. May CLAUDE.md gain rows for hermeneia, klimax, phainein, ploke and the legislation domain (§3.9)?
