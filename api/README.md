# api: The Interface to the Low Layers

*Status: draft (2026-10-23).* An edge of the architecture. The service and the Python package use the standard library and numpy; the compute bridge needs Node 18 or later; the clients need nothing beyond their language.

The low layers of the infrastructure (the algorithms of the domains, the data library's products, the observations of our own sensors, the plug-ins of the servers) are reachable here from any program, in Python, C and C++ or JavaScript, on this computer or across a network, as they change. The API is the stable interface; what stands behind it may change.

## 1. Purpose

The applications reach the low layers through their own pages and servers. A study in a notebook, a program in C, a microcontroller in a garden or another person's web page cannot. This edge gives them one interface:

- **reads** of the library's products: fields sampled at places and instants, series, grids and files; events, tracks, regions, verification; observations;
- **writes** of readings by sensors, and their **stream** to every listener as they arrive;
- **calls** of the domains' pure functions, and **runs** of the servers' plug-ins.

*Rationale.* The repository's rule is to own the interfaces and borrow the implementations ([architecture §1.5](../docs/architecture.md)). The paths and shapes of `/api/v1` are ours and are kept; behind them the domains are provisional JavaScript today and will be C++ ([ADR 0003](../development/decisions/0003-cpp-computational-core.md)), and the reader of products may become another. A client written against the API does not notice the change.

## 2. Concepts

### 2.1 Resources

Every resource is a product of the data library ([data/README.md §4](../data/README.md)), named as the index of products names it, or a source of the sensors' store.

| Resource | What it is | Read as |
|---|---|---|
| **Fields** | Variables on a regular longitude–latitude grid over time: forecasts, analyses, relief, climate normals, and the products plug-ins have made | a description; values at places and an instant; a series at a place; a grid or a box of it, as JSON or float32; a file (GeoTIFF, netCDF, CSV, JSON) |
| **Observations** | Readings at places: aerodromes (METAR), buoys (NDBC), and our own sensors | a set's rows, or a source's readings, within a span, a box and a limit; GeoJSON; a stream |
| **Events** | Things at a place and an instant: earthquakes, mechanisms, disasters | the set, filtered; GeoJSON |
| **Tracks** | Moving things as positions over time: tropical cyclones | the set; GeoJSON |
| **Regions** | Countries and provinces rasterised on a grid | the set; the region at each place |
| **Verification** | Scores of the forecasts against analyses and observations | the set |

A field is sampled exactly as the Earth Atlas's page samples it ([fields.js](../applications/earth-atlas/src/data/fields.js) over physis's [grid.js](../foundations/physis/js/grid.js)): bilinear between the four grid points around a place, the weights of those with a value renormalised when they carry at least half of the total; linear between the two stored times around an instant, clamped to the product's span; the nearest time for a variable whose cell method is a mean, sum, maximum or minimum over time; the instant's month for a climatology; directions through their unit vectors. The accuracy is that of the product: half a quantum (the `quantum` of each variable, the step of its stored codes), plus the error of linear interpolation.

*Remark.* Positions are longitude and latitude in degrees on WGS 84, as the products write them; times are UTC, given as ISO 8601 (an instant without an offset is UTC), as `now`, or as `now+6h`; values are in the units the product states, SI unless it says otherwise. Degrees are the boundary's convention; the domains work in radians inside.

### 2.2 The Compute Bridge to the Domains

`POST /api/v1/compute/{unit}/{function}` calls an exported function of a domain or foundation (`domains/<d>/js/index.js`, `foundations/<f>/js/index.js`) with JSON arguments, and answers its result as JSON. The calls run in a pool of two persistent Node workers ([service/compute.mjs](service/compute.mjs)), so that Python and C reach the algorithms while they are JavaScript. Only the exported functions of those public interfaces are callable, by name; classes and constants are listed but not called; nothing is evaluated. A call has a time limit (10 s by default), after which its worker is killed and replaced.

`GET /api/v1/compute` lists every unit with its functions, each with its parameters as written and the comment above it in the source, so that the listing documents itself.

*Rationale.* The domains are pure: no network, no page, no storage, which [check-dependencies.mjs](../development/tools/check-dependencies.mjs) verifies. A call therefore reads and changes nothing beyond its arguments, which is what makes it safe to open to every caller. When a domain's C++ exists, the same path may be answered by it.

*Caveat.* JSON has no NaN: NaN and infinities come back as `null`. A function that needs a typed array takes `{"$typed": "Float64Array", "values": [...]}`. Functions whose arguments are large in-memory objects (a parsed ephemeris) are listed, but are of little use through the bridge.

### 2.3 Plug-ins and Jobs

The servers' plug-ins ([ADR 0029](../development/decisions/0029-plugins-in-python-and-cpp.md)), Python and C++ files under each application's `plugins/`, run through the API as through the Earth Atlas's page: describe one (its parameters, its needs and the sources in the library that serve each), run it, and follow its job. A field it makes is written as a product under `data/cache/plugins/<id>/` and is then a field of the API like any other.

The hosting of plug-ins belongs to no application: it is [python/science/hosting.py](python/science/hosting.py), with the classes in [plugins.py](python/science/plugins.py) and the products in [fields.py](python/science/fields.py), moved here from the Earth Atlas's `py/`. The atlas binds it to its own `plugins/` ([applications/earth-atlas/py/host.py](../applications/earth-atlas/py/host.py)). A plug-in's context reads the library: `context.fields()`, `field(name)`, `list(kind)`, `events(name)` and `observations(name)`.

*Rationale.* A run computes; it writes only its own products. The API therefore opens runs to every caller, and bounds them instead: one at a time (a second answers 409), in a process of its own, stopped at a time limit (600 s by default). Only files under an application's `plugins/` are run, as ADR 0029 requires.

### 2.4 Real Time: Server-Sent Events

`GET /api/v1/stream` and `GET /api/v1/observations/{source}/stream` answer `text/event-stream`: each reading posted is sent to every listener as it arrives (within milliseconds on one computer), as an event `readings` with an `id` and the data `{source, readings}`; a comment line every 15 s keeps the connection alive and tells the client it is. A client that reconnects with `Last-Event-ID` receives the events it missed, of the last thousand.

*Rationale.* Server-Sent Events are plain HTTP, one way, and reconnect by design: a browser's `EventSource` does it alone, and the clients here do it in a few lines. Readings flow one way, from the store to the listeners; WebSockets would add a protocol and a handshake for a direction that is not used.

### 2.5 The Write Policy and Tokens

Reads are open to every origin (CORS `*`). The writes are the posts of readings, `POST /observations/{source}`:

| The service is | Writes are |
|---|---|
| on this computer (127.0.0.1), without a token | open to this computer's programs and pages; refused to a page of another origin (a browser's request carries its `Origin`), so that no web page can write to a service on this computer |
| started with a token (`--token`, or `$SCIENCE_API_TOKEN`) | accepted only with `Authorization: Bearer <token>` |
| on another address without a token | refused: secure by default |
| started with `--read-only` | refused |

Computing is not writing: calls into the domains, samples asked by POST (for many places) and plug-in runs are open to every caller, each bounded in time. `GET /api/v1/` states the policy, and whether the request as made could write.

### 2.6 One Implementation, Two Doors

The service answers through `science.Local` ([python/science/local.py](python/science/local.py)), the reader of the cache. The Python client offers the same object, so that a program on the computer holding the cache reads it without a server:

```python
import science
here = science.Local()                                   # the repository's data/cache; SCIENCE_CACHE moves it
here.field("gfs-forecast").sample("tmp2m", 139.69, 35.69, "now+1d")
```

The two cannot drift apart, and the checks hold them to each other exactly.

### 2.23 Substructures and Influence, Searched by Any Algorithm

`science::substructure` ([`cpp/science/substructure.hpp`](cpp/science/substructure.hpp), [ADR 0212](../development/decisions/0212-substructures-and-influence.md)) composes kinesis's `substructure` with heuresis. The question is which coarse description of one system at t tells about which of another at t + ℓ. A request holds a setting (the source's, target's and possibly a condition's records, the discovery part, the bounds of the space) and names one of six algorithms: exhaustive, random, genetic, NSGA-II, MAP-Elites or annealing.

- **One form of result.** Every algorithm drives the space's operators and the assessment. The result is the same kind of thing whichever ran: the distinct hypotheses assessed, the best by held-out gain, the front of gain against complexity, and the progress.
- **The budget is in distinct assessments.** An assessment is deterministic in its hypothesis and is kept, so a revisit is free; calls are capped.
- **Gains are of the discovery part.** They are biased upward by the choosing. `confirm`, or a search's `confirm`, reads the rest of the record once, with refitted circular or seasonal shifts, Holm's adjustment and verdicts of influence, not detected or undecidable.
- **Operations:** `substructure.algorithms`, `.assess`, `.search`, `.agglomerate`, `.confirm`.

`science.substructure` ([`python/science/substructure.py`](python/science/substructure.py)) asks the engine from scripts and builds settings, structures and hypotheses. Its `compare` gives the same budget to several algorithms and seeds. `api/tests/check_substructure.py` holds it (26 checks).

### 2.22 Critical Transitions for Any Work

`science::transitions` ([`cpp/science/transitions.hpp`](cpp/science/transitions.hpp), [ADR 0135](../development/decisions/0135-detectors-of-critical-transitions.md)) composes kinesis's detectors of critical transitions with the climate domain's models for any work's engine. A request holds a space, a record and options; nothing is read from a file.

- **A space** is units × parts in a chart: identity; `composition` (isometric log-ratios, with each unit's log total when `with_total`); `histogram` (quantiles at declared probabilities); or `covariance` (the whitened matrix logarithm). It may carry a neighbourhood (`edges`) and a hierarchy (`levels`, parents by index or name).
- **A record** is `{times, states}`, the Dynamics Lab's `{names, t, x}`, or `{series, step}`.
- **`assess`** gives every indicator the space admits. Each says what it estimates, sees, is blind to and assumes, and its null. It reports the change from the first window to the last, with its significance, its false-alarm and detection rates against the declared alternative, its ROC area, robustness and grid. Each verdict is signal, no signal or undecidable, with reasons. The assessment adds:
  - the dominant eigenvalue's path;
  - where the leading mode shows;
  - wells;
  - the likelihood test;
  - on a hierarchy, the totals and the contrasts within at every level;
  - what none of its detectors can see.
- **Further operations:** `likelihood` (a drifting rate against a constant one, with a tipping time only when bounded) and `wells`.
- **Records with known answers:** `model` gives the fold, transcritical, pitchfork and Hopf normal forms driven slowly, a period-doubling, a stationary process, rate-induced tipping, a double well, reddening noise and a network. `climate` gives the overturning or the energy balance driven from one forcing to another, with its folds and its true restoring rate.

It is answered by the Dynamics Lab's engine, through `science::dynamics` as `transitions.<op>`, and on a run of a declared system as `transitions`. `science.transitions` asks it from scripts. Its helpers `space`, `record` and `levels` write what a request needs; `assess` and `verdicts` read the answers. Its checks (`check_transitions.py`, 23) assess test models and the climate models through the engine and hold what it refuses.

### 2.21 Population Dynamics for Any Work

`science::population` ([`cpp/science/population.hpp`](cpp/science/population.hpp), [ADR 0124](../development/decisions/0124-population-dynamics.md)) composes kinesis's balance laws for any work's engine. A request holds a whole field (`noetarium.population-field/1`, as `data/products/population_history.py` writes it): a grid with its land mask, its years, which of them are projections, and people per cell. Nothing is read from a file. The covariates are `centre` (minus the distance from the grid's middle) and `settled` (the log of the first year's density), and a request may add its own.

- `growth`: the whole place as one cell, by exponential, logistic and Gompertz's growth. Each is fitted on the years before those kept aside, judged on them, fitted again on every year, and run on year by year; a law that runs away is drawn up to where it does.
- `learn`: the laws of the field, each fitted on the years before those kept aside (the integral form, then shooting) and judged on them. Each comes with its skill and its pattern's skill against carrying the last field forward, its coefficients with their standard errors, what they say in known quantities (a growth rate, a ceiling, a diffusivity, a speed toward the centre, Fisher's front), what was set aside, and its currents. Beside the laws come a rate per cell and the record's modes; `law` declares a law of one's own.
- `modes`: the record's dynamic modes, their rates and their maps.
- `simulate`: a law, given or learned on every year, run on with sources and scaled terms; its fields, totals and currents, against the field's own projections.

`science.population` ([`python/science/population.py`](python/science/population.py)) asks the engine from scripts, reads the data library's fields, and lays a field beside its cells' places as rows.

`science::needs` ([`cpp/science/needs.hpp`](cpp/science/needs.hpp), [ADR 0125](../development/decisions/0125-the-evolutionary-exploration-and-validation-of-needs.md)) composes the needs domain for any work's engine. A request holds a whole dataset (`noetarium.needs-data/1`, as `data/products/needs_tables.py` writes it): columns, the attributes groups are stated in, the indicators, the clusters, places and suppliers, a causal graph and rules. To go on with a search it also holds the search's state (`noetarium.needs-search/1`), whose journal is verified and refused when altered. Its operations are `describe`, `read`, `test`, `map`, `generate`, `evolve`, `interpret` and `options`. Since [ADR 0126](../development/decisions/0126-needs-read-under-their-terms-and-a-model-in-every-part.md) a dataset may declare points of interpretation, an order of sources, alternative causal graphs and rivals; `interpret` reads statements under every reading of their open terms (tekmerion's construal), with causal support under each graph and each rival's verdict and source; the evidence of `test` and of the archive carries the same; `evolve` takes proposals with their parents and answers `requests`, what to ask of a model next.

`science.needs` ([`python/science/needs.py`](python/science/needs.py)) asks the engine from scripts and asks a language model for proposals (`propose`). The model is shown the language, the vocabulary and the population's best statements scored on the discovery part only; what it writes is read by the engine or refused, never repaired, and enters as a proposal of grade C. `rounds` alternates generations and proposals. Since ADR 0126: `fulfil` answers the engine's requests in four roles (seed, mutate, cross, reflect) in one call; `interpret` asks a model for a statement's words, other readings of its terms and rivals; `structure` for causal graphs and rivals; each checked against the data's vocabulary and refused with the reason, never repaired; `with_proposals` adds them to a dataset as grade C; `provenance` writes the lineage as W3C PROV-JSON.

### 2.20 Evidence in Space and Time for Any Work

`science::spacetime_evidence` ([`cpp/science/spacetime_evidence.hpp`](cpp/science/spacetime_evidence.hpp), [ADR 0123](../development/decisions/0123-evidence-in-space-and-time.md)) composes archeion, tekmerion and tyche, with geodesy's distances, for any work's engine. A request holds the whole archive (`noetarium.evidence/1`): sources with their channels; holdings with their digests and chains of custody; items, each a report at a place (degrees on WGS 84, good to a radius) and a time (an interval in one unit), with its source, the origin it repeats and the file it rests on; claims, each that something holds within a radius of a place during an interval, with its prior and what its items report (an event of their own each, or one event); a rule of standing; a decision. Nothing is read from a file.

- `keep`: each holding's custody and fixity followed by archeion, and each item sound or not, with the reason.
- `weigh`: each claim with the items that bear on it, each counted as far as it may be about the claim's place and time; items of one origin counted once, with what counting them apart would have given; the posterior and its standing.
- `decide`: each claim's act on its posterior, and the looks worth buying within the budget, no other set gaining more.
- `timeline`: statements of time as a simple temporal network, conflicts named by their sources.
- `rates`: a kind of report's channel counted against a reference, with Wilson's and the exact intervals.
- `all`: keep, weigh, and then decide and timeline where the archive states them.

`science.spacetime_evidence` ([`python/science/spacetime_evidence.py`](python/science/spacetime_evidence.py)) asks the engine from scripts. It reads written times (a year, a month, a date, an instant) as seconds, rows of a table as items, claims or sources, and observes each holding's digest from its file before asking, so that a file changed on disk is found.

### 2.19 Law for Any Work, and Language Models at the Edge

`science::law` ([`cpp/science/law.hpp`](cpp/science/law.hpp), [ADR 0121](../development/decisions/0121-the-law-studio.md)) composes the law domain with apodeixis, tekmerion and archeion for any work's engine. A request holds everything it concerns: a scheme (`noetarium.scheme/1`, a body of law stated clause by clause) and a matter (`noetarium.matter/1`: its forum and date, its issues, its facts with their standings, its candidates of evidence with the documents they cite, its exhibits with their custody, the parties' interpretive arguments). Three operations:

- `scheme`: every fault of a scheme, each named where it is. Where the texts of judgments are given, a holding's passage is looked for in its judgment.
- `evaluate`: the matter read through the scheme.
  - *Evidence.* The chart of evidence is made of the accepted candidates and the exhibits; an exhibit archeion does not find authentic is undercut by that finding. Each fact gets its standing in the chart, held to the matter's standard of proof; an alleged fact whose evidence meets it enters the case as proved.
  - *Authority.* Each holding is weighed for the forum: binding, persuasive or left out, with the reason.
  - *Answers.* Each issue is clear, arguable or untenable over the admissible readings, with its label, an argument for it, the rules it rests on with their provisions, and its plan of proof.
  - Only the open terms the issues turn on enter the case, so a scheme may hold more terms than the space of interpretations allows.
- `recognise`: candidates gathered by proposition, passages verified, standings by a declared rule.

A candidate has a status. One a model proposed and no person has reviewed is read at grade C whatever it cites and enters no chart.

`science::program` ([`cpp/science/program.hpp`](cpp/science/program.hpp)) is the program around a composition that the works' engines share: a request a line with `--serve`, or one request and an answer. It was the Archive Studio's and moved here at its second use.

`science.law` ([`python/science/law.py`](python/science/law.py)) asks the engine from scripts. `with_texts` fills a scheme's provisions with their words from the official texts the data library fetched (`data/products/legal_texts.py`), with the provisions each stands under; `judgments` gives the text each holding's passage is looked for in; `propose_readings` asks a model for readings of an evaluated matter's open terms, accepted as `science.interpret` accepts a proposal.

`science::policy` ([`cpp/science/policy.hpp`](cpp/science/policy.hpp), [ADR 0122](../development/decisions/0122-the-policy-studio.md)) composes the policy domain with peira, tekmerion, nomos and tyche for any work's engine. A request holds the whole question (`noetarium.policy/1`): the intervention and the outcome asked about, the theory of change in the domain's written form, the grading scheme and its rules, the bodies of evidence with their studies, the place, the options and the decision. Nothing is read from a file.

- `theory`: a theory read from its written form, or every line that does not read.
- `appraise`: the question worked through, each part answered or said why it cannot be, so that one part's fault does not stop the others. The bodies pooled and graded with every step, each study's interval and weight, the pool with each study left out and each stratum pooled; the theory with each body's evidence on its claim, the strongest path, its weakest link, the gaps on every path and Wright's rule; the argument for the place with each support factor by its state there, and the effect to expect, carried over or transported; the options appraised and compared; the decision, with the worth of a study over its size and robustness over bounds on a unit's worth.

`science.policy` ([`python/science/policy.py`](python/science/policy.py)) asks the engine from scripts. `studies_from_csv` reads a pasted table of studies and names the line that does not read. `draft_theory` asks a language model for the states and claims of a theory: its draft is written in the domain's form and read by the domain's reader, refused when it does not read, and carries no evidence.

`science::multilateral` ([`cpp/science/multilateral.hpp`](cpp/science/multilateral.hpp), [ADR 0132](../development/decisions/0132-diplomacy-and-multilateral-phronimos.md)) composes the diplomacy domain with nomos and tyche for any work's engine. A request holds what it needs; nothing is read from a file.

- `undertaking`: an undertaking (`noetarium.undertaking/1`) read on a date. Its faults; the pairs of each type of relation as present, absent or not observed; every participant's position; its diagnostics; its timeline.
- `partnership`: a partnership (`noetarium.partnership/1`) read on a date. Each commitment screened and its state; contributions by party, kind and unit; each party's values and benefit as a dual verdict; mutual benefit by a declared standard; the signs of failure. Alternatives, when given, compared as scales permit and summed by a declared rule where its scales allow.
- `rule`: a decision rule's a priori power and its properties. Any rule on at most 24 members is computed by enumeration, a weighted one on more by generating functions, with citizens' indirect power when the members' sizes are given.
- `ideal_points`: members on a line from their votes, with intervals by a parametric bootstrap.
- `bargaining`, `division`, `coalitional`: the Nash, Kalai–Smorodinsky and egalitarian solutions; Adjusted Winner; the Shapley value, the least core and the nucleolus of a joint gain.
- the affairs of an undertaking ([`cpp/science/affairs.hpp`](cpp/science/affairs.hpp), [ADR 0134](../development/decisions/0134-the-affairs-of-an-undertaking.md)), answered through the same dispatcher:
  - `outcome`: a question under a rule as its instrument states it (`noetarium.rule/1`), read under every reading of its open terms, the members not recorded kept apart, with the tally, the decisive members and a recorded outcome the rule does not carry;
  - `rule_game`: the a priori power of a declared rule's game;
  - `negotiation`: the zone of every draft, linkage, win-sets and value claimed;
  - `events`: support with each origin counted once, coincident records, a pair's series, signs;
  - `mandates`: lifecycles, lineage, reviews, overlaps, loads, signs, read against an undertaking when one is given;
  - `reviews`: each recommendation's state, repeats, measures, signs;
  - `institutions`: the lattice of memberships and its regularities, regime complexes, design, reciprocity over windows.

`science.multilateral` ([`python/science/multilateral.py`](python/science/multilateral.py)) asks the engine from scripts. `RULES` holds the Charter's rules for the Security Council (Article 27(3)) and the General Assembly (Article 18(2)), each with its reading. `DECLARED` holds rules as their instruments state them, with their open terms and readings: Article 27(3) with the Court's reading of "concurring votes", Article 18(2) with rule 86, the WTO's consensus with its fallback; `declared(name, members)` gives one with a body's own members. `votes_matrix` turns the data library's record of votes into a request.

`science::allocation` ([`cpp/science/allocation.hpp`](cpp/science/allocation.hpp), [ADR 0136](../development/decisions/0136-allocation-under-scarcity.md)) composes the allocation domain with nomos's rules and welfare orders, archeion's journal and the economics domain's circulation, for any work's engine. A request holds what it needs; nothing is read from a file.

- `run`: a round (declared stages applied in turn to what remains) with what each entity receives by stage, its reasons, who was excluded and why, who was reached first, and the digests of the round and its result.
- `judge`: the round against its alternatives (every rationing rule, every order of its stages) under declared principles at once: the options with their values, the undominated, the best under each principle, the dominance pairs, the pivots, the flips, what is at stake.
- `procedure`: acts replayed into a sealed journal (declare, consult, interest, oversee, allocate, appeal, review, commit, draw), each appeal heard for everyone, and the rules of procedural justice decided.
- `claims`, `budget`, `reserves`: a sum among claims by each rule; a participatory budget under utilitarian greedy, equal shares and Phragmén (and the selection recorded), by voters' groups, with EJR where it can be enumerated; a reserve system under a precedence with its axioms and every order.
- `incidence`: capitalisation, propagation and LM3, the return to generators on a network, floor and ceiling, targeting, each part answered or refused apart.

`science::evolve` ([`cpp/science/evolve.hpp`](cpp/science/evolve.hpp), [ADR 0138](../development/decisions/0138-evolutionary-allocation-at-the-edges.md)) composes the allocation domain's `evolution` with kategoria's resource types and heuresis's spaces, orders of grants and assessment, answered through the same engine: `evolve.verify` (a resource type's laws, each with its method and scope), `evolve.compose` (the genotype's parts), `evolve.search` (the kept allocations with their lawfulness, metrics and standing, their comparison under principles, whether order mattered, the sealed record) and `evolve.strengths` (Bradley–Terry from pairwise judgements). A problem, its resource types and its evaluators are declared as JSON; nothing in it names a place. Since [ADR 0141](../development/decisions/0141-evolutionary-allocation-on-real-problems-and-records.md) an evaluator may be of another kind than a closed form, from the allocation domain's `evaluators`: an economy of places whose every payment is posted (`economy`: its places, habits, trade and spacing), a declared law of holdings with a mean field (`density`), or a pooled linear law learned from a record with refits on its steps drawn again (`laws`, of standing estimated, an allocation beyond the record's support refused by it); and three operations join: `evolve.learn` (the law alone, with its error against persistence and the support), `evolve.calibrate` (an economy of places' habits calibrated to accounts and a velocity of households' money, what the records leave unidentified said, a velocity beyond reach refused with the range) and `evolve.budget` (a participatory budget searched as orders of its projects decoded by the budget, the rules' orders proposed and read on the same two measures, the front kept). Since [ADR 0142](../development/decisions/0142-the-stand-in-inside-the-search.md) an economy may declare `screen`, standing behind a stand-in that screens as the search goes, and the answer's `screened` says what it ran, screened out and covered.

`science::scorecards` ([`cpp/science/scorecards.hpp`](cpp/science/scorecards.hpp)), `science::learning` ([`cpp/science/learning.hpp`](cpp/science/learning.hpp)), `science::fiscal` ([`cpp/science/fiscal.hpp`](cpp/science/fiscal.hpp)) and `science::capture` ([`cpp/science/capture.hpp`](cpp/science/capture.hpp)) ([ADR 0144](../development/decisions/0144-knowledge-programmes-and-scorecards.md), [ADR 0145](../development/decisions/0145-the-finances-of-local-governments.md), [ADR 0146](../development/decisions/0146-land-value-capture-and-readjustment.md)) compose kybernesis's scorecards (`scorecard.score`, `scorecard.compare`, `scorecard.agreement`), the policy domain's knowledge programmes (`learning.assess`, a scorecard's weaknesses joining a participant's needs, ISO dates read by archeion's calendar) and the economics domain's local government finance (`fiscal.assess`, `fiscal.debt`, `fiscal.effort`) and land value capture (`capture.compare`, the instruments with what each recovers and takes and the parcels charged twice over; `capture.readjust`, a land readjustment with its replotting), answered by the Urban Studio's plug-in *Programmes and public finance*. `science.programmes` and `science.fiscal` declare and ask them; `science.fiscal.local_government` reads the data library's Eurostat local government sector, and `science.fiscal.capture_compare` and `readjust` ask for capture. Since [ADR 0152](../development/decisions/0152-a-projects-financing-plan.md), `fiscal.plan`: a project's financing plan on the years ahead, with the receipts and without them, and the largest scale affordable each way.

`science.allocation` ([`python/science/allocation.py`](python/science/allocation.py)) asks the engine from scripts, with `entity`, `stage`, `round_` and `principle` to declare, and for evolution `resource_type`, `simple_type`, `items_type`, `resource` (with partial claims), `attribute`, `term`, `evaluator` and `problem`, then `verify_type`, `compose`, `evolve` and `strengths`; for economic evaluators (ADR 0141) `place`, `habits`, `economy`, `density` and `laws`, with `learn`, `habits_record` (the data library's record of accounts and money), `calibrate` and `budget_orders`; `judge_pairs` asks a model to compare kept allocations in pairs, each pair shown both ways and a share asked again to audit its consistency, of grade C. A language model may take three roles: `propose_stages` (stages for a situation, no numbers, refused where they read what the entities lack), `articulate_appeal` (an objection restated as an appeal the person may file) and `draft_reasons` (a statement refused if it states a number the result does not hold); each answer is a proposal of grade C.

`science.models` ([`python/science/models.py`](python/science/models.py)) holds the providers of language models, shared by `science.interpret`, `science.recognise` and `science.law`. A provider is a class with `answer(system, prompt, schema, cached=None)`: `Anthropic` (Claude through Anthropic's SDK, Opus 5.5 by default, adaptive thinking, structured output, the answer streamed, the server-side fallback on a declined request) and `Stub` (answers given in advance). A key is given to the provider, or kept for the person at this computer in `models.json` in their settings folder (`%APPDATA%\noetarium`, or `~/.config/noetarium`); `key_state` says whether one is kept and how it ends, never the key.

`science.recognise` ([`python/science/recognise.py`](python/science/recognise.py)) has a model read a document against declared facts. The model must copy each passage; `propose` looks each up in the document (up to runs of whitespace, as tekmerion's `verify_passage` reads it) and returns the candidates found, each with its byte offset and status `proposed`, and those refused with the reason. A long document is read in overlapping windows, each marked for the provider's cache. Nothing is repaired.

### 2.18 Archives and Inquiry for Any Work

`science::archive` ([`cpp/science/archive.hpp`](cpp/science/archive.hpp), [ADR 0120](../development/decisions/0120-the-archive-studio-continued.md)) composes archeion for any work's engine. It reads only the files whose paths a request names. Eleven operations:
- `arrange` gives an arrangement's faults (respect des fonds, original order, levels, dates within dates, codes), each unit's reference code and fonds, and what it is described as where it states nothing;
- `custody` follows chains of custody handover by handover, with authenticity where a digest observed now is given;
- `access` decides requests by the most specific rule;
- `journal` verifies a sealed journal entry by entry;
- `package` makes a BagIt bag's tag files, its payload read and digested;
- `validate` checks a bag;
- `codebook` checks a DDI-Codebook in archeion's form;
- `conform` holds a table to its codebook cell by cell, with frequencies;
- `versions` compares two releases;
- `harmonise` assesses a harmonisation;
- `common` gives the finest common target of two variables.

`science.archive` ([`python/science/archive.py`](python/science/archive.py)) asks it from scripts. It also writes a journal by archeion's own rule (`sealed`), so that a server can keep one and the engine verify it, and gives a file's path as the engine reads it (`path`).

`science::inquiry` ([`cpp/science/inquiry.hpp`](cpp/science/inquiry.hpp), ADR 0120) composes the analyses an archive of the social sciences and the humanities is studied with. Fourteen operations:
- zetesis's `calibrate`, `qca` (the truth table and every minimal model of the three solutions, with necessity), `coding` (agreement of coders, codes by case, co-occurrence, saturation), `concepts` (the concept lattice and the stem base), `mill`, `tests` and `weigh`;
- nomos's `reliability`, `irt` and `agreement`;
- tyche's `factors`, `classes` and `mixed`;
- peira's `anonymity`.

`science.inquiry` ([`python/science/inquiry.py`](python/science/inquiry.py)) asks it. The Archive Studio builds both engines (`data/cache/engines/archive-studio/{archive,inquiry}/engine`); `NOETARIUM_ARCHIVE_ENGINE` and `NOETARIUM_INQUIRY_ENGINE` name others.

### 2.17 Linked Data for Any Work

`science::linked` ([`cpp/science/linked.hpp`](cpp/science/linked.hpp), [ADR 0118](../development/decisions/0118-symploke-linked-data.md), [ADR 0119](../development/decisions/0119-the-archive-studio.md)) composes symploke for any work's engine. A request holds the documents it concerns as text, in Turtle, TriG, N-Triples, N-Quads or JSON-LD ([ADR 0120](../development/decisions/0120-the-archive-studio-continued.md)); nothing is read from a file or kept between requests. A JSON-LD document's remote contexts come in the request (`contexts`), never fetched; one not given is refused, naming it (`missing`). Nine operations:
- `parse` gives a document's statements, prefixes and base, or the line and column where it departs from its grammar;
- `write` writes statements back in any of the four forms;
- `summary` gives the statements, graphs, classes with their instances, predicates with their counts, and subjects;
- `describe` gives what is said of a node and to it;
- `query` answers SPARQL's core;
- `validate` checks SHACL Core shapes, with every failure and the report as RDF;
- `entail` derives by RDFS, or by RDFS with part of OWL 2 RL, each conclusion with its rule and premises, and inconsistencies;
- `compare` decides isomorphism up to blank nodes, as a verdict;
- `edit` applies a change to a document, writes it back, and returns the change that undoes it.

symploke's refusals come back as errors with their reason. `science.linked` ([`python/science/linked.py`](python/science/linked.py)) asks it from scripts, with helpers for documents and terms (the Archive Studio builds `data/cache/engines/archive-studio/linked/engine`; `NOETARIUM_LINKED_ENGINE` names another).

### 2.16 Derivability under Interpretation

`science::interpretation` ([`cpp/science/interpretation.hpp`](cpp/science/interpretation.hpp), [ADR 0112](../development/decisions/0112-apodeixis-and-tekmerion.md), [ADR 0114](../development/decisions/0114-evidence-based-policy-and-interpretation-by-models.md)) composes apodeixis's `interpretation` and tekmerion's interpreters. `points` reads a case in apodeixis's written form: its open points, their readings and its queries, or every line that could not be read. `weigh` gives apodeixis's answer for a query: clear, arguable or untenable over the admissible interpretations, D(φ)'s label, the readings the arguments fix and set aside, and a witness. It weighs each interpreter's reading over the admissible interpretations, and gives the panel's bounds with who gives each. An interpreter is stated by its method: `law`, `credal`, `precedents` (counted from the question's history), `decision`, `ambiguity`, `proposal` or `sequence` (a POMDP over the cases, its responses stated by the readings they follow). An interpreter stated wrongly is reported with its reason while the rest weighs. Its program is the API's own, [`cpp/engines/interpretation/main.cpp`](cpp/engines/interpretation/main.cpp), built into `data/cache/engines/api/interpretation/` (`NOETARIUM_INTERPRETATION_ENGINE` names another).

`science.interpret` ([`python/science/interpret.py`](python/science/interpret.py)) is the edge where a language model reads the case. `propose` gives the model the case, its points and what the question states of it, and asks for a reading of each point (or none) with a rationale. The answer is constrained by a JSON schema of the declared readings. It is checked again point by point, and accepted as a proposal of grade C by the model that answered, or refused with every fault, never repaired. `Anthropic` asks Claude (Opus 5.5 by default, adaptive thinking, structured output, and the API's server-side fallback on a declined request). `Stub` answers as told. The key is given or found by the SDK in the environment, and nothing writes it anywhere. A proposal weighs nothing in the panel; its readings are fixed only by arguments.

### 2.15 Categories for Any Work

`science::categories` ([`cpp/science/categories.hpp`](cpp/science/categories.hpp), [ADR 0100](../development/decisions/0100-kategoria-and-the-category-studio.md)) composes kategoria's script language for any work's engine. A request holds a whole script (`{"op": "run", "script": …}`); the answer is its outcomes, one for each statement in order: its line and text, what it is, a status (`holds`, `fails`, `undecided`, or `error` for a statement that could not be carried out), the claim, the reason, the evidence piece by piece, and a view of what there is to draw (a category, a functor, a cone, a set-valued functor, a derivation, string diagrams, a table). `grammar` gives the grammar of a statement in BNF. Nothing is read from a file, and nothing is kept between requests. The language is described in kategoria's `script/README.md`.

`science::dynamics` ([`cpp/science/dynamics.hpp`](cpp/science/dynamics.hpp), [ADR 0103](../development/decisions/0103-kinesis-and-the-dynamics-lab.md)) composes kinesis for any work's engine. A request holds a whole script of the language of dynamical systems and names an operation; nothing is read from a file or kept between requests. Twenty-two operations, and since ADR 0135 `transitions` and `transitions.<op>` (§2.22): `grammar` and `catalogue` (the language's grammar in BNF; kinesis's models, each with its declaration); `read` (what a script declares, each system with its form and its terms in LaTeX, or the line and column where the script goes wrong) and `derive`; `simulate` (a flow, a map, an action's paths, a stochastic path, a quantum state's observations, a composite merged or co-simulated); `lyapunov`, `averages` (the means of a system's observations along a run, with their errors, and the power law through them), `equilibria`, `diagram`, `basins`, `landscape`, `transfer`; `rules` (a rewriting system's words with their histories); `quantum` (a generator's stationary state, spectrum and gap); `braid` and `word` (the braid of trajectories with what the record certifies, and a word's reduction, entropy and polynomial); `warnings` (signs of slowing down in a series); and from a record, `fit`, `discover`, `match` (with the catalogue's models if asked), `operator` and `forecast`. A record is a table (`{names, t, x}`) or a run of a system of the script. What cannot be answered is refused with its reason.

`science::ecology` ([`cpp/science/ecology.hpp`](cpp/science/ecology.hpp), [ADR 0101](../development/decisions/0101-ecology-founded-the-urban-forest.md)) composes the ecology domain and peira's imperfect detection for any work's engine. A forest is stated as columns of its trees (names at three ranks, diameters, ages, stated lives, areas), with a declared scheme of allometry and limits of composition; a population by its vital rates; a landscape by its patches or its grid of resistances. Ten operations: `forest`, `future`, `stages`, `population`, `distinctness`, `diversity`, `patches`, `circuits`, `canopy`, `occupancy`. Nothing is read from a file. `science.ecology` ([`python/science/ecology.py`](python/science/ecology.py)) asks it from scripts (the Urban Studio's ecology plug-in builds `data/cache/engines/urban-studio/ecology/engine`; `NOETARIUM_ECOLOGY_ENGINE` names another).

`science::society` ([`cpp/science/society.hpp`](cpp/science/society.hpp), [ADR 0104](../development/decisions/0104-sociology-founded-time-and-relations.md), [ADR 0105](../development/decisions/0105-social-provision.md)) composes the sociology and social-provision domains, with demography's `health` and economics' `labour`, for any work's engine. A population, a day or a network is stated in the request by whoever holds the data. Nine operations: `sullivan` (health expectancy from a life table and a prevalence by bands, the assumption below the first band declared), `life_course`, `care` (need now and later, and its change split among size, age structure and prevalence), `labour` (a market's steady states and the change split among its flows), `unpaid`, `time_poverty`, `day` (groups' days as compositions, compared, with who carries each part), `reallocation` (the isotemporal substitution table) and `relations` (the whole, belonging with a QAP test, each person's ties, closure). `science.society` ([`python/science/society.py`](python/science/society.py)) asks it from scripts (the Urban Studio's provision plug-in builds `data/cache/engines/urban-studio/provision/engine`; `NOETARIUM_SOCIETY_ENGINE` names another).

`science::materials` ([`cpp/science/materials.hpp`](cpp/science/materials.hpp), [ADR 0106](../development/decisions/0106-industrial-ecology-founded.md)) composes the industrial-ecology domain for any work's engine: `stock` (a dynamic stock model and the materials it holds, with bounds), `buildings` (the material stock of buildings by a declared scheme, and the flows that would renew it), `reconcile` (measured flows made to balance, with the χ² test), `transfer`, `lca` (the matrix method, elasticities, Monte Carlo, structural paths), `footprint` (environmentally extended input–output, by region or by category of final demand) and `accounts`. `science::water` ([`cpp/science/water.hpp`](cpp/science/water.hpp), [ADR 0107](../development/decisions/0107-civil-engineering-founded-water-networks.md)) composes civil engineering's water networks: `water_solve`, `water_simulate` and `water_criticality`, on an EPANET file's text. Both are answered by the Urban Studio's materials engine (`science.materials`, `science.water`).

`science::emissions` ([`cpp/science/emissions.hpp`](cpp/science/emissions.hpp), [ADR 0147](../development/decisions/0147-community-emissions-and-their-mitigation.md)) composes the industrial-ecology domain's `emissions`, answered by the same engine: `emissions.inventory` (BASIC, BASIC+ and the territorial total with their uncertainty by the IPCC's Approach 1, biogenic CO2 apart, every sector and scope, completeness with its gaps, key categories), `emissions.curve` (each measure alone, in the curve's order and by its Shapley value, the joint abatement and the overlap) and `emissions.pathway` (the years ahead with growth by sector and measures ramping in, the gap to a target, the cumulative against a budget). `science.emissions` declares entries, inventories and measures and asks them.

`science::waste` ([`cpp/science/waste.hpp`](cpp/science/waste.hpp), [ADR 0148](../development/decisions/0148-municipal-solid-waste-and-sdg-11-6-1.md)) composes the industrial-ecology domain's `waste`, answered by the same engine: `waste.account` (a household survey's generation with its interval, each facility's level of control, the account from generated to managed in controlled facilities with residues counted once, SDG 11.6.1 with its interval, the composition). `science.waste` declares households, facilities and sorted samples, and names WaCT's five levels of control, its criteria placeholders. Since [ADR 0153](../development/decisions/0153-what-waste-emits-carried-into-the-inventory.md), `waste.emissions`: what each treatment emits by the IPCC's methods (each disposal site year by year by first-order decay), and the inventory's waste entries by the GPC's codes with their totals.

`science::vulnerability` ([`cpp/science/vulnerability.hpp`](cpp/science/vulnerability.hpp), [ADR 0149](../development/decisions/0149-vulnerability-fragility-and-the-library-as-a-credal-set.md)) composes the disaster-risk domain's `vulnerability`, answered by the Urban Studio's risk engine: `vulnerability.fit` (each state's lognormal fragility from a survey's counts, with standard errors), `vulnerability.update` (a fragility held before updated on a grid, with its band and whether it sits at its grid's edge), `vulnerability.assess` (a library of damage curves and fragilities as models, on declared assets and events or on a file of assets and the data library's hazard maps: each model's losses, their range, the envelope beside it, a mean only under declared weights, losses gathered on cells) and `vulnerability.back_test`. `science.risk` makes the JRC's global depth–damage curves into a library (`jrc_library`) and names Freetown's valued buildings as a file of assets (`freetown_exposure`).

`science::wellbeing` ([`cpp/science/wellbeing.hpp`](cpp/science/wellbeing.hpp), [ADR 0150](../development/decisions/0150-household-well-being-losses.md)) composes risk management's `wellbeing`, answered by the same engine: `wellbeing.assess` (households' expected losses of assets and of well-being as national consumption, resilience, by group and household, each event's, and measures computed again whole and ranked by the asset losses and by the well-being losses they avoid).

`science::transit` ([`cpp/science/transit.hpp`](cpp/science/transit.hpp), [ADR 0151](../development/decisions/0151-public-transport-and-sdg-11-2-1.md)) composes urban science's `transit`: `transit.access` (every stop's service at a peak, SDG 11.2.1 under declared readings, each place's distances). `science::openspace` ([`cpp/science/openspace.hpp`](cpp/science/openspace.hpp), [ADR 0154](../development/decisions/0154-open-space-and-sdg-11-7-1.md)) composes urban science's `openspace`: `openspace.access` (each reading's share of people within reach, the counted spaces' union and its share of an analysis box, each place's distance). Both are answered by the Urban Studio's transit engine; `science.transit` asks them from scripts, with `SPACE_KINDS`, the declared table that reads Overture's land use and land cover as kinds of open space, and `open_land`.

`science::shelter` ([`cpp/science/shelter.hpp`](cpp/science/shelter.hpp), [ADR 0155](../development/decisions/0155-shelter-and-sdg-11-1-1.md)) composes urban science's `shelter`: `shelter.assess` (each reading's shares of people in slum or informal households, in inadequate housing and in either, with intervals and bounds over missing answers; each component, people deprived of one alone, people by number of deprivations, the share by district). It is answered by the Urban Studio's shelter engine; `science.shelter` asks it, with six declared readings.

`science::visitors` ([`cpp/science/visitors.hpp`](cpp/science/visitors.hpp), [ADR 0156](../development/decisions/0156-the-visitor-stock.md)) composes urban science's `visitors`: `visitors.stock` (each place's visitors present month by month and by origin under each reading of "visitor", intensity and seasonality with verdicts against declared bands, a region's nights carried to a place by a declared key, the registered mean stay). It is answered by the Urban Studio's visitors engine; `science.visitors` asks it.

`science::tourism` ([`cpp/science/tourism.hpp`](cpp/science/tourism.hpp), [ADR 0157](../development/decisions/0157-tourism-accounts-and-levies.md)) composes the economics domain's `tourism`: `tourism.accounts` (visitors' spending through a country's input–output table to direct and total value added, imported inputs, taxes and leakage, product by product) and `tourism.levy` (a levy's equilibrium under declared elasticities, its revenue, burdens, excess burden and value added lost, and the levy that raises most). It is answered by the Urban Studio's visitors engine; `science.visitors` asks it.

`science::recovery` ([`cpp/science/recovery.hpp`](cpp/science/recovery.hpp), [ADR 0158](../development/decisions/0158-recovery-and-inoperability.md)) composes the economics domain's `recovery`: `recovery.path` (lost capacity and lost demand run through a country's interdependencies over the recovery, each sector's output and value added lost with the interdependencies and alone, the unbounded loss in closed form, the paths of the sectors losing most). It is answered by the Urban Studio's visitors engine. Engines are now compiled with their include directories in a response file (`science.engines`), as the libraries' modules have outgrown a Windows command line.

`science::regional` ([`cpp/science/regional.hpp`](cpp/science/regional.hpp), [ADR 0159](../development/decisions/0159-a-regions-own-table.md)) composes the economics domain's `regional`: `regional.table` (a region's table from its country's by SLQ, CILQ, FLQ or AFLQ on its shares of national employment, with its purchases from the rest of the country and households' local shares, in the form `tourism.accounts` and `recovery.path` read, and both multipliers); since [ADR 0160](../development/decisions/0160-two-regions.md) `regional.two` (the region and the rest of its country as one table of 2n products, which `tourism.accounts` splits a purchase over and `recovery.path` reads as it is). It is answered by the Urban Studio's visitors engine; `science.visitors.region_table` asks it with the data library's regional employment.

`science::appraisal` ([`cpp/science/appraisal.hpp`](cpp/science/appraisal.hpp), [ADR 0108](../development/decisions/0108-appraisal-futures-and-the-agreement-of-coders.md)) composes nomos's `appraisal` and its agreement of coders: `mcda` (screening, ranking, weight stability, SMAA), `ahp`, `cba`, `delphi`, `morphology` and `agreement`. `science.appraisal` asks the Urban Studio's appraisal engine.

`science.engines` ([`python/science/engines.py`](python/science/engines.py), [ADR 0102](../development/decisions/0102-the-urban-studio.md)) builds and asks such engines for any work: an `Engine` names its source and is compiled with g++ (natively, or in WSL under the sessions' lock) into `data/cache/engines/<name>/`, current while none of the files it was built from changes; `ask` runs it once per request, a request in plain JSON (numpy's arrays and NaN made plain). The works written before it keep builders of their own.

`science.studio_host` ([`python/science/studio_host.py`](python/science/studio_host.py), ADR 0102) is the host of project-based works: Market Studio's server made general. A work configures it with its directory, name, title, port and engines, and gets projects as folders, sources read as tables by `science.workspace` ([`python/science/workspace.py`](python/science/workspace.py)), tools as board modules from its own groups, its plug-ins and the project's scripts, runs as processes, boards, its recipe, and an export that writes a placed table as a record in space and time for another work. A work may also give it routes of its own (`routes(handler, method, parts, query)`, asked before the host's own under the same rule for writes; [ADR 0119](../development/decisions/0119-the-archive-studio.md)). The Urban Studio and the Archive Studio stand on it.

Started with `--people` ([ADR 0120](../development/decisions/0120-the-archive-studio-continued.md)), it serves several people:
- each has a name, a role (a reader sees; a contributor also keeps; a keeper also arranges and invites) and a key, given once as a link, of which the server keeps only the digest;
- whoever started the server is the keeper at this computer's own address (`--keeper`);
- every change a work or the host makes is written in the project's journal, sealed to the entry before by archeion's rule, and told to the others' pages by `events`, a request that waits until something happens;
- each page says where its person is (`here`);
- a key reaches what a page fetches without its scripts by its address, for reading only;
- from elsewhere, a contributor may run the work's own tools, never a project's script.

`science.engines` runs at most three engines in WSL at once (`NOETARIUM_WSL_ENGINES`), asks again when WSL fails to start one (Wsl/Service/E_UNEXPECTED), and reads what WSL says in the system's code page, so that a page asking several things together does not leave WSL unable to answer. It keeps each engine's list of sources while none of them changes. A server may keep an engine's processes running with `Engine.keep(n)`: each is started with `--serve` and answers a request a line. One that dies or does not answer in time is replaced, and a rebuilt engine replaces them all. The Archive Studio keeps its three engines so.

### 2.14 A Record of a Market Read as a Foam

`science/market_record.hpp` ([`cpp/science/market_record.hpp`](cpp/science/market_record.hpp), [ADR 0099](../development/decisions/0099-the-market-foam.md)) stands beside `markets.hpp` (§2.12) in the namespace `science::markets`. A record is stated in the request as movements, column by column (an event, a time, a giver, a taker, a kind, a quantity), with opening positions and, for each kind, whether it is booked at a ledger. Seven operations compose the markets domain's `system`, `foam`, `valuation`, `money` and `procedure`: `generate` (a market from rules), `foam` (the record's complex, its order and balance, and its faces for a drawing), `reciprocity` (the reference valuation, residuals, advantages, loops through time), `circulation` (stock, movement and velocity by period), `injection` (new money at one site of an economy of given shares), `division` (an estate short of its claims by every rule) and `discrepancy` (what a record shows of the difference between two laws on histories). `science.markets.ask` reaches them from Python as it does the others.

### 2.13 Land Use and Transport for a Place

`science::luti` ([`cpp/science/luti.hpp`](cpp/science/luti.hpp), [ADR 0094](../development/decisions/0094-land-use-and-transport-interacting.md)) runs the years after a change for any place. Its `run` takes the place's roads (a speed and a capacity each), its zones (households and jobs at a point) and a scenario (roads closed or widened, capacities raised, jobs added). It contracts the roads to chains between junctions, joins the zones to them as urban science's `access` does, reveals the base year from what stands, and runs urban science's `luti` twice, as things stand and with the scenario. A year that repeats the one before is copied, so only the years a change moves are solved.

### 2.12 The Markets Domain for Any Work

`science::markets` ([`cpp/science/markets.hpp`](cpp/science/markets.hpp), [ADR 0093](../development/decisions/0093-market-studio.md)) composes the markets domain, the urban-science domain's `access` and peira's survival for any work's engine, after the place of the toolbox (§2.9) and of the design loop (§2.10). A market is stated in the request as plain data: cells of buyers (how many each stands for, what one brings), offers and their sellers, the pairs within reach with their costs, Huff's parameters, and the cost at which not buying pulls. Nine operations answer whole vectors in the caller's order: `costs` (seconds walked on a city model's ways or on ways given), `market`, `offer`, `enter`, `sites`, `size`, `structure`, `survival`, `status`. It names no place, census or column; the kernel is presumed, and the answer says so.

`science.markets` ([`python/science/markets.py`](python/science/markets.py)) is the same for scripts: `markets.market(...)` states a market, `markets.ask(op, ...)` asks the engine a work has built (Market Studio builds `data/cache/engines/market-studio/markets`; `NOETARIUM_MARKETS_ENGINE` names another), each request a process of its own. A script computes nothing of a market again.

### 2.11 Modules of a Board

Some plug-ins are given what stands on a board (the visualization layer's `board`, [ADR 0090](../development/decisions/0090-a-board-for-thought.md)): its tables, the quantities its notes define with their ranges, and its notes; they answer tables, notes and figures, which the board keeps beside the thought they serve. `science.board` ([`python/science/board.py`](python/science/board.py)) is the contract: `BoardAnalysis` with its declared parameters, `Board`, `Table` and `Quantity`, `table()`, `note()` and `figure()`, and where a module gets its data, `cache()`, `library()` and `file()`. A text parameter may say what it names by `role` (a table, a column or columns of it, a quantity, a file), so that an application builds its inputs from the declaration; `networks.param` gained the kind `text` for it. `board.Host` is `networks.Host`, on a board. Tabula binds it to the modules of its plug-ins, which are the guide ([`applications/tabula/plugins/`](../applications/tabula/plugins/)). The contract is written for Python only so far.

For a workspace ([ADR 0093](../development/decisions/0093-market-studio.md)) the contract says a little more, and a board leaves it aside: a table may carry `roles` (which of its columns is the latitude, the time, the amount), `places` (the outlines of its cells) and `show` (the view it suggests), and a module is given `board.view`, the slice its tables were cut to. A module written for a board is thereby a tool of Market Studio, and the other way round.

### 2.10 What Could Be Built

`science::design` ([`cpp/science/design.hpp`](cpp/science/design.hpp), [ADR 0089](../development/decisions/0089-what-could-be-built.md)) designs a block anywhere. Its `Designer` takes a point, the streets, ways and buildings about it, rules a caller declares and the Sun of a day; it finds the block and its lots, and searches designs of podiums, upper parts and a passage by heuresis's NSGA-III. Each design is measured by the architecture domain (floor, sun and shade on streets and on faces, the day's heat) and by urban science (configuration, the floor within a walk), and every massing on the front is checked against the rules. It stands here, like the toolbox, so that a work's engine and a study can both call it: the Urban Science Workbench's plug-in *Architecture* answers its page with it, and `research/experiments/2026-11-09-what-could-be-built` runs it on the data library's city model.

### 2.9 The Toolbox of Quantitative Economics

`science::toolbox` ([`cpp/science/toolbox.hpp`](cpp/science/toolbox.hpp), ADR 0056, here since [ADR 0080](../development/decisions/0080-quantitative-economics-in-the-urban-workbench.md)) answers a tool on the columns of a table, by the roles a page gave them, in blocks the page draws: figures, tables, lines, bars, scatters, matrices and notes. For places it answers values by row (`rows`), values by place id (`map`), and a tool's numbers for each part of a table (`each`, asked by `"each": [columns]`). Its methods are tyche's, nomos's and the economics domain's. The Economy Atlas's engine and the Urban Science Workbench's *Quantitative economics* both answer it.

### 2.8 Plug-ins over Data in Space and Time

Some plug-ins are given what happened where and when ([ADR 0079](../development/decisions/0079-data-in-space-and-time.md)). A **record** is events, tracks, cells, a grid or flows, in degrees on WGS 84 and milliseconds in UTC. A plug-in is given the records shown, its parameters and the context of the view, and answers records, tables, curves and notes.

The classes are `science.spacetime.SpaceTimeAnalysis` in Python and `science::spacetime::Analysis` in C++ ([`cpp/spacetime_plugin.hpp`](cpp/spacetime_plugin.hpp)); the same names hold in JavaScript ([`visualization/js/gis/spacetime.js`](../visualization/js/gis/spacetime.js)). `spacetime.Host` is `networks.Host`, on records, so that they run as processes behind the same file contract. The Urban Science Workbench binds it to its [studio's scripts](../applications/urban-science-workbench/plugins/studio/scripts/README.md), which are the guide.

### 2.7 Plug-ins over Networks of Places

Some applications draw flows between places rather than fields on a grid: the Economy Atlas draws the world's trade between economies ([ADR 0046](../development/decisions/0046-the-economy-atlas-data-and-plugins.md)). Their plug-ins are given a **network**, places (an id, a name, a latitude and longitude, a group) and flows between them (a value, optionally a kind), and answer **results** the application draws: `values` (a number for each place), `arcs` (flows between places), and the sketches, tables and notes of §2.3. The classes are [python/science/networks.py](python/science/networks.py) (`Network`, `NetworkAnalysis`, `values`, `arcs`, `param`) and [cpp/network_plugin.hpp](cpp/network_plugin.hpp) (`science::network::Analysis`, `SCIENCE_NETWORK_PLUGIN`); an application binds a `networks.Host` to its own `plugins/`, with the include directories its C++ plug-ins may use.

Both languages run as processes behind one file contract: the host writes `input.json` (the network and the parameters, defaulted and typed) into a directory of the run's own, runs the plug-in with `--run <dir>`, follows its progress lines and reads `output.json`. A script runs as `python -m science.networks run <script> <dir>`; a C++ plug-in is compiled as hosting.py compiles its own (natively, or with g++ in WSL), again when it or a header it includes changes.

```python
def create(api):
    class Balance(api.NetworkAnalysis):
        id, title = "balance", "Net inflow"
        def run(self, network, params, context):
            return [api.values("Net inflow", network.balance(), scale="diverging")]
    return Balance()
```

*Rationale.* A plug-in over a network is written by the person using the application, and runs whatever it contains; a process of its own bounds it in time (600 s by default, or as the host is told), lets it be cancelled, and keeps a failure from reaching the server. A network of a few hundred places and tens of thousands of flows passes as JSON in a fraction of a second, so the contract needs no binary files, unlike the fields of §2.3.

## 3. Quick Start

### 3.1 The Service

From the repository root, with the data library's products in the cache (the [Quick Start](../README.md#quick-start) fetches them):

```
python api/service/server.py                       # http://127.0.0.1:8800/api/v1/
python api/service/server.py --host 0.0.0.0 --token <a long random string>      # for other computers
```

An application's server may mount the same API (§6); the Earth Atlas's then answers it at http://127.0.0.1:8790/api/v1/.

### 3.2 Python

```
pip install -e api/python          # or nothing: the examples find the package in the repository
```

```python
import science
gfs = science.Client("http://127.0.0.1:8800").field("gfs-forecast")
print(gfs.sample("tmp2m", lon=139.69, lat=35.69, time="now+1d") - 273.15, "°C in Tokyo tomorrow")
```

`grid()` gives a numpy array when numpy is present, lists otherwise; `stream()` is a generator; `run_plugin()` waits for its job. Examples: [examples/python/](examples/python/).

| Example | Shows |
|---|---|
| [forecast_at_a_place.py](examples/python/forecast_at_a_place.py) | GFS's temperature and wind at a place over the coming days, the wind's direction by the meteorology domain, and tomorrow's temperature from every model |
| [sensor_post.py](examples/python/sensor_post.py), [sensor_stream.py](examples/python/sensor_stream.py) | A sensor that posts readings, and a second process that streams them as they arrive |
| [sun_and_wind.py](examples/python/sun_and_wind.py) | The Sun's place over a point now (astronomy), a distance (geodesy), wind directions (meteorology) |
| [export_geotiff.py](examples/python/export_geotiff.py) | A GeoTIFF of a field over Japan, and the same box at every time as netCDF |
| [run_plugin.py](examples/python/run_plugin.py) | The Earth Atlas's vorticity plug-in run through the API, and its result read as a field |

### 3.3 JavaScript

In Node 18 or later, or a browser, with nothing to install:

```js
import { Client } from './api/js/science.mjs';
const gfs = await new Client('http://127.0.0.1:8800').field('gfs-forecast');
console.log(await gfs.sample('tmp2m', 139.69, 35.69, { time: 'now+1d' }));
```

Grids come as `Float32Array`; `stream()` is an async iterator, through `EventSource` in a browser and a reader of fetch's body in Node. Examples: [forecast.mjs](examples/js/forecast.mjs), [stream.mjs](examples/js/stream.mjs), [compute.mjs](examples/js/compute.mjs).

### 3.4 curl

```
curl "http://127.0.0.1:8800/api/v1/fields/gfs-forecast/sample?var=tmp2m&lon=139.69&lat=35.69&time=now"
```

More in [examples/curl.md](examples/curl.md).

### 3.5 C and C++

A client in C++17, header-only ([cpp/science.hpp](cpp/science.hpp), with its JSON in [cpp/science/json.hpp](cpp/science/json.hpp) and its HTTP in [cpp/science/http.hpp](cpp/science/http.hpp)), and a C interface over it ([c/science.h](c/science.h), [c/science.cpp](c/science.cpp)), on the standard library and the system's sockets alone: so that a model, a research code or a sensor's program on a small Linux computer reads fields and observations, posts readings, follows the stream and calls the domains' functions. The C++ has the surface of the Python client in C++'s spelling; the C has the calls a program in C, or any language that calls C, most needs.

**Building.** The C++ needs no build: include the header.

```
g++ -std=c++17 -I api/cpp mine.cpp -o mine                    # add -pthread for threads of its own; -lws2_32 on Windows
make -C api                                                   # api/build/: libscience.a, libscience.so, the examples
cc -std=c99 -I api/c mine.c api/build/libscience.a -lstdc++ -lm -o mine
```

The [Makefile](Makefile) is GNU make's (`CXX=clang++ CC=clang`, `CXXSTD=c++20` and `BUILD=` choose otherwise); a C program links the library with the C++ runtime, as above, or links with `c++`.

```cpp
#include "science.hpp"
science::Client api("http://127.0.0.1:8800");                     // or $SCIENCE_API_URL; the token from $SCIENCE_API_TOKEN
science::Field gfs = api.field("gfs-forecast");
double kelvin = gfs.sample("tmp2m", 139.69, 35.69, "now+1d");       // NaN where there is no value
science::Grid g = gfs.grid("tmp2m", "0", science::Box{120, 20, 150, 50});    // float32, rows north to south
science::Json sun = api.call("astronomy", "sunPosition", 2460000.5);
api.stream("garden", [](const science::Event& e) { std::puts(e.readings.dump().c_str()); return true; });
```

| C++ | What it is |
|---|---|
| `Client(url, token, timeout)` | a service: `info()`, `catalog()`, `fields()`, `field(name)`, `observations(source, since, until, bbox, limit)`, `post_observations(source, readings, define)`, `stream(source, on_event, options)`, `events(name, ...)`, `tracks`, `regions`, `verification`, `units`, `compute(unit, function, args)` with the arguments as a JSON array, `call(unit, function, args...)` with them as they are, `plugins()`, `describe_plugin`, `job`, `run_plugin(app, file, chosen, params, wait)`; `get`, `post` and `request` for any path |
| `Field` | a field: `sample(var, lons, lats, time)` → `std::vector<double>`, or one place → `double`; `series(var, lon, lat)` → `Series {times, values, units}`; `grid(var, time, bbox, stride)` → `Grid {lon0, dlon, nlon, lat0, dlat, nlat, values}`, read as float32 (`format=f32`, described by `X-Grid`); `download(...)` and `export_to(path, var, time, format)` |
| `Json` | the value type: `Json::parse`, `dump()`, `j["key"]`, `j[i]`, `as_number()` (null as NaN), `as_string()`, `as_array()`, `Json::object({...})`, `Json::array({...})` |
| `ApiError` | an error: `status` (0 when no answer came), `message`, `url`, and for a failed run its `job` |
| `Reading`, `Event`, `StreamOptions`, `Box`, `utc_now()`, `unix_seconds(iso)` | a reading to post; an event of the stream; how a stream reconnects; a box (west, south, east, north); instants |

| C | What it does |
|---|---|
| `science_connect(url, token, timeout)`, `science_close` | a client; no request is made until the first call, so it may be made before the network is up |
| `science_sample`, `science_series`, `science_grid_read`, `science_grid_free` | values into the caller's buffer; a series (times as Unix seconds) and a grid allocated for the caller |
| `science_define`, `science_post_reading`, `science_post` | writes: a source defined, one reading, or a body of JSON text |
| `science_stream(client, source, last_id, callback, user)` | the stream: the callback receives each event's id, source and readings as JSON text, and NULLs at each heartbeat; it returns 0 to stop |
| `science_compute(client, unit, function, args, &result)` | a call, with JSON text in and out |
| `science_get`, `science_info` | any GET, as JSON text |
| `science_json_number`, `science_json_numbers`, `science_json_text`, `science_json_length` | reading an answer by a path of keys and indices (`"0.values.air_temperature"`), so that C needs no JSON library |
| `science_last_error()`, `science_last_status()`, `science_free` | every call returns `SCIENCE_OK` or a code (argument, unreachable, HTTP, answer, refused, failed); the message and the HTTP status are kept per thread, as `errno` is |

Examples, each built by `make -C api` as `api/build/cpp-<name>` and `api/build/c-<name>`:

| C++ | C | Shows |
|---|---|---|
| [forecast.cpp](examples/cpp/forecast.cpp) | [forecast.c](examples/c/forecast.c) | GFS's temperature (and in C++ the wind, its direction by the meteorology domain) at a place at every time |
| [sensor.cpp](examples/cpp/sensor.cpp) | [sensor.c](examples/c/sensor.c) | a sensor posting readings in a loop; the C one is the template for a device running Linux |
| [stream.cpp](examples/cpp/stream.cpp) | [stream.c](examples/c/stream.c) | the stream followed, each reading printed as it arrives |
| [sun.cpp](examples/cpp/sun.cpp) | [sun.c](examples/c/sun.c) | where the Sun stands now: `julianDate`, `sunPosition`, `subsolarPoint`, `sunAltAz` and `daylight` of the astronomy domain, the result of one call an argument of the next |
| [grid_mean.cpp](examples/cpp/grid_mean.cpp) | [grid_mean.c](examples/c/grid_mean.c) | a grid as float32 and its mean, over the points and over the area (weights cos φ) |

**A device that posts readings.** A Raspberry Pi, or any small computer running Linux, builds the library and the examples itself (`sudo apt install build-essential`, then `make -C api`), and runs [sensor.c](examples/c/sensor.c) or a program grown from it: `c-sensor --url http://<the service>:8800 --token <its token> --w1 /sys/bus/w1/devices/28-…/temperature` reads a DS18B20 probe on the 1-Wire bus every minute and posts it. The service it posts to is started for other computers with `--host 0.0.0.0 --token <a long random string>` (§2.5). The program defines its source once, waits for its clock to be set (the store refuses times before 1990 or a quarter of an hour ahead), keeps up to 1024 readings while the service is away and sends them, with their own times, when it returns; a reading the store refuses (`SCIENCE_ERROR_REFUSED`) is reported with its reason and not sent again, and a wrong token stops it. Its comment shows the systemd unit that starts it with the device.

*Limits.*

- **Plain HTTP only.** The client brings no TLS library. Across a network that is not trusted, put the service behind a TLS proxy and run the program where the hop to the proxy is trusted (the proxy's computer, or a tunnel), or use the Python client; a token over plain HTTP crosses the network in the clear.
- **One request per connection** (`Connection: close`). A client holds no connection between calls, and so outlives a network that comes and goes; a program that makes thousands of small requests a second would want keep-alive, which is not written. Many places are sampled in one request: more than 500 go by `POST`, up to 100 000.
- **The stream's reconnection.** After a dropped connection, or 45 s without a byte (heartbeats come every 15 s), the stream connects again after 3 s (or the delay the service asks for, `retry:`), sending the last event's id as `Last-Event-ID`; the service replays what was missed of its last thousand events, and what is older is lost. An answer of an error (404, 503) is thrown, not retried.
- **Time limits** bound connecting and each wait for bytes (60 s by default), not a whole answer, which for a large grid may be long. Redirects are not followed.
- **Numbers are doubles**: integers are exact to 2^53, which holds every count and event id of the API; NaN and the infinities go as `null`. JSON nests at most 512 levels.
- **Threads.** A `Client` holds only its address, token and time limit, so one may serve several threads at once; the C error state is per thread.
- **Where it is checked.** Linux, with g++ 11.5 (in WSL), as C++17, C++20 and C99. The Winsock code for Windows is written but not compiled here (there is no compiler on this computer's Windows side), nor is MSVC, Clang or macOS tried; there is no CMake file, since CMake is not installed here.

## 4. The Endpoints in Brief

Every path is under `/api/v1`; answers are JSON unless stated; an error is `{"error": "..."}` with the status that says why (400 a bad request, 401 a missing token, 403 a refused write, 404 nothing there, 405 a method the path does not answer, 409 a run already running, 413 too much at once, 422 a function that failed, 501 not written yet, 503 what this computer cannot do, 504 a call past its limit). The full description, with every parameter and every shape, is [openapi.json](openapi.json) (OpenAPI 3.1), also served at `/api/v1/openapi.json`.

| Method and path | Answer |
|---|---|
| `GET /` | the version, the endpoints, the write policy |
| `GET /catalog` | the registry's datasets (id, kind, title, licence, parameters, profiles) and the index of products |
| `GET /fields`, `GET /fields/{name}` | the field products; one's description (grid, times, variables with their quanta), without byte offsets |
| `GET /fields/{name}/sample?var=&lon=a,b&lat=c,d&time=` | values at places and an instant; `POST` with `{var, lon, lat, time}` for many places |
| `GET /fields/{name}/series?var=&lon=&lat=` | the value at a place at every time |
| `GET /fields/{name}/grid?var=&time=&bbox=w,s,e,n&stride=&format=json\|f32` | the grid at a stored time (an index) or an instant; `f32` is little-endian float32, row-major, rows north to south, NaN for none, with the grid in the header `X-Grid` |
| `GET /fields/{name}/export?var=&time=&format=tif\|nc\|csv\|json&bbox=&stride=` | a file, by [data/formats/export.py](../data/formats/export.py); `time=all` for every time in netCDF or JSON |
| `GET /observations`, `GET /observations/{source}?since=&until=&bbox=&limit=&format=` | the sets and sensor sources; one's rows or readings |
| `POST /observations/{source}` | readings `{readings: [...], define?}` from a device: a write (§2.5) |
| `GET /stream`, `GET /observations/{source}/stream` | new readings as they arrive (§2.4) |
| `GET /events`, `/events/{name}?since=&until=&bbox=&limit=&format=geojson` | event sets |
| `GET /tracks`, `/tracks/{name}?format=geojson` | track sets |
| `GET /regions`, `/regions/{name}`, `/regions/{name}/at?lon=&lat=` | sets of regions; the region at each place |
| `GET /verification`, `/verification/{name}` | verifications of forecasts |
| `GET /compute`, `GET /compute/{unit}`, `POST /compute/{unit}/{function}` | the units and their functions; a call with `{args: [...]}` (§2.2) |
| `GET /plugins`, `GET /plugins/describe?app=&file=`, `POST /plugins/run`, `GET /jobs/{id}` | the plug-ins, one's description, a run, its job (§2.3) |

## 5. Sensors

A sensor, or the program that reads it, posts its readings to `POST /api/v1/observations/{source}`. The first post may define the source: its title, its variables with the units the device measures in (the store converts them to SI on arrival), and its stations:

```
curl -X POST http://127.0.0.1:8800/api/v1/observations/garden -H "Content-Type: application/json" -d '{
  "define": {"title": "Garden station", "variables": ["air_temperature:degree_C", "relative_humidity:%"]},
  "readings": [{"station": "g1", "lon": 139.69, "lat": 35.69, "time": "2026-10-23T06:00:00Z",
                "values": {"air_temperature": 17.5, "relative_humidity": 64}}]}'
```

The answer counts the readings accepted and lists those refused, each with its reason: the store checks every reading against its source's variables, the gross-error limits, the place and the time ([observation/sensors/store.py](../observation/sensors/store.py); the store, the ingestion of files and the simulator are described in [observation/sensors/README.md](../observation/sensors/README.md)). A client that streams `GET /api/v1/observations/garden/stream` receives each accepted reading as it arrives, and the service rebuilds the source's product `sensor-garden` at most once a minute, so that the Earth Atlas draws it among the observations.

## 6. Mounting the API in an Application's Server

`Api` ([service/handler.py](service/handler.py)) mounts on any standard-library server: it answers the paths under `/api/` and returns `False` for any other, which the server answers itself.

```python
sys.path.insert(0, str(ROOT / "api" / "service"))
from handler import Api
API = Api(ROOT, allow_writes=WRITES["allowed"], token=WRITES["token"])     # created once the server knows its policy

class Handler(http.server.SimpleHTTPRequestHandler):
    def do_GET(self):
        if API.handle(self):
            return
        ...                                                                # the application's own paths
    def do_OPTIONS(self):
        if not API.handle(self):
            self.send_error(404)
```

The mounted API keeps the application's write policy and token, so that one server has one policy.

## 7. Security

- **Bound to this computer by default.** The service binds 127.0.0.1 unless `--host` says otherwise; on another address it refuses writes until it has a token.
- **The token** is compared in constant time; give it on the command line or in `$SCIENCE_API_TOKEN`, choose a long random string, and serve over a TLS proxy when it crosses a network, since HTTP carries it in the clear.
- **No page of another origin can write** to a service without a token; with a token, a page can write only if it holds it.
- **Nothing is evaluated.** The compute bridge calls exported functions of the domains' public interfaces by name; the plug-ins that run are the repository's own files under `plugins/`; the store checks every name it is given, so that none leaves its directory.
- **Everything is bounded:** a body at most 8 MB, at most 100 000 places a sample, 2 000 000 cells a JSON grid, 10 000 readings a post; a call 10 s, a run 600 s and one run at a time; a client that stops reading is let go after 120 s.

*Caveat.* A run and a call cost the serving computer time, and they are open to every caller. A public service should sit behind a proxy that limits the rate of requests.

## 8. Versioning

The version is in the path: `/api/v1`. Within v1, endpoints and fields are added and none is removed or changes its meaning; a change that would break a client makes `/api/v2`, served beside v1 for as long as v1 has users. The service's own version (`GET /` → `version`, 0.1.0) follows the package's, and is a draft's until it is declared stable.

## 9. Modules

| Path | Scope | Status |
|---|---|---|
| [`service/handler.py`](service/handler.py) | `Api`: the endpoints, the write policy, the stream; mountable by any standard-library server | draft |
| [`service/server.py`](service/server.py) | The standalone service: `ThreadingHTTPServer`, port 8800, `--host`, `--port`, `--token`, `--read-only` | draft |
| [`service/compute.mjs`](service/compute.mjs) | The Node worker of the compute bridge: JSON lines in and out | draft |
| [`python/science/`](python/science/) | The package `science`: `Client` ([client.py](python/science/client.py)), `Local` ([local.py](python/science/local.py)), the bridge's pool ([bridge.py](python/science/bridge.py)), field products ([fields.py](python/science/fields.py)), plug-ins ([plugins.py](python/science/plugins.py)) and their hosting ([hosting.py](python/science/hosting.py)), plug-ins over networks of places and their host ([networks.py](python/science/networks.py)); [pyproject.toml](python/pyproject.toml) | draft |
| [`js/science.mjs`](js/science.mjs) | The JavaScript client, for Node and browsers | draft |
| [`cpp/science.hpp`](cpp/science.hpp), [`cpp/science/`](cpp/science/) | The C++ client, header-only: `Client`, `Field`, the stream; its JSON ([json.hpp](cpp/science/json.hpp)) and its HTTP over the system's sockets ([http.hpp](cpp/science/http.hpp)) | draft |
| [`cpp/science/toolbox.hpp`](cpp/science/toolbox.hpp), `cpp/science/toolbox/` | The toolbox of quantitative economics, for any application's engine (§2.9) | draft |
| [`cpp/science/design.hpp`](cpp/science/design.hpp) | What could be built on a block: the architecture domain's rules, form, frontage, sun and heat, urban science's configuration and access, searched by heuresis (§2.10) | draft |
| [`python/science/board.py`](python/science/board.py) | The modules of a board: what a module is given and answers, and their host (§2.11) | draft |
| [`cpp/science/luti.hpp`](cpp/science/luti.hpp) | Land use and transport for a place: roads contracted, zones joined, a base year revealed, the years as things stand and with a scenario, on urban science's `luti` (§2.13) | draft |
| [`cpp/science/markets.hpp`](cpp/science/markets.hpp) | The markets domain for any work's engine: a market stated in the request, nine operations (§2.12) | draft |
| [`cpp/science/building.hpp`](cpp/science/building.hpp) | A drawn building for any work's engine ([ADR 0095](../development/decisions/0095-the-design-studio.md)): the document `noetarium.building/1` read, and everything that follows from it answered in JSON (rooms, walls' sides, access, the findings of a code and of a siting scheme, the brief's statements, quantities, cost, heat loss, and what is found of each piece that stands in the rooms, [ADR 0096](../development/decisions/0096-what-stands-in-the-rooms.md)); and the shell ([ADR 0097](../development/decisions/0097-the-shell-of-a-drawn-building.md)): the footprints, the roof's faces, ridges and the walls carried up to it, the faces to the winds, and the sun, the sky and the daylight at the glass among the neighbours and the Sun's instants given beside the building | draft |
| [`cpp/science/street.hpp`](cpp/science/street.hpp) | A street for any work's engine ([ADR 0098](../development/decisions/0098-the-street-a-building-stands-on.md)): a centreline, the buildings about it, its strips and what a scheme asks read, and the urban-science domain's `section` answered in JSON (stations with their faces, width, enclosure and sky; each side's line; the strips set out; the findings; each footpath's sun; of each building its height, what it takes and what it may rise to) | draft |
| [`python/science/markets.py`](python/science/markets.py) | The same for scripts: a market stated, the engine asked (§2.12) | draft |
| [`cpp/science/market_record.hpp`](cpp/science/market_record.hpp) | A record of movements read as a foam: seven operations on the markets domain's formalism (§2.14) | draft |
| [`cpp/science/categories.hpp`](cpp/science/categories.hpp) | Categories for any work's engine: a script of kategoria's language carried out, its outcomes with their verdicts and views (§2.15) | draft |
| [`cpp/science/dynamics.hpp`](cpp/science/dynamics.hpp) | Dynamical systems for any work's engine: a script of kinesis's language and an operation in each request, twenty-two operations from a run to a law recovered from a record ([ADR 0103](../development/decisions/0103-kinesis-and-the-dynamics-lab.md)) | draft |
| [`cpp/science/transitions.hpp`](cpp/science/transitions.hpp) | Critical transitions for any work's engine: kinesis's detectors on a record of any state space (a quantity, a field, compositions with their totals, histograms, covariances, on a neighbourhood and a hierarchy), with verdicts and reasons; test models; the climate domain's energy balance and overturning (§2.22) | draft |
| [`python/science/transitions.py`](python/science/transitions.py) | Critical transitions from scripts in Python: `ask`, `assess`, `verdicts`, and the helpers `space`, `record`, `levels` (§2.22) | draft |
| [`cpp/science/histos.hpp`](cpp/science/histos.hpp) | Historical objects for any work's engine ([ADR 0110](../development/decisions/0110-historical-objects-and-histos-harmonia.md)): a record named by its path, opened whole, an object inquired into (the four questions, cones, lineage, comparison cases, what rests on it), the frontier of problems at a date, dependences gathered by classes, and kategoria's verdict on the record as a functor on its schema |
| [`cpp/science/sounding.hpp`](cpp/science/sounding.hpp) | Tunings for any work's engine ([ADR 0111](../development/decisions/0111-musicology-and-philosophy-founded.md)): a tuning by its name, its degrees, each fifth and major third against the pure interval, the wolf, and the tones to sound from a pitch the caller states |
| [`cpp/science/arguments.hpp`](cpp/science/arguments.hpp) | Argument maps for any work's engine (ADR 0111): a map in its written form read, its faults, and every question, position and argument with its standing under the grounded semantics |
| [`cpp/science/ecology.hpp`](cpp/science/ecology.hpp) | Ecology for any work's engine: a forest, a population or a landscape stated in the request, ten operations ([ADR 0101](../development/decisions/0101-ecology-founded-the-urban-forest.md)) | draft |
| [`python/science/ecology.py`](python/science/ecology.py) | The same for scripts: trees stated as columns, the engine asked | draft |
| [`cpp/science/society.hpp`](cpp/science/society.hpp) | Society for any work's engine: health expectancy, care, a labour market's flows, households' unpaid work and time, a day as a composition, ties among people; nine operations ([ADR 0104](../development/decisions/0104-sociology-founded-time-and-relations.md), [ADR 0105](../development/decisions/0105-social-provision.md)) | draft |
| [`python/science/society.py`](python/science/society.py) | The same for scripts: the engine asked | draft |
| [`cpp/science/materials.hpp`](cpp/science/materials.hpp) | Materials and flows for any work's engine: stocks, buildings, reconciled flows, life cycles, footprints, accounts; seven operations ([ADR 0106](../development/decisions/0106-industrial-ecology-founded.md)) | draft |
| [`python/science/materials.py`](python/science/materials.py) | The same for scripts | draft |
| [`cpp/science/emissions.hpp`](cpp/science/emissions.hpp) | A community's greenhouse gas inventory by sector and scope, measures credited alone, in order and by Shapley, a pathway to a target (ADR 0147) | draft |
| [`python/science/emissions.py`](python/science/emissions.py) | The same for scripts | draft |
| [`cpp/science/waste.hpp`](cpp/science/waste.hpp) | A city's municipal solid waste from a household survey to controlled facilities, and SDG 11.6.1 with its interval (ADR 0148) | draft |
| [`python/science/waste.py`](python/science/waste.py) | The same for scripts | draft |
| [`cpp/science/vulnerability.hpp`](cpp/science/vulnerability.hpp) | Fragility fitted and updated, the library of damage functions as a credal set, losses per event and per year on a place's buildings and maps (ADR 0149) | draft |
| [`cpp/science/wellbeing.hpp`](cpp/science/wellbeing.hpp) | Households' well-being losses after *Unbreakable*, and measures ranked by assets and by well-being (ADR 0150) | draft |
| [`cpp/science/transit.hpp`](cpp/science/transit.hpp) | Public transport: every stop's service and SDG 11.2.1 under declared readings (ADR 0151) | draft |
| [`cpp/science/openspace.hpp`](cpp/science/openspace.hpp) | Open space: SDG 11.7.1 under declared readings, the union of open land within a box and who lives within reach (ADR 0154) | draft |
| [`python/science/transit.py`](python/science/transit.py) | Both from scripts: stops, walking ways, open land read as kinds | draft |
| [`cpp/science/shelter.hpp`](cpp/science/shelter.hpp) | Homes and who lacks them: SDG 11.1.1 from a household survey under declared readings, with intervals and bounds over missing answers (ADR 0155) | draft |
| [`python/science/shelter.py`](python/science/shelter.py) | The same from scripts, with six declared readings and the codes they call improved or durable | draft |
| [`cpp/science/rentals.hpp`](cpp/science/rentals.hpp) | Short-term rentals: nights booked by the review-based model under declared readings, homes withdrawn, hosts' concentration (ADR 0163) | draft |
| [`cpp/science/visitors.hpp`](cpp/science/visitors.hpp) | The visitor stock month by month and by origin under declared readings of "visitor", intensity and seasonality against declared bands (ADR 0156) | draft |
| [`python/science/visitors.py`](python/science/visitors.py) | The same from scripts: the data library's returns as places, four declared readings, bands from text; the input–output tables, a declared basket and purchases for tourism | draft |
| [`cpp/science/tourism.hpp`](cpp/science/tourism.hpp) | Tourism accounts through a country's input–output table, and a levy on nights at the equilibrium of declared elasticities (ADR 0157) | draft |
| [`cpp/science/recovery.hpp`](cpp/science/recovery.hpp) | Indirect losses over a recovery by the inoperability input–output model, on the same tables (ADR 0158) | draft |
| [`cpp/science/regional.hpp`](cpp/science/regional.hpp) | A region's own table from its country's by location quotients, in the form the tourism and recovery compositions read (ADR 0159) | draft |
| [`cpp/science/water.hpp`](cpp/science/water.hpp) | Water networks for any work's engine: an EPANET file solved, simulated, its links lost in turn ([ADR 0107](../development/decisions/0107-civil-engineering-founded-water-networks.md)) | draft |
| [`python/science/water.py`](python/science/water.py) | The same for scripts | draft |
| [`cpp/science/appraisal.hpp`](cpp/science/appraisal.hpp) | Appraisal and futures for any work's engine: multi-criteria analysis, the AHP, cost–benefit analysis, Delphi, morphological fields, the agreement of coders ([ADR 0108](../development/decisions/0108-appraisal-futures-and-the-agreement-of-coders.md)) | draft |
| [`python/science/appraisal.py`](python/science/appraisal.py) | The same for scripts | draft |
| [`cpp/science/interpretation.hpp`](cpp/science/interpretation.hpp), [`cpp/engines/interpretation/main.cpp`](cpp/engines/interpretation/main.cpp) | Derivability under interpretation weighed by interpreters: a case's points, apodeixis's answer and a panel's weighing, interpreters stated in JSON (§2.16) | draft |
| [`python/science/interpret.py`](python/science/interpret.py) | The same for scripts, and a language model's proposal: Claude through the Anthropic SDK, or a stand-in; accepted at grade C or refused (§2.16) | draft |
| [`cpp/science/linked.hpp`](cpp/science/linked.hpp) | Linked data for any work's engine: documents read and written, summarised, described, queried, shaped, reasoned over, compared and edited with their undo, by symploke (§2.17) | draft |
| [`python/science/linked.py`](python/science/linked.py) | The same for scripts, with helpers for documents and terms | draft |
| [`cpp/science/archive.hpp`](cpp/science/archive.hpp) | Archives for any work's engine: arrangement, custody, access, a sealed journal, BagIt packages, codebooks held, compared and harmonised, by archeion (§2.18) | draft |
| [`python/science/archive.py`](python/science/archive.py) | The same for scripts, and a journal written by archeion's rule | draft |
| [`cpp/science/inquiry.hpp`](cpp/science/inquiry.hpp) | Inquiry for any work's engine: zetesis's cases, sets and coded texts, nomos's scales, tyche's factors, classes and mixed models, peira's k-anonymity (§2.18) | draft |
| [`python/science/inquiry.py`](python/science/inquiry.py) | The same for scripts | draft |
| [`cpp/science/law.hpp`](cpp/science/law.hpp) | Law for any work's engine: a scheme checked, a matter evaluated (evidence, authority, each issue's label, what it rests on, its plan of proof), candidates recognised, by the law domain on apodeixis, tekmerion and archeion (§2.19) | draft |
| [`python/science/law.py`](python/science/law.py) | The same for scripts; a scheme's clauses filled from the official texts; a model's proposal of readings | draft |
| [`cpp/science/policy.hpp`](cpp/science/policy.hpp) | Evidence-based policy for any work's engine: a theory read; a question appraised (bodies pooled and graded, the strongest path, the place, the options, the decision) | draft |
| [`python/science/policy.py`](python/science/policy.py) | The same for scripts; a pasted table of studies read; a model's draft of a theory | draft |
| [`cpp/science/multilateral.hpp`](cpp/science/multilateral.hpp) | Multilateral practice for any work's engine: an undertaking and a partnership read on a date, a rule's power, ideal points, bargaining, a division, a joint gain | draft |
| [`cpp/science/allocation.hpp`](cpp/science/allocation.hpp) | Allocation under scarcity for any work's engine: a round run with its reasons, judged against its alternatives under declared principles, its record checked; claims, budgets by votes, reserves, incidence | draft |
| [`cpp/science/scorecards.hpp`](cpp/science/scorecards.hpp) | Scorecards scored on their ordinal levels with their evidence, compared by order, assessors' agreement (ADR 0144) | draft |
| [`cpp/science/communities.hpp`](cpp/science/communities.hpp) | Communities (ADR 0167): constitutions admitted by form, a community's record run on its constitution by thesmos's fold and replayed against its seals, decisions counted by origin with their sensitivity to who controls whom, rules read as institutional statements and measured over a record, passports issued, witnessed, verified and presented at a host whose record knows the home (thesmos's decisions 0007 and 0009), disclosure agreements and their epistemic records (thesmos's decision 0010), items on routes, applications, questions, the register of rulings and petitions (thesmos's decision 0011), posted work and its life (thesmos's decision 0012), transmission by operatives, counts by provider and by weight, and compacts with their records (thesmos's decision 0013), and the communities domain's jar; sessions (Phase 9 of the design of 2026-11-27): a record folded once and stepped in one kept process, a stale head refused, views (profile with order, terms, seats, registries and envoys; briefing; items; work; mandate; behaviour; exit; provenance; heads), the community's behaviour journal kept beside its chronicle as a series of its own and their join verified both ways, exit packages verified against both heads and packed as BagIt, the records as W3C PROV, value readings by declared mechanisms with H7's marks and measures of power (the domain's trajectories), and the domain's registries (profile documents, listings, verification, entries, search); and since ADR 0199 groups at every scale (thesmos's decisions 0016 to 0019, the domain's forms, tellers and society): the catalogue of forms and a charter made from a form, a draft examined before any petition and a revision examined in its petition's place, a founding made from a certificate and a birth verified across two records, bills drafted from an edited charter as guarded JSON Patches with the level they ask, viability, requirements read and held against a charter, tellers' counts of ballots as written, the forest of groups read at the turns its records stand at with its derivation, and the views charter, legislation, formation, petition, certificate, continuity and decisions, each readable at a later turn; asked of the API's own engine (`cpp/engines/communities/main.cpp`) through `python/science/communities.py` | draft |
| [`cpp/science/learning.hpp`](cpp/science/learning.hpp) | Knowledge programmes read from needs to results (ADR 0144) | draft |
| [`cpp/science/fiscal.hpp`](cpp/science/fiscal.hpp) | A local government's finances: ratios, the years ahead, debt capacity, debt dynamics, capacity and effort (ADR 0145) | draft |
| [`cpp/science/capture.hpp`](cpp/science/capture.hpp) | Land value capture and land readjustment: the instruments compared on what they recover and take, double charges, readjustment and replotting (ADR 0146) | draft |
| [`cpp/science/evolve.hpp`](cpp/science/evolve.hpp) | Resources of many kinds allocated by evolution: types verified, a problem composed and searched, the kept with their lawfulness, comparison, order and sealed record; pairwise strengths (ADR 0138); economic evaluators, laws learned from a record, habits calibrated to records, budgets as orders (ADR 0141) | draft |
| [`cpp/science/affairs.hpp`](cpp/science/affairs.hpp) | The affairs of an undertaking (ADR 0134): a question under a declared rule, a negotiation's zone draft by draft, events, mandates, reviews, institutions and reciprocity | draft |
| [`python/science/multilateral.py`](python/science/multilateral.py) | The same for scripts; the Charter's rules; rules as their instruments state them; a record of votes as a request | draft |
| [`cpp/science/spacetime_evidence.hpp`](cpp/science/spacetime_evidence.hpp) | Evidence in space and time for any work's engine: an archive kept, its claims weighed by the reports about their place and time, acted on within a budget, by archeion, tekmerion and tyche (§2.20) | draft |
| [`python/science/spacetime_evidence.py`](python/science/spacetime_evidence.py) | The same for scripts; written times, tables read as items, holdings' digests observed from their files | draft |
| [`cpp/science/population.hpp`](cpp/science/population.hpp) | Population dynamics for any work's engine: a place's field learned as balance laws on its cells by kinesis, judged on the years kept aside, its modes, and runs ahead (§2.21) | draft |
| [`python/science/population.py`](python/science/population.py) | The same for scripts; the data library's fields read, and laid beside their cells' places | draft |
| [`cpp/science/needs.hpp`](cpp/science/needs.hpp) | The search for needs for any work's engine: a dataset described, statements read and tested, a need area by area, generators, and a search run and continued from its state | draft |
| [`python/science/needs.py`](python/science/needs.py) | The same for scripts; a language model's proposals read by the engine, and rounds of evolution and proposals | draft |
| [`cpp/science/program.hpp`](cpp/science/program.hpp) | A program around a composition, a request a line: what the works' engines share | draft |
| [`python/science/models.py`](python/science/models.py) | Providers of language models (Claude through Anthropic's SDK, a stand-in), and keys kept in the person's settings folder (§2.19) | draft |
| [`python/science/recognise.py`](python/science/recognise.py) | Evidence recognised in a document by a model: each passage found in the text or refused (§2.19) | draft |
| [`python/science/engines.py`](python/science/engines.py) | Engines in C++ for any work: built from a source, current while their files are unchanged, asked a request a process ([ADR 0102](../development/decisions/0102-the-urban-studio.md)) | draft |
| [`python/science/studio_host.py`](python/science/studio_host.py), [`python/science/workspace.py`](python/science/workspace.py) | The host of project-based works and its source reader, Market Studio's made general (ADR 0102) | draft |
| [`cpp/plugin.hpp`](cpp/plugin.hpp), [`cpp/network_plugin.hpp`](cpp/network_plugin.hpp), [`cpp/spacetime_plugin.hpp`](cpp/spacetime_plugin.hpp) | The classes of C++ plug-ins: over fields (§2.3), over networks of places (§2.7), and over data in space and time (§2.8) | draft |
| [`c/`](c/) | The C client ([science.h](c/science.h)), implemented over the C++ ([science.cpp](c/science.cpp)) | draft |
| [`Makefile`](Makefile) | Builds `libscience.a`, `libscience.so`, the C and C++ examples and the check programs into `build/` | draft |
| [`openapi.json`](openapi.json) | The description of every endpoint (OpenAPI 3.1) | draft |
| [`examples/`](examples/) | Python, JavaScript, C, C++ and curl | draft |
| [`tests/`](tests/) | The checks (§10) | draft |

**Dependencies.** The service reads the data library's cache and registry (`data/`), the sensors' store (`observation/sensors/`), the export of files (`data/formats/export.py`), the domains' and foundations' public interfaces, and the applications' `plugins/`. Nothing in the foundations or the domains depends on it. As an edge it may be used by works; an application that mounts it uses it as it uses the data library.

## 10. Checks

`node api/tests/run-tests.mjs` (run by `node development/tools/run-tests.mjs` with every suite) starts the service on a free port, with the sensors' store and the plug-ins' products in a directory of its own, and checks:

- samples (every variable, five instants, ten places including the poles and both sides of the antimeridian), directions and series equal to the Earth Atlas's own `FieldProduct` on the same product, within 1e-4 relative (they agree exactly); grids equal to the stored values, as JSON and float32, and between stored times their blend; exports as GeoTIFF and netCDF;
- calls of astronomy, meteorology, geodesy and physis equal to the same functions called directly; refusals of what is not a callable function;
- readings posted and received on a stream within a second, implausible readings refused with their reasons, a reconnecting stream receiving what it missed;
- the write policy with and without a token, read-only, and from another origin; the errors (400, 404, 405, 409, 422);
- the plug-ins: listed, described, run one at a time, their field served;
- the plug-ins over networks of places (`check_networks.py`): a network's matrix, balances and distances against closed forms; parameters defaulted, typed and refused out of bounds; a plug-in described and run through a host in Python and, where a compiler is found, the same in C++ with the same results; a failure reported with its reason, a file outside `plugins/` refused, a run stopped at its time limit and when cancelled;
- derivability under interpretation (`check_interpret.py`): a model's answer (by a stand-in; no model is called) asked under a schema of the case's readings, accepted as a proposal of grade C and refused for an undeclared point or reading or a point left out; the engine's points and refusals; the panel on Hart's park held to tekmerion's figures (0.42, 1/2, certainty, the proposal apart; 0.6 with purpose ranked over text; untenable, inadmissible and failing with text over purpose); a sequence that probes; interpreters stated wrongly reported while the rest weighs;
- law at the edge (`check_law.py`): a key kept in a settings folder found and never shown; a model's passages (by a stand-in) each found in its document, across a line break and in overlapping windows, and refused when a word differs, the fact is not declared or the passage is nowhere; and, where the Law Studio has built its engine, a scheme whole and one with a fault, a matter whose evidence makes a fact proved, a binding holding fixing a reading, the answer resting on its clause, its plan of proof, a model's candidate not yet reviewed counting for nothing, and a broken chain of custody undercutting an exhibit;
- evidence-based policy at the edge (`check_policy.py`): a pasted table read and one that does not read refused with its line; a model's draft (by a stand-in) written as it was answered, read by the domain's reader and refused when it has a cycle, no intervention or no claim; and, where the Policy Studio has built the engine, the thirteen BCG trials pooled to metafor's published values, graded step by step, set on their claim of a theory whose first claim has no evidence, carried to a place through their strata, the option's net present value held to A v N μ − C from the discount factors, the value of perfect information to the unit normal loss, an invented theory of two paths to Wright's rule by hand, and a body that cannot be pooled said without stopping the rest;
- evidence in space and time at the edge (`check_spacetime_evidence.py`): written times read as seconds and refused when they do not read, a table's rows read as items, a holding's digest observed from its file; and, where the Urban Studio has built the engine, an altered file found and the items resting on it left out, an item counted as far as its disc and span fall in a claim's, a household's repeated reports counted once beside what counting them apart would give, one event settled and events of their own accumulated, the looks within a budget, a channel's intervals, and a conflict of times named by its sources, each against values worked by hand;
- population dynamics at the edge (`check_population.py`): the helpers' order of cells and their refusals; and, where the Urban Studio has built the engine, fields made by a separate integrator (numpy, the five-point Laplacian), so that the engine is held to a truth it did not make. Fisher's law is recovered from six snapshots and forecast with full skill, with its front at 2√(rD); a logistic total's rate and ceiling are recovered and run on to Verhulst's solution; a source adds exactly its people under a law that only moves them; a drift toward the centre gathers people there; two modes give their eigenvalues; and what is refused is refused with the reason;
- the search for needs at the edge (`check_needs.py`): the prompt holds nothing of the parts kept aside; and, where the Urban Studio has built the engine, a dataset made here with a need planted described and read, a statement tested against its planted gap, a search finding and confirming it, a search continued from its saved state equal to one run straight, a state whose journal was altered refused, a person's proposal credited and a bad line refused, and a stand-in model's proposals read and refused;
- the Python client (`check_client.py`) against the service and against `Local`, and the interpolation of `fields.py` against cases known in closed form; the JavaScript client;
- the C and C++ clients, where a compiler is found ([check_cpp.mjs](tests/check_cpp.mjs)): the Makefile builds everything without a warning, and the check programs ([check_cpp.cpp](tests/check_cpp.cpp), [check_c.c](tests/check_c.c)) hold their samples, series, grids and calls to the Python client's for the same requests ([check_cpp.py](tests/check_cpp.py)), exactly; receive a posted reading on the stream within a second, and after reconnecting what they missed; run a plug-in to its field (C++); and check, offline, their JSON (exponents, the limits of doubles, escapes, surrogate pairs, nesting, malformed texts) and their HTTP (chunked bodies, framing, the events of a stream, instants). On Windows the compiler is WSL's: the programs run in WSL, and reach the service in WSL's mirrored network, or else a service started inside WSL with WSL's Python (`SCIENCE_CHECK_CPP_SERVICE=wsl` takes that way always).

What the computer cannot do is skipped and said: no Python with numpy, no products in the cache, no export module, no C and C++ compilers.

## 11. Open Questions

- **The C++ behind the bridge.** When a domain has C++, whether the bridge calls it through its Python bindings (nanobind, roadmap Phase 0) or a process of its own.
- **Authorisation beyond one token:** tokens per source, so that a sensor can write only its own readings.
- **Streams of fields:** a stream that announces a product rebuilt (a new forecast), as readings are announced now.
