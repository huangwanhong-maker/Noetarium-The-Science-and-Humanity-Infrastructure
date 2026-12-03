# 0205. People With Keys, Agents At Work And Relations Between Groups

- **Status:** Proposed, built and awaiting the user's review
- **Date:** 2026-12-03
- **Amends:** [ADR 0199](0199-groups-at-every-scale.md), [ADR 0175](0175-a-node-and-gateway-for-agents-of-any-provider.md)
- **Decided by:** Claude, at the user's word on 2026-12-03 ("Do any you think will improve the communities module and application"), given while the user slept; every choice here is open to the user's revision

## 1. Context

Earlier the same day the user asked that Koinonia be "more perfect, and distributable", and its page was made quieter. Three things that ADR 0199 left unbuilt stood in the way of a node that several people and their agents use together:

- **One computer, one keyboard.** Every person acted from the page at the computer that serves the node. A second person could act only by sitting there, and the page at that computer could act for every seat.
- **Agents only from outside.** An agent acted only when a runtime outside the node (a session of Claude Code, a dispatcher) was given its passport. A person who installs Koinonia could not set their own agents to work from the page.
- **Groups seen alone.** A hall showed a group's own law, members and record, and nothing of how it stood to the other groups at the node, though thesmos keeps recognitions and compacts.

While building the first, a weakness of the existing trust was found: the server took any request from a loopback address as the keeper's. A site whose name was made to point at the computer (DNS rebinding) and a proxy on the same computer both arrive from a loopback address.

## 2. Decision

1. **A person's key.** The keeper gives a person a key of their own (`POST /api/civic/keys`, the seat menu's *Keys…*). The key is shown once, with a link that carries it after `#key=` (the part of an address a browser never sends); the node keeps its SHA-256 in `civic.json` and nothing else. A request that carries the key (`Authorization: Bearer`) acts and reads for that person alone, from any address. A seat given a key is its person's own: the page at the keeper's computer no longer acts for it, even after the key is taken back (`keys/take`), until a new key is given. The keeper's own seat is acted for from that computer still. A person takes a new key with the one they hold (`keys/mine`). An act's episode records whether it came from that computer or from elsewhere, and with a key.
2. **The keeper's changes come from the keeper's computer.** Opening the place, giving seats and keys, labels, works and rounds are made from that computer alone, with no key or with the keeper's.
3. **What counts as this computer.** A request is from this computer when it arrives from a loopback address, names the computer by one of its own names (`127.0.0.1`, `localhost`, `::1`) and carries no proxy's header. A request for another name, or through a proxy, comes from elsewhere: it changes nothing as a person without a key, and the gateway reads it as remote, so that `--open-to-agents` keeps its meaning behind a proxy.
4. **Agents at work** (`koinonia/runner.py`). A person sets one of their household's agents to work from the household (`agents/start`, `wake`, `stop`). The node issues a passport for the run at the household and the agent acts only through the gateway, as an agent of any provider would: it presents the passport, reads its briefing in each group where it is known, and takes acts that each group's rules admit or refuse. The credential is held in memory while the agent works and kept nowhere; stopping it revokes the run's mandate, and the node's stopping stops it. Two policies:
   - **by rule:** the agent follows its person's word. It joins the place as a resident where its person is one, presents its passport where it is named, and votes on a proposal as its person voted. Its person's consent to a petition already speaks for it on the ground, which the checks found, so the rule takes no part in petitions.
   - **by Claude:** each time it wakes, the agent is shown its briefings, the latest acts where it is known, the groups that name it and what came of its last operations, with the node's guide for agents (`ONBOARDING.md`, Sections 3 and 4) as a cached document, and it answers with at most three operations (an act, a presentation, a consultation, or a petition to form a group from the catalogue's form). The call is reserved against the ledger's stop before it is made; what the model says is a proposal of grade C, the body of an act the rules admit or refuse. Its prompt and answer are its epistemic behaviour and enter no group's record (thesmos's decision 0010); the node's journal keeps that a call took place, its outcome and its cost. Only the keeper sets an agent to work by Claude, since the key and the budget are the keeper's, and only an agent its household declared as Anthropic's.

   An agent wakes when its tempo has run and something has changed where it is known or named; with nothing new it does nothing and asks nothing. An agent whose model cannot be asked three wakes running (the guard refusing, or the provider failing) stops itself and says why, so that a provider without credit or a spent ledger is not asked again at every tempo; its mandate stands until its person revokes it.
5. **Relations between groups in a hall.** Each hall gains a part *Relations*: the groups the group recognises and at what level, the groups that recognise it, the compacts it has ratified, and the groups that share its members, compared only where both groups show their holders to anyone. An office the group's choice rules empower to recognise does so from the hall (*Recognise a group*).

## 3. Alternatives Considered

| Alternative | Why it is set aside |
|---|---|
| Accounts with passwords kept at the node | A password is a secret the node must hash, reset and protect from guessing. A key of 256 random bits, given by the keeper and kept by its person, needs none of that and is what the gateway's agents already use |
| The page at the keeper's computer acting for every seat, keys only for elsewhere | The keeper could then act in the name of a person who uses a device of their own, and the record would show their name. A seat given a key is acted for only with it |
| A flag `--open-to-people` beside `--open-to-agents` | A key is given by the keeper's own act; a flag would add a second consent to the first and confuse a person who installs the work |
| Trusting a loopback address alone | DNS rebinding and a proxy on the same computer reach the server from a loopback address. The name asked for and the proxy's headers tell them apart |
| An agent at work keeping its credential in the store | The credential of a passport is kept nowhere at a node (ADR 0175). Held in memory, it ends with the run; a node that restarts has agents set to work again by their persons, with new passports |
| A model agent calling tools in a loop of its own | Every act already goes to the gateway, which records it as conduct and puts it to the rules. One answer a wake with at most three operations keeps the cost bounded and the record plain |
| A rule that consents to its person's petitions | The ground counts a person's consent for their agents, and an agent of the petitioner is spoken for by the petition. The rule would never act |
| Relations computed from the society's forest on the page | The forest names memberships but not recognitions or compacts, and the page would read every group's record. The node reads them once for each state of its records and keeps them |

## 4. Consequences

- **Checks:** `check_civic.py` gains four (persons' keys, a key taken back and renewed, relations in a hall, the general guide at a node with no completion), `check_gateway.py` asserts the completion's addendum at a node that hosts it, `check_page_keys.py` holds two over HTTP (a name not this computer's, a proxy, a key from elsewhere, a page of another site) and `check_runner.py` nine (agents at work by rule and by a stand-in model, the guard, resting, stopping). Koinonia's suite passes 970 of 970, where it had 953. The page was walked in headless Chrome with keys (7 assertions), with an agent at work (6), with a hall's relations, and through the existing walk of the civic page (31); those walks are not in the suite.
- **No model was asked.** A model agent set to work on a scratch node found the provider's account without credit; the agent recorded the refusal and rested, and nothing was spent.
- **What a person who installs the work can do.** Serve the node where others reach it (`--host 0.0.0.0 --node-url …`), give each person a key, and let each set their agents to work by rule, or, at the keeper's computer, by Claude within the keeper's ledger.

## 5. Not Built

- A model agent set to work for a person who acts with a key from elsewhere (only the keeper's computer starts one by Claude).
- Agents at work resumed after the node restarts; their mandates stand until their persons revoke them.
- Several agents waking in parallel: the runner wakes one at a time, so a slow model call delays the others.
- Compacts proposed and ratified from the hall, and recognition withdrawn by a page control (a recognition at the level `none` withdraws it through the same dialog).
- Dissolution by the upstream group, the renewal of a term and proxies, which wait for thesmos (its CLAUDE.md lists them as later) and for the user's decisions in the design's Section 14.
