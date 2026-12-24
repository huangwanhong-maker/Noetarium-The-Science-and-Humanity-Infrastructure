# Urban Studio uses evolutionary search to investigate care, income and carer-support needs

18 November 2026

**Summary:** Noetarium has added a workspace that generates, varies and tests statements about social needs. Its first example searches Melbourne census data for patterns in assistance needs, low personal income and unpaid caring. Separate discovery, validation and confirmation stages help distinguish promising patterns from statements that pass further testing, with the evidence and search history available for inspection.

Noetarium's Urban Studio can now search census data for groups whose circumstances merit closer investigation, using an evolutionary algorithm to generate and refine hypotheses. The new *Needs* extension makes each candidate explicit: which people it concerns, what indicator is being examined and which comparison or threshold makes the result a potential need.

Committed on 18 November, the addition combines automated hypothesis generation with statistical testing, simulations and a visible record of how each statement emerged. Its first example examines assistance needs, low personal income and unpaid caring in the City of Melbourne. The central development is a workflow in which finding a striking pattern and testing that pattern are separate steps. [Design record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/541d45c1e1136c46f8218096c50096a09d67ce13/development/decisions/0125-the-evolutionary-exploration-and-validation-of-needs.md).

The example draws on Australia's 2021 Census, organised by small statistical area, sex and age band. The prepared dataset covers 353 areas and 149,049 people. Area characteristics, including housing tenure, household income and residential mobility, provide additional ways to define groups. These are neighbourhood attributes; they do not establish each resident's individual housing or financial circumstances.

The indicators also have specific meanings. The census assistance variable concerns help with self-care, mobility or communication because of disability, a long-term health condition or old age. It does not, by itself, establish whether that help is being provided. Likewise, a personal income below the example's A$500 weekly threshold is not a complete measure of material hardship, and giving unpaid care does not directly measure a carer's unmet support needs. [ABS definition of assistance needs](https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/disability-and-carers/core-activity-need-assistance-assnp).

![Urban Studio displays the population of candidate statements and the stages of its evolutionary search.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/541d45c1e1136c46f8218096c50096a09d67ce13/assets/gallery/urban-needs-03-field.jpg)

*Each point represents a statement examined by the search. Colour distinguishes care, income and carer support; markings identify retained and confirmed statements. Screenshot: Noetarium, MIT licence. Underlying data: ABS 2021 Census and City of Melbourne CLUE, CC BY 4.0.*

The search operates on short, structured statements. A candidate might ask whether a particular age group in areas with specified characteristics has a higher assistance rate than its comparison group. Another might test whether an indicator exceeds a declared threshold. Writing those choices into the statement makes the definition of need available for discussion, rather than leaving it implicit in a score.

An initial population of statements is generated through several methods, including systematic exploration, subgroup search and regression trees. Mutation changes parts of a statement; crossover combines elements of existing candidates. Users can choose how parents are selected, how new candidates compete and when retained statements are retired. A language model is optional: the search can generate candidates without one.

Candidates face more than a ranking by the size of their apparent gap. Admission checks include a minimum effect, stability when areas are resampled, coverage across enough areas and whether additional conditions contribute useful distinctions. The archive also limits near-duplicate statements. These checks seek to make the results manageable and testable, although the example still retains overlapping descriptions of related patterns.

The testing protocol divides whole areas into three parts. Roughly half supply the discovery data used by the search. A second portion is consulted through a reusable validation mechanism with a disclosure budget. The final portion supplies a confirmation test for each admitted statement. Confirmation results are kept out of the algorithm's selection and reproduction decisions, so a favourable result cannot directly guide its next generation of candidates.

The default confirmation procedure, e-LOND, comes from research on controlling false discoveries across a continuing stream of tests. The example uses a 5% target. That is a procedure-level statistical setting, not a statement that each accepted hypothesis has a 95% probability of being true. The method's guarantees depend on valid statistical inputs and assumptions; using it does not independently validate this census analysis. [Research behind e-LOND](https://proceedings.mlr.press/v238/xu24a.html).

In the committed experiment, ten generations evaluated 537 statements and admitted 55 to the archive. Across those admissions, 28 passed the confirmation rule. After retirements, 37 statements remained active. The numbers count statements, including related variants, rather than 28 distinct social problems or service recommendations. [Experiment and saved results](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/541d45c1e1136c46f8218096c50096a09d67ce13/research/experiments/2026-11-18-needs-in-melbourne/README.md).

One confirmed statement concerned people aged 15–24 outside Southbank. In the discovery portion, approximately 56% of those with a stated personal income fell below A$500 a week, compared with 17% in the comparison group. Other candidates concerned unpaid caring in older age bands and areas with fewer recent movers. These patterns offer leads for local investigation; the data do not establish that every person in a selected group has the same circumstances.

A more dramatic assistance-related comparison illustrates why the stages matter. One older-age group in lower-household-income areas had a discovery-stage assistance rate of about 53%, against 1% in its comparison group. That statement was admitted but did not pass the confirmation rule. Its conspicuous initial difference therefore remains distinguishable from the findings marked confirmed. The suggestion that such areas contain aged-care homes is an interpretation requiring further evidence.

![An opened statement displays its discovery result, validation, confirmation and other forms of assessment.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/541d45c1e1136c46f8218096c50096a09d67ce13/assets/gallery/urban-needs-04-opened.jpg)

*A different, confirmed care statement is opened here, exposing its tests and the inconclusive result about provision. Simulation and rule-based assessments have their own assumptions. Screenshot: Noetarium, MIT licence; underlying ABS and City of Melbourne data, CC BY 4.0.*

The workspace places additional assessments beside the statistical gap. A simulation models people seeking care from locations with declared capacity; a causal analysis uses an analyst-specified graph; and illustrative rules describe entitlements. In this example, care capacity is assumed from floor space at one person served per 40 square metres, with an 800-metre catchment. Those are modelling choices, not measured service capacities. Agreement with that simulation cannot establish an actual shortage or the effect of adding services.

A language model can propose further statements using the available vocabulary and discovery-stage scores. Its suggestions are parsed and checked like a person's submissions, with invalid lines refused. It receives no validation or confirmation results through this proposal workflow, and its output enters as a proposal rather than evidence. This gives the model a bounded role in exploration while keeping the tests separate.

![The confirmation ledger shows admitted statements against the testing rule's thresholds, followed by the search's generations.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/541d45c1e1136c46f8218096c50096a09d67ce13/assets/gallery/urban-needs-06-ledger.jpg)

*The ledger records tests in admission order. Each test is registered in a hash-linked journal before its confirmation result is recorded. Screenshot: Noetarium, MIT licence; underlying ABS and City of Melbourne data, CC BY 4.0.*

For social research, the potential value is a reproducible route from a broad question to specific, inspectable hypotheses. Analysts could compare definitions of need, examine how a finding changes with the reference group, and identify questions for interviews, service records or a later data collection. Local organisations could use the displayed evidence to challenge assumptions before a pattern becomes a policy proposal.

The work remains a draft. Its confirmation data come from the same census, not a new independent study, and its statistical interpretation treats areas as clusters in a model of the process behind the counts. Later-wave reassessment and several richer measures of need remain unfinished. The immediate contribution is a way to generate candidates, preserve their histories and show how far each claim has been tested—providing a clearer starting point for research with the people and services concerned.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
