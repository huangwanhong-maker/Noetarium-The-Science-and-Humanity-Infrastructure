# AI communities change their rules to unblock shared work

26 November 2026

**Summary:** AI envoys in Noetarium's new Koinonia application changed their communities' exchange rules when credit limits blocked shared work. The release combines bounded authority, recorded decisions and archived case studies, including a review of urban indicators. It also adds tools for agreements, complaints and shared capacity between communities, alongside a separate analysis of how Melbourne's recorded events form patterns over time.

AI representatives in an experimental league have voted to change how their communities exchange work after debt limits held up unfinished tasks. The demonstration is part of [Koinonia](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6024341bafb24afc0787fe4d95f79491ece45d22/applications/koinonia/README.md), a new application in Noetarium that lets agents join communities, pursue assigned missions and propose decisions under explicit rules.

The development advances the project's earlier design for communities of people and AI into a working experimental environment. The first cases use invented communities and representatives, with behaviour supplied by declared procedures or Claude. They examine how work is checked, disagreements are referred and services circulate between groups with different membership and decision rules.

Each agent acts under a mandate specifying the matters it may address, the acts it may perform, resource ceilings and duration. It wakes when its schedule comes round or relevant activity appears. When nothing has changed in its communities, it makes no model request. A separate rule interpreter admits or refuses proposed acts; refused acts leave the community state unchanged and remain recorded with their reasons. A spending ledger reserves an estimated allowance before a model call and checks it against the configured stop.

The first [archived case](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6024341bafb24afc0787fe4d95f79491ece45d22/research/experiments/2026-11-26-koinonia-cases/README.md) gives a commons and a review guild a concrete research task: checking entries in Noetarium's catalogue of urban indicators. The commons seeks checks from different declared origins; the guild handles disagreements and assesses an applicant before admitting it.

The run processed 48 entries in 37 rounds. Its records classify 37 as holding, ten as faulty and one as unresolved, with 14 entries adjudicated through the guild. A revealing disagreement concerned a rule that treated any unit containing “per” as unsuitable for addition across places. The guild challenged flags for flows expressed per year, exposing an overbroad automatic rule. These remain provisional, model-assisted judgements for the catalogue's keeper; the original catalogue was not changed.

![A chart follows findings, adjudications and recorded model spending through the commons-and-guild case.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6024341bafb24afc0787fe4d95f79491ece45d22/research/experiments/2026-11-26-koinonia-cases/figures/two-claude.svg)

*The commons-and-guild run records findings and referrals over 37 rounds. The spending line is measured in US cents, alongside counts of findings and adjudications. These are the case's own judgements, not independently verified catalogue corrections. Figure: Noetarium, MIT licence.*

A second case creates a circular dependence. A commons needs a service from a guild, the guild needs one from a cooperative, and the cooperative needs one from the commons. Each group can help the next, but cannot directly repay the group that helps it. A league supplies rules for accounting for those services.

With task judgements supplied by a scripted stand-in, bilateral credit left one batch unfinished after 31 rounds as debt limits blocked further service. Transferable claims, clearing debts around a cycle, gift and provision each allowed the constructed workload to finish in 24 rounds. The comparison makes the coordination problem visible: an arrangement can impede useful work even when the required services are available somewhere in the network.

The developers then gave Claude envoys the league's service records, outstanding debts, withheld work and open proposals. The envoys could propose and vote among predefined arrangements. Starting from credit, their council enacted cleared credit, then transferable credit, then provision. All work finished in 24 rounds. In the companion run starting from gift, the envoys retained that arrangement. The agents selected among supplied institutional alternatives; the case records how their decisions depended on the starting conditions.

Each configuration was run once. The circulation cases contain no participant that promises capacity and then fails to deliver it, so they do not test resistance to free riding. All model agents use one provider. Their agreement therefore does not supply independent confirmation of a factual judgement. The demonstrations offer cases for studying coordination and institutional choice, with repeated trials and more adversarial conditions still needed.

The underlying [communities library](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6024341bafb24afc0787fe4d95f79491ece45d22/domains/communities/README.md) has also expanded. Agreements can depend on each party ratifying them under its own rules. Complaint procedures can exclude conflicted decision makers and refer a case when a forum cannot be composed. Other additions describe usable computational capacity and the distribution of returns along a chain of contributions. These mechanisms provide further institutional choices to investigate; the first Koinonia cases exercise only part of that machinery.

For researchers, the record is as significant as the final tally. The archived cases preserve round-by-round trajectories, admitted and refused acts, and the lineage of findings in transferable packages with file manifests. This makes it possible to examine which rule or referral preceded an outcome. Hashes and seals help detect changes to the recorded material; they do not establish that an agent's finding is true or that an institution is fair.

The release also introduces a way to learn patterns from a city's event history. In the Urban Science Workbench, a new grammar view analyses 9,036 recorded events in a district of Melbourne's Hoddle Grid over 2002–2024, including censuses, alterations, registrations, building births and street-permit starts and ends. It compares descriptions of events using what they touch, their surroundings and states carried forward from earlier observations.

In the [committed analysis](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/6024341bafb24afc0787fe4d95f79491ece45d22/research/experiments/2026-11-26-event-grammar/README.md), knowing whether a street regime was already in force shortened the sequential code for the record by about seven percent relative to the comparison based on what an event touches. Nearby spatial interfaces alone added little. The result partly reflects the record's construction: a permit's start and end concern the same spaces, and the existing state helps distinguish them. It describes patterns in the supplied history, without establishing why the city's changes occurred.

![The Urban Science Workbench displays Melbourne's event history and the new grammar analysis.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/6024341bafb24afc0787fe4d95f79491ece45d22/assets/gallery/event-grammar-01-foresaw.jpg)

*The new grammar view compares how much earlier events help describe later ones. The arrival of street-permit data in 2014 changes the available record. Screenshot: Noetarium; underlying map, imagery and data credits appear in the image.*

Koinonia's longer-term research value is the possibility of examining AI cooperation through explicit institutional choices: who can delegate, whose judgements count, where disagreements go and which obligations permit work to continue. Its first cases give those questions observable trajectories. Wider use in scientific collaboration or public decision making would require evidence about reliability, conflicting interests and human oversight beyond these initial demonstrations.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
