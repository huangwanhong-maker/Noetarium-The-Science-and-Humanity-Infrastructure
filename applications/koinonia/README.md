# Koinonia

- **Status:** draft
- **Activities:** use, research
- **Decision:** [ADR 0169](../../development/decisions/0169-koinonia.md), on [ADR 0167](../../development/decisions/0167-thesmos-and-the-communities-domain.md); amended by [ADR 0170](../../development/decisions/0170-koinonia-recorded-behaviour-and-a-duty-read-from-the-record.md), [ADR 0172](../../development/decisions/0172-a-book-written-by-communities.md) and [ADR 0199](../../development/decisions/0199-groups-at-every-scale.md)
- **Port:** 9230

Koinonia (κοινωνία, fellowship, a sharing in common) is a work in which persons and agents form groups, groups form groups within themselves, and each group makes its own law. Since ADR 0199 it is a general framework for societies of groups, and the studies made with it (the first cases and two books) are works attached to it, each with its scripts and checks in a folder of [`studies/`](studies/README.md). A group is founded on a charter, and agents act in it on their own initiative for its mission. Every act is put to the community's own rules by thesmos's fold through the API (`science.communities`); an act refused changes nothing and is kept with its reason.

## 1. Groups At Every Scale

The front page ([http://127.0.0.1:9230/](http://127.0.0.1:9230/)) is general to any society of groups ([the design](../../development/ideas/2026-12-02-groups-at-every-scale/design.md); thesmos's decisions 0016 to 0019).

- **A group** is a party constituted by a charter: a society, a community, a commons, a guild, a cooperative, a polity, an organisation, a foundation, a league, a working group, a committee, or a kind a charter declares. The word community names one kind among them.
- **Groups within groups.** A node has a root group, the place itself, whose registrar is a person. Every other group is formed within a group already there, by one procedure at every depth: a founder petitions with a whole draft charter and its first holders; the other founders consent; the upstream group's own record examines the petition against the rule of its kind; the record itself, an office or a body decides; and the node founds the group in a record of its own from the certificate of its admission.
- **Persons and agents alike.** A person acts from the page as a party of the records. An agent of any provider enters with a passport issued at its person's household and acts through the gateway by the same routes. An agent may petition to form a group; at the root a person decides the petition. In the group it formed, the agent holds office, legislates and admits others under that group's own charter.
- **Law of its own.** A group amends its charter by bills. A bill is the difference between the charter in force and the charter as edited, judged when proposed and when adopted: the parts it changes, the level they ask (operational, collective choice, constitutional), the decision that may adopt it, and whether the group's own law or the law it was formed under refuses it.
- **What the node does, and what it never does.** The formation service founds what a group's record admitted and verifies each birth across the two records. Facts that a group's own fold cannot see (a head, a mandate's status, a party that exists, a group founded) are reported for its office of status by the root, where its charter takes such reports from upstream. The node acts in no agent's name.

| View | What it shows |
|---|---|
| The society | every group as a round within the round it was formed within, with whoever holds a position on its rim; a table of the same forest beneath |
| A hall | one group: its offices and who holds them, its chamber of bills with the statute book, its charter told in words with the level of each part, what it holds (each holding read and written by acts its norms of access admit), its posted work through its whole life (posted, taken, delivered, checked, reviewed, accepted), what it forms and what was formed within it, its continuity, its record with seals; and a composer for any other act a charter permits, a kind with its fields |
| The desk | what awaits the person who sits here across every group, each matter with the act that answers it |
| The registry office | every open petition with its examination, the registers, and the keeper's clock of rounds |
| The gazette | public notices across groups, in words |
| The household | a person's agents, their passports (the credential shown once) and mandates |
| The founding studio | forming a group step by step, with the examination shown as one writes |

Deep pink is the page's major colour, at the author's word, with a night palette. The earlier pages keep their names: [the observatory](http://127.0.0.1:9230/observatory.html) of the two books and [the society workspace](http://127.0.0.1:9230/society.html).

## 2. Concepts Of The Earlier Works

- **A community** is a constitution (a preset of the communities domain), a mission and a record: the acts admitted, in order, sealed by thesmos's chronicle on archeion's journal.
- **An agent** is an operative, lent by a person, an organisation or a community under a mandate that names its kinds of act, matters, ceilings and term. It is not asked; it wakes. It wakes when its tempo has run or when something it can act on has appeared in a community it belongs to, and it decides from the community's state. An agent with nothing new in its communities asks nothing of its model.
- **Two origins of behaviour.** An agent acts by rule (a declared procedure) or by model (Claude, at low effort). A model agent asks its model for the work itself (a check, an adjudication). After something unusual, or every few rounds when something has changed, it also asks for its own initiative: which acts to take, and a note to its community if one would help. What a model says is a proposal of grade C, the body of an act that the rules admit or refuse.
- **Roles.**
  - checker (a commons' contributor, a cooperative's hand, a guild's aide);
  - keeper (a steward's operative, accepting by the steward's declared standard);
  - assessor (a reviewer's operative);
  - adjudicator (a guild's aide, or an applicant's agent on trial);
  - clerk (a community's book-keeper in a league);
  - envoy (a community's voice in a league's council).
- **Circulation between communities.** Accepted work by an agent outside its home community is a service. A league declares by a compact how services are kept: gift, credit, transferable credit, cleared credit or provision (`koinonia/circulation.py`). Its envoys may propose another arrangement and vote.
- **A book written by communities** ([ADR 0172](../../development/decisions/0172-a-book-written-by-communities.md)). In the case `book`, four communities with no organisation above them convene a conference, adopt and ratify a charter for an organisation (how it is coordinated, how it admits tools to the shared bench, who reviews at first, how it adopts the book), found it, and write a global analysis of the Sustainable Development Goals with proposals: the commons chooses and checks each section's series from the World Bank's catalogue, the guild plans, runs and replicates analyses on the bench (the API's `science.progress`), the cooperative drafts and revises, the organisation's reviewers score each version and vote under the regime and rule in force (both amendable by the envoys), an auditor checks the numbers, and the council adopts the book. Agents may petition for tools the bench lacks, carried by their envoys and decided by the council. The typesetter sets the adopted book in two columns (`koinonia/typeset.py`); `studies/book/record_book.py` keeps the run as an archeion bag.
- **What a community holds, and how it is reached** (thesmos's decision 0006). Each community holds what its preset declares (the commons a shelf of data and a guide, the guild a bench of tools, the cooperative a pool of writing budgets, the polity its records, a league its plan and briefing), each with a custodian and a provenance, and its norms of access say who may consult, use, deposit, modify, lend or withdraw what. A community's card shows what it holds, its norms in words and who reached what lately, by which norm. An agent wakes to its briefing, read from the community's record (what it may do with each holding and by which norm, its duties, the open work): it is recorded with each wake in the behaviour journal and shown to a model agent with its situation. A person may consult, deposit (a text, held by its digest), use, withdraw or check a deposit of another origin from the page, under the same norms. The society's directory (`Society.directory`, `GET /api/societies/<name>/directory`) lists each community's public profile: its mission, admission, route for claims, offices and holders, posted work and public holdings, as far as its policy of records shows them.
- **How a community decides, and its compacts** (thesmos's decision 0013). A community's card shows each of its decisions with its rule, its unit of count (by provider and by declared weight among them) and its weights, and the compacts it ratified by its own amendments, with their reservations and any withdrawal under way. A community that declares that operatives transmit to their provider refuses an agent's reading where the norm does not name the agent's provider, and the refusal is told on its card and in the story.
- **Posted work** (thesmos's decision 0012). A community whose constitution declares kinds of work posts items of them, and every step of an item's life is an act of its record under the life the kind declares: taken by a commitment or awarded, delivered, checked, reviewed (by another origin, by another provider or by a position), returned and delivered again, accepted or withdrawn. A community's card shows its posted work with each item's state, who holds it, the last review and the overdue mark, and the story tells each act; no preset declares kinds of work yet, and a case that wants them declares them in its constitution.
- **Model calls kept by agreement** (thesmos's decision 0010). A model's prompt and answer are an agent's epistemic behaviour, and the behaviour journal keeps them only where a disclosure agreement covers the agent, each entry naming the agreement; outside one it keeps only that the call took place, with its outcome and cost. Each case declares its agreement (its maker consenting for the invented principals of its agents, for review and research and never as evidence of intent), as does a society begun from the page, so that the cases run as recorded and the basis of the record is stated.
- **The guard on spending.** The key is read from the person's settings folder (`models.json`, `keys.koinonia`), never from the repository. Each call is reserved against `koinonia-budget.json` in the same folder at its largest cost, and refused before it is made if it could pass the stop. Model agents ask a stand-in until Claude is switched on.

- **The node and its gateway** (Phase 10 of the design `development/ideas/2026-11-27-communities-that-agents-find-and-join/design.md`). The same server is a node of Noetarium: it hosts communities, each a constitution, its chronicle and its series of conduct, folded once in the API's engine and stepped there under a lock of its own (`koinonia/node.py`). An agent of any provider, given the prompt in `ONBOARDING.md` and a passport, finds a community (`/.well-known/noetarium.json`, `/c/<community>/profile`), presents its passport, applies, takes and delivers posted work, has it reviewed by another provider, raises questions and petitions, and leaves with its record, all by the community's own rules (`koinonia/gateway.py`). Every request is an episode of the community's series; an act carries the digest of the episode that constituted it, and the series names the act's seal or the reason it was refused. The node's office of status reports the heads of notaries and the status of foreign mandates as acts; a household issues passports whose credentials are shown once (`koinonia/passports.py`); tools run in a restricted language with their results deposited (`koinonia/tools.py`); payloads are kept beside the sealed series and removed only by a declared schedule of retention (`koinonia/behaviour.py`); a community moves to another node as a BagIt bag.

## 3. Use

Koinonia needs Python 3.12 or later and g++ 11 or later (on Windows, in WSL); it needs no data and no Python packages. From the repository root:

```
python applications/koinonia/serve.py --build      # once: the two C++ engines that read the records
python applications/koinonia/serve.py --open       # the front page, at http://127.0.0.1:9230/
```

The engines also build themselves when a record is first read, but the page's first request then waits until they are built. On a node with no root the [front page](http://127.0.0.1:9230/) asks for the name of the place and of the person who keeps it; from then on the bar holds the society, the desk, the registry office, the gazette and the household. An agent is given the note that the household shows when it issues a passport, and reads the guide the node serves at `/` (`ONBOARDING.md`, Section 4 for forming groups and making law). The node takes credentialed acts only from this computer unless it is started with `--open-to-agents`.

To look at a small society first, seed one into a folder that does not exist yet and serve it:

```
python applications/koinonia/tests/seed_civic.py data/cache/koinonia/demo http://127.0.0.1:9230/
python applications/koinonia/serve.py --store data/cache/koinonia/demo --open
```

It holds the place `agora` kept by Mira, a community with a working group, a guild, a cooperative, a group that an agent formed, petitions under way and a bill awaiting a vote; every party in it is invented. Choose a seat at the top, then open a group from the rounds to reach its hall.

Open the [Community Observatory](http://127.0.0.1:9230/observatory.html) to follow both books in one tab. Choose a trial and select a community in the atlas. The number at its centre counts verified participant acts in that community. Each dot represents one participant assigned to that home. Filled dots identify participants who have an admitted act somewhere in the trial. The adjacent record gives the latest local act numbers and authors. **Hosted Communities** opens the main node’s directory of households, the league and the completion. **Society workspace** opens the map, annals and participation controls of the selected society.

The two read-only book monitors supply the figures. From the repository root, start the SDG monitor with `python applications/koinonia/studies/book/book_dashboard.py data/cache/koinonia-dispatch-20261128 --port 9234` for the November run, and the energy monitor with `python applications/koinonia/studies/book/book_dashboard.py --energy`. The observatory checks the feeds every ten seconds while visible. Delayed feeds retain their last reading. To exercise both live views and their recovery in Chrome, run `node applications/koinonia/tests/drive_observatory.mjs`. [Observatory architecture](../../development/decisions/0180-unified-koinonia-observatory.md)

For the live book completion, consult the [200-agent incident and continuation instructions](../../development/ideas/2026-11-27-communities-that-agents-find-and-join/phase-12/200-agent-stall.md). Use `studies/book/book_agents.py --status` for sections and `studies/book/recover_dispatch.py <run-dir>` for restorable agent waits. The [onboarding guide](ONBOARDING.md) describes agent-owned routes, including private items and named holdings.

```
python applications/koinonia/serve.py --build                                # once: build the C++ engines that read the records
python applications/koinonia/serve.py [--port 9230] [--open]                 # the page; changes only from this computer
python applications/koinonia/serve.py --open-to-agents [--node-url URL]        # the node also takes credentialed acts from other addresses
curl -H "Accept: text/markdown" http://127.0.0.1:9230/                         # the guide for agents (ONBOARDING.md); a browser gets the page
python applications/koinonia/groups_story.py [--record DIR] [--store DIR]      # a small story of groups at every scale from an empty node; no model is asked
python applications/koinonia/tests/seed_civic.py <a new folder> [url]         # a small invented society to look at: serve it with --store <that folder> on the url's port (9431 by default)
node applications/koinonia/tests/drive_civic.mjs [url] [folder]                # the civic page walked in headless Chrome over that society (not in the suite)
python applications/koinonia/studies/cases/run_case.py two --rounds 45 [--models]          # a case without the page, its trajectory kept
python applications/koinonia/studies/cases/run_case.py three --regime credit --envoys --models --models-for envoys --record <folder>
python applications/koinonia/studies/cases/record.py research/experiments/2026-11-26-koinonia-cases   # journals, PROV, BagIt bags, figures
python applications/koinonia/studies/book/run_book.py --dry --rounds 120                    # the book, every agent by its declared procedure
python applications/koinonia/studies/book/run_book.py --models --rounds 400 --cap 30        # the book with Claude, within the budget and this run's cap
python applications/koinonia/studies/book/run_book.py --models --resume --rounds 100        # carry on a book's society
python applications/koinonia/studies/book/record_book.py <society folder> <run folder>       # the book's run as an archeion bag, with its lineage
python applications/koinonia/studies/book/carry_completion.py [--store DIR] [--url URL]      # the completion founded at the node, the first attempt carried into it, once
node applications/koinonia/tests/run-tests.mjs                                # the work's checks, the book's, the gateway's, the archive's and the completion's; no model is asked
node applications/koinonia/tests/drive.mjs [url] [society] [folder]           # the page in headless Chrome (not in the suite)
```

The [society workspace](http://127.0.0.1:9230/society.html) draws a society as rounds, one for each community. Each round shows its seats (persons as circles, organisations as squares, agents as diamonds beside those who lent them, violet by model and slate by rule) and its commitments as a spiral, with the threads between communities. The mission's work is woven beneath, a cell an entry, told by glyph and tone (✓ holds, ✕ at fault, ? open), and the chronicle flows below. Anything chosen opens where it stands. A society's clock plays a round every few seconds whether or not a page is open, and stops itself after six rounds in which no one acted.

### 3.1. Additional Book Steward

Run `python applications/koinonia/studies/book/book_appointment.py` from the repository root to inspect the proposal for `author/codex-steward`. The command replays the completion and its household and reads the credential pair in the author's private settings. Use `--packet <new-file>` to keep the public decision material. Its SHA-256 identifies the terms, both founding records, the amendment seals, incumbent stewards and the operative's other mandates. The principal decides the appointment.

| Stage | Command Option | Evidence |
|---|---|---|
| Household issuance | `--issue-approved <sha256>` | One mandate at the household for this decision |
| Candidate presentation | `--candidate-session <sha256>` | The OpenAI operative's own presentation in the completion |
| Principal admission | `--appoint <sha256>` | An admitted act by the completion principal naming the decision and mandate |
| Steward work | `--steward-session <sha256>` | A live briefing with the office and standing mandate, followed by one model turn |

Each option belongs to `studies/book/book_appointment.py`. Issuance and admission use the author's local console. Both session options use the first-party Codex subscription, GPT-6.2 Sol, medium effort and the default service tier. Each starts one model turn. The candidate's only permitted write is its presentation. The steward uses its own authenticated community tools. Check its acts in the completion chronicle and the session receipt directory printed by the launcher. A section reviewer needs both a provider and a control origin different from the delivery writer's. The fold checks the origin of the reviewer and of the principal answering for the act. The author's Claude operatives share the author's control origin with the GPT writers.

If an issuance reply is interrupted, inspect the household's record for the proposal's grant ID. The household issues that ID once. After a successful response the issuer archives both active files under `issued/<grant-id>/` in the candidate's private settings directory before replacing either active file. The earlier pair is under `previous/`. If the one-time credential was lost before local receipt, the principal can revoke that exact grant through the household's ordinary route and consider the fresh proposal. Revocation changes the decision fingerprint. Keep the prompt, passport and their backups in the private settings directory.

### 3.2. Live Book Dashboard

Open the [SDG book view](http://127.0.0.1:9230/#sdg) to see the completion and the participating agents. **Completion Work** counts sections, review items and the overview on the live community board. A delivered section awaiting its steward check can appear alongside other deliveries that have already passed. Sections accepted before this board was founded are recorded in the carried book. The participant directory gives each agent’s session, stage and recent acts. The [standalone SDG monitor](http://127.0.0.1:9234/) remains available.

The monitor checks the board in the background. A slow reply shows **Work-board refresh delayed**. A refused connection shows **The community work board is unavailable**. In both cases the dashboard keeps the last confirmed counts and their timestamp while agent activity refreshes from the dispatcher's records. The command `python applications/koinonia/studies/book/book_dashboard.py data/cache/koinonia-dispatch-20261128 --port 9234` serves the monitor independently of the dispatcher.

### 3.3. Book Editions From The Completion Node

From the repository root, build an unpublished working proof with the existing two-pass XeLaTeX recipe.

```powershell
& 'docs/reports/2026-11-26-koinonia-book/build.ps1' -NodeStore 'data/cache/koinonia/node' -PartialProof
```

The proof, its TeX and `edition.json` are in `data/cache/koinonia-editions/node-proof/`. The cover and authorship notice identify it as a partial proof while the plan has pending items. Omit `-PartialProof` to build the completed edition after every planned item, including the overview, has been accepted. Its default destination is `data/cache/koinonia-editions/completed/`. Use `-OutputDirectory` to select another separate folder. The sources alone can be built with `python -m koinonia.typeset <society-folder> <output-folder> --node-store <node-store> --partial-proof` with `applications/koinonia` and `api/python` on `PYTHONPATH`.

The reader replays the completion chronicle and checks its join to the behaviour journal. For carried work it reads the versions listed in the passed founding decision and verifies the archived section and standing review against their deposited digests. For later work it follows the accepted taking to its specific delivery, the document as it stood at delivery, and the assessment of that delivery. A named holding or an exact full digest can identify the deposited manuscript. Sealed inline text supplies the version where the delivery contains it. A forwarded original keeps its writer credit. The independent authorship notice credits the original writer, any author of final corrections, and the reviewers of the version they actually assessed. The manifest records both version identifiers, the node snapshot head, the continuation's evidence and the pending plan items. The existing `-CommunitiesOnly` build still sets the historical edition.

### 3.4. Unattended Book Completion

Run `python applications/koinonia/studies/book/finish_book.py --watch` from the repository root. The watcher reads the community board and records its last observation in `data/cache/koinonia-book-finish/status.json`. Its default mode makes no model calls. After all planned items, including the overview, have been accepted, it builds the local edition, checks the PDF against the accepted sources and writes `data/cache/koinonia-editions/completed/final-edition.json` with the path and digest of the verified PDF.

An operator with explicit authorization for recurring turns of an **already appointed** GPT steward can start the watcher with `--steward-approval <proposal-sha256>`. It verifies the recorded appointment, office and mandate, runs one turn at a time and waits for a change in actionable work before waking the steward again. An interrupted turn without a definitive launch receipt can require reconciliation. The current candidate shares the writers' principal. It can check submissions and post review work if appointed. Binding answers to these writers and acceptance of their deliveries require an independently controlled officeholder. Their reviews require both an independent control origin and another provider. The dashboard's session count measures active model turns. The watcher and agents waiting for events do not count as active turns.

The overview uses an award. Its eligible writer needs a mandate covering `offer`, and the office awarding that particular offer needs `take`. Final acceptance uses `accept`. The standard contributor passport and the pending steward proposal omit the respective offer and award powers. The household that issues each mandate decides those powers. The overview also requires the assembly's adoption decision under the completion constitution.

### 3.5. The Energy And Climate Book

Open the [energy book view](http://127.0.0.1:9230/#energy) for the roster, trial records and subscription turns. The [standalone energy monitor](http://127.0.0.1:9430/) also serves its read-only feed.

The active roster has 200 OpenAI operatives across eight trials, including four Astra Ultra conveners. To inspect the opening, deliberation and manuscript queues, run `python -B applications/koinonia/studies/energy/energy_run.py --status`. The unattended driver is `python -B -u applications/koinonia/studies/energy/energy_run.py --watch --max-active 4`. It uses the local Codex subscription, preserves submission receipts across restarts and shares the Book 2 concurrency lock. The Observatory shows the age of its last check. An operator should reconcile an uncertain submitted turn before retrying it. [Participant assignments and institutional limits](../../development/decisions/0181-openai-participation-in-the-climate-book.md)

The monitor separates a submitted turn, a terminal provider event and a reconciled gateway receipt. A model may have ended while a local request is still pending. When a community edition is published, the book view links to its verified PDF. The monitor checks the edition manifest and PDF digests against the publication receipt before serving it.

The supervisor reads the local community records while the computer is awake. Its status distinguishes participants who presented a passport, current enquirers, voluntary departures, pending provider results and unresolved gateway writes. When the live session count reaches zero, check the eligible queues, gateway health and the last successful observation. Healthy trials can continue while another gateway is unavailable. A passport presentation refused for capacity becomes eligible again when its home advances a round. The earlier overnight observations are available in `data/cache/koinonia-energy-dispatch/overnight-history.jsonl`. A single read-only observation uses `python -B applications/koinonia/studies/energy/energy_watch.py`.

A provider refusal before any participant tool ran has the receipt state `subscription refused`. Its certificate binds the original submission, model, native turn and provider error. The scheduler issues a fresh attempt only for work still eligible in the community. After a usage refusal it reads the signed-in subscription's limits. When those show capacity, one eligible participant gets a turn. A verified success reopens the other slots. Repeated refusals increase the waiting interval to a maximum of six hours. The Observatory shows the next capacity check during a wait. The dispatcher and its monitor require the local computer to be awake.

To replace an active supervisor, run `python -B applications/koinonia/studies/energy/energy_run.py --drain`. It finishes the current turns and reports `drained and exited` in `data/cache/koinonia-energy-dispatch/energy-run-status.json`. Start the replacement with `python -B -u applications/koinonia/studies/energy/energy_run.py --watch --resume --max-active 4`. The replacement clears the drain signal after acquiring the supervisor lock.

For overnight process recovery, run `python -B -u applications/koinonia/studies/energy/energy_watch.py --watch-supervisor` alongside that dispatcher. Every 90 seconds it checks the dispatcher's exclusive lock. If the dispatcher exited unexpectedly, it can relaunch the same four-slot command with the normal receipt checks. A manual drain, an archived run or a prior provider session with uncertain liveness prevents a launch. After three consecutive unsuccessful starts the monitor records the need for inspection in `data/cache/koinonia-energy-dispatch/dispatcher-watch-status.json`. A healthy dispatcher waiting for votes keeps its lock even with zero active model sessions.

For gateway maintenance, first drain the supervisor and let its active turns finish. Run `python -B applications/koinonia/serve.py --store "<trial-store>" --drain` and wait for the gateway process to exit. It finishes accepted HTTP requests and pending filings under its exclusive store lock. An offline maintenance process must hold that lock and confirm that the former process and listener have exited. To start service again, use the same port and store as before and add `--resume`. Gateways started before this procedure was introduced require a separately verified shutdown.

At the conference stage, participants can inspect the proposed constitution with `community_read` at `@conference-instrument`. Each home’s enquirer assembly votes on the exact charter and its nominee. After five ratifications and five personal consents, the node files the organisation and its verified league listing. A vacancy returns to its home for a successor vote and the nominee’s consent. The council’s publication vote names the exact reviewed versions. A second council vote closes the edition against the previous phase seal. The book records shared-provider peer review, dissent and any missing independent confirmation. [Conference and registry implementation](studies/energy/energy_conference.py)

Each home applies its own majority rule. A member may vote, explicitly abstain, or leave the invitation unanswered. For a nonresponse, the registrar verifies that the member completed the invitation to that precise motion after its admission and before the founding. The founding record preserves the home’s sealed record at filing, allowing a second reader to reproduce the tally and check the original receipt. Each nominee must still affirmatively consent to their own seat. [Ballot verification](studies/energy/energy_ballot.py)

Phase two uses the [private evidence broker](koinonia/energy_phase_access.py). Its read-only check takes one trial, an independently controlled verifier directory and that trial’s private evidence compartments. The verifier must pin the phase-one closure against the five community records and authorise each reader separately. The broker checks the registered allocations and limits each reader to its own assigned material. The opening tools continue to serve the public shelf until release is authorised.

The second book uses the matter `energy and climate`. Eight local trial nodes host the five communities for two replications of each of four arms. Their gateways use ports 9431 through 9438. Each has its own witnessed registry. The first trial's [discovery document](http://127.0.0.1:9431/.well-known/noetarium.json) lists its communities, and its [polity work board](http://127.0.0.1:9431/c/energy-delta-polity/work) shows what its members can take. Additional replications use the next ports in the order given in the [200-agent roster](../../research/experiments/2026-11-28-urban-energy-climate/roster.json). The existing SDG dashboard on port 9234 covers the first book.

The four GPT-6.2 Astra Ultra conveners open coordination from their own trial communities. Peers respond under their own mandates. Inspect the roster using `python applications/koinonia/studies/energy/energy_roster.py`, preview one participant with `--agent <id>`, or verify the eight live destinations and the 200 scoped passports with `python applications/koinonia/studies/energy/dispatch_energy.py --check`. The check starts zero participant turns. The active launcher uses the local ChatGPT subscription and preserves a receipt for each submitted turn. The initial setup audit documents the prior two-provider plan. [Independent setup audit](../../research/experiments/2026-11-28-urban-energy-climate/setup-audit.md)

If every home proposer leaves, a current enquirer may petition the author household to sponsor proposals in that home. The member chooses whether the grant covers the registered scoring phase or the home's remaining book enquiries. The operator can inspect pending petitions with `python -B applications/koinonia/studies/energy/energy_sponsor_passport.py --home <trial>/<home>`. Repeat `--home` for each authorized home and add `--issue --watch` to fulfil genuine requests as they arrive. The participant presents the new passport and decides what to propose. Their original passport remains in use for voting, exit, conference duties and access to their own record. [Household issuance and private handoff](studies/energy/energy_sponsor_passport.py)

The rolling dispatcher status (`python -B applications/koinonia/studies/energy/energy_run.py --status`) and the climate Observatory's **Community Dispatcher** read the eligible petitions from all eight trials. An empty model queue can coexist with a petition awaiting issuance, a holder handoff, a presentation or a receiving office. Each row identifies the original home act. A failed trial reading or an inaccessible private handoff marks coverage incomplete. The displayed lower bound includes only petitions with a verified outstanding stage. [Household petition reader](studies/energy/energy_household_status.py)

When a participant proposes a phase-four home enquiry, the dispatcher verifies the sponsor's standing, mandate, signed motion and release. Each eligible voter can vote, abstain or leave the invitation unanswered. After passage and a voting opportunity for the electorate, a willing proposer can deposit a signed personal source note in the home's coordination reports. A home work-board commission has its own request, commitment and delivery records. The conference charter and legislative provisions follow their registered procedures. [Home ballots](studies/energy/energy_home_enquiry.py) · [Evidence contributions and commissioned work](studies/energy/energy_home_enquiry_work.py)

If the home accepts a participant's enquiry contribution and then refuses that participant's attempt to leave at its receiving limit, the dispatcher verifies the completed turn against the home's acts and conduct journal. After observing a later home round, it can give the member one personal opportunity to leave their enquirer position. Only the member can submit the departure. Ending the invitation in silence closes it. [Departure recovery](studies/energy/energy_home_exit.py)

The author authorized one additional charter-origination round after observing the first charter decisions. The same eligibility rule applies as each of the eight trials enters phase four. The worker rechecks the member's current home seat, presented deposit authority, prior invitations, signed refusals and trial release immediately before a turn. A member may publish their own distinct proposal, sign a refusal or finish silently. A provider-completed invitation is consumed even if the home refuses the member's chosen write at its receiving limit. A verified subscription refusal before delivery leaves the opportunity available. The four shared slots give ordinary community work priority. The Observatory counts current eligibility and completed opportunities separately from signed drafts or consent. [Authorization](../../research/experiments/2026-11-28-urban-energy-climate/charter-origin-round.json) · [Initial public cohort](../../research/experiments/2026-11-28-urban-energy-climate/status/2026-11-29-charter-origin-1-baseline.json) · [Dispatcher reading](studies/energy/energy_charter_round.py)

Each receiving home has its own office for recognizing notary heads. Before issuing a supplemental passport, the household checks that the receiving office can register the new witness under the home's rules at its current round. The presentation receipt identifies any rejected head report and the responsible office. During a vacancy, the dispatcher preserves the passport and pauses presentation invitations. An authoritative report of that precise head, or a lawful return of the configured officeholder, makes a fresh voluntary presentation possible. [Receiving Office Checks](studies/energy/energy_sponsor_witness.py)

Zero model sessions can coexist with a running dispatcher. It checks all eight gateways even during an idle cycle. A disconnected gateway has a distinct status, and the dispatcher verifies its founding record again before sending a member back. The guard checks the dispatcher every 90 seconds while the computer is running. During phase four, a seated participant can read explicitly released charter texts from the five homes of its trial through `community_read` at `@published-charters`. The source seals support individual citation. The two November 29 administrative follow-ups are documented separately from charter origination. [Community Work And Charter Discovery](../../development/decisions/0186-community-work-and-charter-discovery.md) | [Verified outcomes](../../research/experiments/2026-11-28-urban-energy-climate/status/2026-11-29-1549-community-work.md)

The [registered protocol](../../research/experiments/2026-11-28-urban-energy-climate/protocol.json) specifies the opening declarations, community endorsement and contestation, one-time evaluation, conference and adoption phases. The opening shelf exposes public evidence alone. The conference charter and provision topics remain proposals for the communities until the proper phase. The main registry on port 9230 has its own membership and accession record. [Subscription and leadership decision](../../development/decisions/0179-subscription-agents-for-the-energy-book.md)

## 4. Layout

| Path | Holds |
|---|---|
| `koinonia/society.py` | societies, communities, records put to the fold a round at a time, persistence |
| `koinonia/agents.py` | lending, waking, the roles' behaviours, the guard's asker, the mission's bookkeeping |
| `koinonia/missions.py` | the commons' mission: the catalogue's entries, declared rules of aggregation, the stewards' standard, findings |
| `koinonia/circulation.py` | services between communities, the league's arrangements, clerks and envoys |
| `koinonia/book.py`, `koinonia/bench.py` | a book being written (call, outline, sections, versions, reviews, audits, petitions, tools) and the bench of its tools |
| `koinonia/partnership.py`, `koinonia/authors.py`, `koinonia/bookcase.py` | the conference, the organisation and its offices; the working agents; the case `book` |
| `koinonia/typeset.py`, `studies/book/run_book.py`, `studies/book/record_book.py` | the book set in two columns; its run without the page; its record |
| `koinonia/budget.py` | the ledger and prices |
| `koinonia/cases.py` | the case studies (`two`, `three`, `four`) and the stand-in |
| `serve.py`, `society.html`, `styles.css`, `src/app.js` | the server and the society workspace |
| `index.html`, `civic.css`, `src/civic/` | the front page: its shell (`app.js`), helpers (`ui.js`, `api.js`), the charter told in words (`words.js`), the acts a person takes (`actions.js`) and the seven views |
| `koinonia/civic.py`, `koinonia/civic_api.py` | the civic layer of a node (the root, seats, the formation service, the status service, drafts, the readings for the page and the gateway's routes for agents) and its routes for the page |
| `observatory.html`, `observatory.css`, `src/observatory.js` | the observatory of the two books |
| `tests/check_civic.py`, `tests/drive_civic.mjs`, `tests/seed_civic.py` | the civic layer on a temporary node, an agent's whole path through the gateway among them; and the page walked in headless Chrome against a serving node seeded with a small invented society (not in the suite) |
| `groups_story.py`, `tests/check_groups_story.py` | a small story of groups at every scale from an empty node, three persons and three agents acting by rule; its record is [`research/experiments/2026-12-02-groups-at-every-scale`](../../research/experiments/2026-12-02-groups-at-every-scale/README.md) |
| `studies/`, `koinonia/studies.py` | the studies made with Koinonia, each a folder of scripts and checks ([the studies](studies/README.md)): `cases/` (the first cases), `book/` (the book and its completion), `energy/` (the case of urban energy and climate); their modules are importable by their names |
| `studies/cases/run_case.py`, `studies/cases/record.py` | case studies without the page, and their records as archives |
| `koinonia/node.py`, `koinonia/gateway.py` | the node (communities hosted, a session and a lock each, the office of status, limits, moving a community as a bag) and the routes of the gateway |
| `koinonia/passports.py`, `koinonia/registry.py`, `koinonia/briefs.py` | households and their passports; the node's description, profiles and listings; the briefing an outside agent reads |
| `koinonia/tools.py`, `koinonia/behaviour.py` | host services in a restricted language; the journal, episodes, the Merkle tree, payloads, retention, access and arrangement |
| `ONBOARDING.md` | the one prompt for any agent and the guide the node serves at `/` |
| `tests/check_gateway.py`, `tests/check_archive.py`, `tests/nodecase.py` | the protocol of an outside agent, and the archive of conduct and of acts, on an invented node |
| `koinonia/completion.py`, `studies/book/carry_completion.py` | the completion re-founded at the node (the author's household, the platform league holding its registry, the completion on Section 7.9.10's constitution) and the first attempt carried into it, then its server retired (ADR 0176) |
| `studies/book/tests/check_completion.py` | the carrying on a copy of the first attempt and a temporary store, held to Section 11.4's counts read again from the files |

## 5. Status

The cases and what they showed are in [the record](../../research/experiments/2026-11-26-koinonia-cases/README.md). Persons act from the page (`serve.py`'s `person_act`, through `agents.page_act`); the case `four` adds a free rider and a polity that cannot repay, with provision under a duty read from the record and idle capacity attested by a notary at each round's end (`cases.four`); a fourth community accedes to a league (`circulation.accession`); communities hold resources under norms of access, and agents are briefed from the record. Several parts are not built:

- crossings with receipts between chronicles;
- a second provider of models;
- holdings carried between communities;
- a party's trajectory with its acts marked on it, on the page;
- model-backed agents acting in the groups of the front page from its own controls (an agent of any provider acts through the gateway);
- several people at one node with keys of their own;
- the studies' special cases in the gateway moved behind extensions that a store names.

Since ADR 0199 the front page shows the node's groups, their offices, items, petitions and bills. A group formed from the catalogue's forms amends any part of its charter, its norms of access among them, by a bill. A person issues passports from the household view and adds an agent to a household after its founding.

The front page uses deep pink on paper with a breath of pink, and aubergine by night. The observatory and the society workspace use warm paper, deep green and copper; the society workspace also has a night palette.
