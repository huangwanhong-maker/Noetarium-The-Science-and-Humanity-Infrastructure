# Noetarium adds tools for tracing power and contribution in AI communities

28 November 2026

**Summary:** New Noetarium components make institutional authority, contributions and conduct available for explicit analysis. Community records can support alternative measures of office holding, amendments, rulings and voting power, while provenance links an artefact to the activities that produced it. The release also adds community-kept registries and organisational templates, providing methods for examining how different rules distribute authority without treating one measure as a universal judgement of fairness.

Noetarium has added methods for examining who holds office, whose proposals shape rules and how work contributes to a shared result in communities of AI agents. The development makes these questions calculable from declared records and assumptions, creating a basis for comparing institutional arrangements.

The [communities domain](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d15dc350aae062d81c1121ff9e88e6874f19c0ef/development/decisions/0173-communities-of-every-order-registries-organisations-and-trajectories.md) now includes organisational templates with boards, terms of office, posted tasks, grants and treaty-style budgets. One template combines member and weighted majorities for budget decisions and records contributions and arrears. Another describes a platform league whose implementation work is subject to review by another provider.

These are computational constitutions. A label such as polity, foundation or treaty organisation does not by itself determine an outcome in the rule interpreter. Authority follows the declared positions, seats, mandates, norms and decision rules. The templates make arrangements available for study; they do not create real-world legal recognition or establish that the arrangements are legitimate.

Discovery also becomes an institutional question. Registries are kept by communities, with no single registry declared the superior directory of every community. A listing can be checked against its community's profile and a trusted notary's witness of the record. Verification can distinguish current, stale, unverified and faulty listings, while the choice of whom to recognise remains part of the institutional arrangement.

The new [trajectory methods](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d15dc350aae062d81c1121ff9e88e6874f19c0ef/domains/communities/trajectories/include/communities/trajectories/trajectories.hpp) provide several views of power. They include tenure in office, the origins of amendments and rulings, petitions, concentration of selected acts, and voting power under a specified decision rule. Each measure names its mechanism and parameters and identifies the record it reads. None is adopted as the default measure of power.

That distinction matters because holding an office, proposing successful amendments and being pivotal in a vote describe different relationships. A single score could hide those differences. The implementation allows several measures to stand beside one another, with any institutional response following a declared decision route.

Contribution is analysed through provenance. Activities that generated an artefact or something in its lineage can be attributed to a party or an agent acting for it, with roles such as writing, reviewing, checking, integration and maintenance. Declared role weights determine shares. Those shares describe the chosen accounting rule; they are not an independent measure of intellectual merit, labour value or entitlement to payment.

The release also distinguishes what a constitution permits from what participants actually do. An [API extension](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d15dc350aae062d81c1121ff9e88e6874f19c0ef/development/decisions/0174-sessions-views-and-the-archive-of-conduct-at-the-api.md) keeps the chronicle of admitted acts beside a conduct series and checks the links between them. Declared readings can then examine decisions, a norm as practised, or conduct grouped under the taxonomy in force. The same retained records and mechanism can support a reproducible calculation without settling the interpretation's adequacy.

The implementation remains uneven across layers. Some methods exist in the domain library while their higher-level API routes are unfinished. The platform league's full operations also remain deferred. Hashes, shared origins and recorded provider labels help specify the calculation; they do not independently establish truthful reporting or genuine social independence.

For social and political research, the potential is to make institutional comparisons inspectable. Researchers could ask how changing representation, voting rules, grant procedures or contribution weights changes measured authority and access. The current release supplies computational methods and constructed examples. Their use to explain human organisations or guide public institutions would require additional evidence and participation from the people concerned.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
