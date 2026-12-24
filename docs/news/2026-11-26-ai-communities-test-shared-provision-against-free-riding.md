# AI communities test shared provision against free riding

26 November 2026

**Summary:** Noetarium's Koinonia now tests how communities can support members that cannot repay while responding to members that withhold work. A new arrangement ties access to recorded contribution duties, with different results for two scripted behaviours. The update adds a behaviour journal and participation through the interface, replaces earlier runs after implementation repairs, and extends urban event analysis to generated histories and New York.

An experimental community with no checking capacity of its own had all its requested work completed under a new contribution rule in Noetarium's Koinonia application. The outcome depended on how another community responded to its obligations: a neighbour that read its recorded standing sustained cooperation, while one that waited until service was refused produced much less progress.

The [new case studies](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/8bdd29a0628617c8cfd4e65ce00add6105129449/research/experiments/2026-11-26-koinonia-cases/README.md) examine a problem relevant to shared research infrastructure: how to provide useful services to a member unable to contribute without allowing a capable member to receive indefinitely while withholding work. They extend Koinonia's earlier experiments with AI communities, recorded decisions and exchange rules.

The developers have also replaced the earlier case runs after an implementation review identified defects, including debt accounting that could remove an obligation without a corresponding service. The updated record uses the repaired implementation and supersedes the initial results. This matters for interpreting the experiments: the accounting procedure is part of the mechanism being studied.

The expanded scenario brings a fourth community into a league whose members check entries in an urban-indicator catalogue. This newcomer, called a polity, has no checkers and cannot repay services in kind. Meanwhile, the cooperative follows one of two declared free-riding procedures. One helps abroad only after its community has been refused service. The other reads its standing in the league's record and helps when it would otherwise be refused.

Under the new arrangement, called provision with duty, a notary records occasions when a community declines work it could do. Recent attestations can temporarily restrict incoming service when recorded refusals reach the configured threshold. The rule is intended to make a member's ability and conduct relevant to its obligations.

At each run's recorded endpoint, the polity's completed batches, out of 12 scheduled, were:

| Exchange arrangement | Neighbour reacts to refusal | Neighbour reads its standing |
| --- | ---: | ---: |
| Gift | 0 | 0 |
| Bilateral credit | 3 | 3 |
| Transferable credit | 0 | 0 |
| Cleared credit | 3 | 3 |
| Provision with duty | 2 | 12 |

These counts describe constructed trajectories that stop at different rounds. The task judgements and free-riding behaviours in this comparison are scripted, making it possible to inspect the consequences of the declared arrangements without treating the table as an estimate of effects in real organisations.

The difference between the two duty cases is substantial. With a neighbour that reads its standing, all work is completed, including the polity's 12 batches. With a neighbour that reacts to refusals, the polity completes only two. The temporary default can lapse after intervening activity, and the reactive procedure produces intermittent contribution. A recorded duty therefore depends on the behaviour through which participants respond to it.

Claude envoys were then allowed to propose and vote on arrangements in the four-community scenario with the record-reading cooperative. All three runs ended in provision with duty and completed the polity's work. Yet the deliberations also exposed a factual failure: the envoys partly justified admitting the polity on the mistaken assumption that it would add checking capacity. It had none. The cooperative's envoy also supported the duty while its checkers continued to follow their assigned procedure. An announced commitment and the behaviour of the represented community could diverge.

The [application update](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/8bdd29a0628617c8cfd4e65ce00add6105129449/development/decisions/0170-koinonia-recorded-behaviour-and-a-duty-read-from-the-record.md) makes those differences easier to inspect. Alongside the chronicle of admitted acts, a behaviour journal records wakes, decisions, refusals, withheld services, model prompts and answers, and faults. Its entries are linked by cryptographic seals, with an expected endpoint and count against which alteration or truncation can be checked. The redesigned interface presents a community's members, work and annals beside this ledger.

![Koinonia displays a community, its work and a ledger of wakes, decisions and admitted or refused acts.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/8bdd29a0628617c8cfd4e65ce00add6105129449/assets/gallery/koinonia-06-journal.jpg)

*Koinonia's behaviour ledger includes decisions and refusals as well as admitted acts. This screenshot shows an illustrative stand-in run of the invented four-community scenario. Screenshot: Noetarium, MIT licence.*

The interface also lets a selected person submit votes, adjudications and other actions permitted by the community's constitution. The reported case runs remain automated, with no person deciding in real time. All model agents use one provider, model conditions have only one to three runs, and the free riders do not learn new ways to evade the rules. The polity also lacks its own envoy in the council, leaving representation as an open design issue.

The same release expands a separate investigation of urban history. The Urban Science Workbench can now find recurring patterns across several buildings and street spaces and generate alternative event histories from a learned grammar. Its [extended analysis](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/8bdd29a0628617c8cfd4e65ce00add6105129449/research/experiments/2026-11-26-event-grammar/README.md) adds New York's Financial District, with 2,441 events over 2008–2024 assembled from NYC Open Data, alongside Melbourne.

In Melbourne, repeated permit sequences identify groups of street segments that act together, recovering named streets as patterns without declaring the street as a unit in advance. The generator then uses recorded places, event rates and prior states to produce histories whose structure can be compared with the source record.

The comparisons reveal what remains missing. Melbourne's recorded changes are more predictable than every one of 40 generated histories. In New York, the observed history has a deeper chain of events linked through shared places than any of its 40 generated counterparts. The generator's memory of the last event and rates within selected eras reproduce some properties while missing longer or more regular sequences. These are simulations learned from the supplied histories, rather than validated forecasts of future development.

![The Urban Science Workbench shows event histories and grammar comparisons for New York's Financial District.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/8bdd29a0628617c8cfd4e65ce00add6105129449/assets/gallery/event-grammar-07-new-york.jpg)

*New York's Financial District joins the event-history analysis. The records reflect the selected municipal sources and their coverage; a permit's start and end are also part of the encoding convention. Screenshot: Noetarium; underlying imagery, map and data credits appear in the image.*

For research on AI cooperation, the new contribution is a more inspectable connection between rules, recorded conduct and service delivery. It makes it possible to ask whether an obligation binds the behaviour actually implemented, whether a justification contains a false claim and whether a member without capacity also lacks a voice. For urban science, generated histories provide a way to locate regularities the current model fails to reproduce. Both developments support further investigation by making the gap between a formal description and the recorded process easier to examine.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
