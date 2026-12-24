# Urban Studio compares rules for distributing scarce public funds

20 November 2026

**Summary:** Noetarium has added an Allocation and justice workspace to Urban Studio, showing how funding rules change who receives support and which interests remain in tension. A recount of Warsaw participatory-budget ballots sits alongside illustrative funds for English districts and Melbourne care needs. The tools compare alternatives under declared fairness principles, explain awards stage by stage and track how an upheld correction changes the whole allocation.

Changing a funding rule can change whose preferences are represented, even when the available money and the underlying votes stay the same. In a new Noetarium comparison using Warsaw participatory-budget records, the share of voters with none of their approved projects funded falls from 7.9% under the recorded selection to 4.7% under the project's Method of Equal Shares configuration.

The comparison is one of three initial cases in *Allocation and justice*, a new Urban Studio workspace for examining scarce public resources. The release combines a new allocation domain with tools for distributing funds in stages, comparing alternative rules and recording consultations, appeals and revisions. Each stage identifies its principle, its parameters and who declared it. [Project decision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/43302c976a3d876499f6c87930fc606d9cf53a18/development/decisions/0136-allocation-under-scarcity.md)

The Warsaw case uses Pabulib's dataset labelled Warszawa 2023: 78,904 approval ballots, 138 candidate projects and a budget of about PLN 30.3 million. [Pabulib](https://pabulib.org/) The project reports that its greedy rule reproduces the 22 projects recorded as selected. Its cost-based equal-shares configuration funds 60 projects, with fewer voters left without an approved project in every neighbourhood shown.

![Urban Studio compares Warsaw's recorded participatory-budget selection with three voting rules, displaying project counts and the share of voters without an approved project funded by neighbourhood.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/43302c976a3d876499f6c87930fc606d9cf53a18/assets/gallery/allocation-06-warsaw.jpg)

*The same ballot record is counted under different rules. “Voters with nothing” means none of their approved projects is funded; it does not measure whether they benefit from other funded public projects.*

The Method of Equal Shares begins by assigning each voter an equal notional share of the budget, which can support projects they approved. It is designed to distribute representation across groups whose preferences may differ. [Method of Equal Shares](https://equalshares.net/) The result displayed here measures one aspect of representation. It does not establish the quality, accessibility or eventual public value of the selected projects.

The English case asks a different question: how should a limited grant be divided among places with different levels of need? It uses the English Indices of Deprivation 2025 to prepare records for 296 local authority districts. The proposed £1 billion fund is an illustrative scenario, not a government funding programme. In its first stage, 85% answers claims calculated at a declared £80 per income-deprived person; the remaining money is distributed through bands of deprivation and population. [Official deprivation data](https://www.gov.uk/government/statistics/english-indices-of-deprivation-2025)

The interface draws this calculation as a channel. Each stage diverts part of the available resource towards recipients, whose awards are coloured by the stage that supplied them. Opening a recipient shows the amounts and reasons behind its award. The diagram makes the composition of a funding formula visible, including what happens when claims exceed the sum available.

![A hypothetical fund for English districts is drawn as a channel, with claims and points stages contributing to each district's award.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/43302c976a3d876499f6c87930fc606d9cf53a18/assets/gallery/allocation-01-channel.jpg)

*The example divides £1 billion through two declared stages. The data describe deprivation; the fund, claims, shares and points bands are choices made for this demonstration.*

A separate targeting exercise illustrates why funding deprived places and reaching people on low incomes are different objectives. If resources go only to the most deprived tenth of neighbourhoods, in proportion to population, and are spread evenly among residents within those areas, the model attributes about 55% of the fund to the estimated income-deprived population. About 76% of England's estimated income-deprived population lives outside the funded areas. These are calculations under the stated scheme, not observations of an actual programme's spending.

The distinction is consistent with the government's own guidance: deprivation is measured for areas, and an area's classification does not describe every resident. [IoD 2025 guidance](https://www.gov.uk/government/statistics/english-indices-of-deprivation-2025/english-indices-of-deprivation-2025-statistical-release) For urban development research, the example provides a way to examine the gap between a geographic eligibility rule and the people a programme intends to reach.

The Melbourne case makes a conflict between principles explicit. It uses 2021 Census records for the City of Melbourne's areas, including people needing assistance with core activities and people on low incomes. The assistance measure concerns needs involving self-care, mobility or communication associated with long-term conditions, disability or older age. [ABS Census definition](https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/disability-and-carers/core-activity-need-assistance-assnp)

Its illustrative A$2 million care fund first applies a population eligibility threshold. Three quarters of the fund then answers claims in order of the areas' share needing assistance, and the remainder goes in proportion to low-income population counts. The comparison also examines a sequence that distributes by low income before the priority stage. Because each stage acts on what remains, changing the sequence changes the money available to later stages.

Two options survive the comparison. Prioritising assistance needs performs better against the example's shortfall criterion; distributing by low income first improves the least-funded outcome per person needing assistance. The software identifies that conflict and shows the amounts at stake for each area. Choosing which principle takes precedence remains a decision for people.

![Melbourne's illustrative care fund shows awards by stage, two options that remain in contention under the declared principles, and the range of possible awards for each area.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/43302c976a3d876499f6c87930fc606d9cf53a18/assets/gallery/allocation-05-melbourne.jpg)

*The example retains two options because neither outperforms the other under every declared principle. The A$2 million budget and its eligibility and priority rules are illustrative declarations, not a council plan.*

This comparison is a central design choice. The tools retain alternatives that no other candidate matches or improves under every stated criterion while improving at least one. An option can therefore remain in contention even when another is preferred under a particular principle. The current comparison covers specified rationing rules and stage orders, rather than every conceivable funding policy. [Allocation theory and scope](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/43302c976a3d876499f6c87930fc606d9cf53a18/domains/allocation/theory/allocation-under-scarcity.md)

Procedure is recorded alongside the distribution. A journal links entries with hashes and keeps declarations, consultations, allocations and reviews. When a reviewer upholds a correction, the allocation is recomputed for everyone affected, so a successful challenge can change more than the appellant's award. Checks can establish that a recorded result follows the declared rules or that sources are named; assessing the relevance and ethical merits of those rules still requires human judgement.

The wider allocation tools also examine what happens after money reaches its first recipient, through scenarios of local re-spending and value passing into rents. Their spending shares and housing responses are declared assumptions, so these calculations describe possible incidence rather than measured local economic impacts.

For researchers, the release offers a common setting in which to compare funding institutions: hold inputs fixed, vary rules, inspect consequences by group and trace revisions. For urban development and risk management, such comparisons could make debates over scarce care or resilience budgets more specific about who gains, who is excluded and which values drive the choice. Their practical value will depend on accurate inputs, meaningful participation and evaluation of outcomes after allocation.

The workspace remains a prototype. Allocation over repeated periods, including histories of who has repeatedly been passed over, is planned. The present cases demonstrate a narrower contribution: funding rules and their consequences can be examined together with the reasons and procedures behind them.

*Images: Noetarium screenshots, MIT licence. Underlying records: Pabulib, Warszawa 2023; MHCLG, English Indices of Deprivation 2025, Open Government Licence v3.0; ABS, 2021 Census, CC BY 4.0. The Pabulib view displays derived results. The English and Melbourne funds and their policy settings are illustrative project declarations.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
