# Urban Studio adds evolutionary search for city resource allocation

21 November 2026

**Summary:** Noetarium's Urban Studio can now search for alternative allocations combining care funding, outreach crews, maintenance duties and distinct sites. A Melbourne demonstration makes resource constraints, allocation order and competing distributional criteria visible together. It draws on 2021 Census records, while its resources, costs and value formula are illustrative declarations. People and language models can compare retained plans beside the search, with their judgements recorded separately.

Allocating a city's resources involves more than dividing a budget. A service may also need a crew, a suitable site and earlier work completed elsewhere. When resources run short, the sequence of decisions can change who receives support and what remains possible for the next area.

Noetarium's latest Urban Studio update brings those dependencies into an evolutionary allocation tool. It generates and varies candidate plans, checks them against declared resource rules and retains distinct alternatives for inspection. The new interface shows the distribution, the order of grants and the assumptions behind the comparison. The implementation connects the allocation search to scripts and the studio's existing *Allocation and justice* workspace. [Release decision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0/development/decisions/0138-evolutionary-allocation-at-the-edges.md)

The first studio case covers 13 eligible areas in a prepared City of Melbourne dataset, selected through an illustrative population threshold of 500. The underlying 2021 Census records include population, income and need for assistance with core activities. The latter concerns assistance with self-care, mobility or communication associated with long-term conditions, disability or older age. [ABS Census definition](https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/disability-and-carers/core-activity-need-assistance-assnp)

The resources placed against those records are declared for the demonstration: an A$2 million care fund in A$1,000 units, six outreach crews, four maintenance duties and three distinct sites representing a community hub, clinic room and cool refuge. The model also chooses a shade-canopy direction and observes a stated precedence between two areas. These are ingredients of an experimental allocation problem, not an inventory or plan supplied by the city.

![Urban Studio plots retained allocations against their total and least-served model scores, beside one allocation drawn across Melbourne's areas with its resources and grant sequence.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0/assets/gallery/evolution-01-field-and-allocation.jpg)

*Each point opens a retained allocation. Symbols show funding, crews, duties and sites; the connecting thread shows grant order. The plotted values are calculated from the example's formula, rather than measured service outcomes.*

That formula is a consequential part of the experiment. It assigns value to funded works, weights crew contributions by recorded assistance need, treats maintenance duties as a burden and values sites partly through low-income population shares and canopy alignment. Its coefficients determine the model score used in the search. Calling that score “value” does not make it a measurement of residents' wellbeing.

The example also declares that each funded job raises the next job's price by 5%. That assumption can reward concentrating funds, because fewer funded jobs buy more of the model's calculated works. Examining such a result makes a useful planning question explicit: is the concentration supported by evidence about costs, or driven by a chosen price rule? Here the price increase is illustrative, so the result establishes the consequences of the rule, not an observed effect in Melbourne.

The retained candidates are then compared under three stated principles: total model value, the least-served area's value per thousand residents and a shortfall criterion. The search in this case uses the declared value formula and keeps a spread of distinct candidates; the subsequent comparison exposes disagreements between those distributional criteria. An option survives when no other retained option does at least as well on all three criteria and better on one. It is not a verdict that the allocation is just.

A practical addition concerns claims that cannot be met in full. The decoder can now allocate the remaining balance when a resource is explicitly declared to allow partial grants. A small check makes the effect clear: with eight units available and three claims of five, whole-claim allocation gives 5, 0 and 0 in the chosen order; partial allocation permits 5, 3 and 0. Changing the order changes who receives the partial amount. Whether that amount provides an adequate service is a separate question.

Resource checks constrain the search throughout. Crew counts remain whole, a distinct site cannot be assigned twice, and the four maintenance duties must all be assigned under the example's rules. Candidate allocations that violate the declared resource constraints are rejected. The interface shows which laws were checked and how, distinguishing construction-based results from checks on a finite model.

![Urban Studio displays sampled tests of whether grants can exchange order, resource-law checks, and two candidate allocations available for comparison.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0/assets/gallery/evolution-02-commutation-and-seals.jpg)

*The crossed matrix entries record order dependencies found in the model's sampled states. The resource checks establish properties of the declared mathematical types; they do not validate the benefit formula or confer approval for a real programme.*

The project tests the search against a separate, fully constructed three-area problem. It enumerates 153,600 discrete combinations with the canopy facing south, identifies the best feasible result and reports that the evolutionary search reaches it while also finding the preferred direction. That provides a known-answer check on a small problem. It does not establish a global optimum for the larger Melbourne demonstration. [Search design and checks](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0/development/decisions/0137-evolutionary-allocation-of-heterogeneous-resources.md)

The distinction matters because an evolutionary search depends on its exploration strategy and random starting conditions. The release reports differences of up to about 5% in the best total score found across seeds in the Melbourne exercise. Its outputs therefore describe alternatives found within a particular computational budget, with their assumptions and settings retained for inspection.

People can review two retained plans side by side and choose the left, the right or “I cannot say.” The software summarises pairwise choices as relative preference strengths, displayed beside the search results. In the current interface, these preferences do not feed back into the evolutionary ranking.

![Two retained plans appear side by side with comparison controls, relative preference strengths and the search's recorded sequence of declarations and results.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0/assets/gallery/evolution-03-judgements.jpg)

*The gallery illustrates the review workflow using scripted demonstration choices. The displayed preference bars are not survey responses from Melbourne residents or evidence of public agreement.*

A language model can also compare plans against a stated purpose. It receives the allocations without the search's score labels, sees each pair in both orders and is asked some comparisons again to check consistency. Its judgements remain separately labelled proposals. This creates an inspectable record of a model's preference, without treating it as evidence that a plan will deliver better outcomes.

The search also keeps a journal linking entries with hashes: the problem declaration, resource verification, search settings, retained allocations and their comparison. Alongside the Python and JSON interfaces, this record gives researchers a way to connect a displayed plan to the assumptions and computation that produced it. [Allocation search documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/2a9d5b6ff6e09bd63fb2d512216a5d45cd71b6a0/domains/allocation/evolution/README.md)

For urban development and risk-management research, the prospective value is the ability to study resource combinations and sequencing alongside distribution. A funding plan can be examined for what it requires, whom its model leaves poorly served and which assumptions change that result. A public review process could then bring local knowledge and competing priorities to those explicit choices.

The current release remains a research prototype with a declared evaluator. A conserving economic ledger and behavioural economic evaluators are later stages of the design. Operational use would require credible costs and service relationships, appropriate participation and evidence about outcomes. The immediate contribution is a working environment for comparing constrained plans while keeping those unresolved questions visible.

*Images: Noetarium screenshots, MIT licence. Underlying area records: ABS, 2021 Census of Population and Housing, CC BY 4.0. Resources, prices, precedence, canopy assumptions and value coefficients are project declarations. The illustrated human choices were scripted for the interface demonstration.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
