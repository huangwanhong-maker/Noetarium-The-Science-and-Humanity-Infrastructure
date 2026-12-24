# Urban Studio tests the assumptions behind findings of social need

18 November 2026

**Summary:** Noetarium's latest Urban Studio update examines whether findings about social needs survive changes in definitions, comparison groups and rival explanations. A Melbourne example tests income findings under eight declared readings. Language models can now help generate and refine hypotheses, while an exportable lineage records how statements were produced. The aim is to make both promising findings and the assumptions behind them easier to inspect.

A finding that one group has a higher rate of low income can depend on two apparently simple choices: where the income line is drawn, and whom that group is compared with. Noetarium, an open-source science and humanities infrastructure project, has added tools to Urban Studio that put those choices inside the analysis.

The update, committed on 18 November, extends the application's recently introduced search for social needs. Instead of examining a statement only as written, the software can test it under several declared interpretations, show which choices change the result, and assess competing explanations for an observed gap. Language models also gain roles in generating, combining and refining hypotheses, with their contributions recorded in the search history. The changes are described in the project's [new decision record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/fb6454d00f0bf9a3d16794be500008678bd085f0/development/decisions/0126-needs-read-under-their-terms-and-a-model-in-every-part.md).

The Melbourne demonstration gives a concrete example. It declares four weekly personal-income lines—below A$400, A$500, A$650 and A$800—and two reference groups: everyone else in the analysis frame, or everyone in that frame, including the group being examined. Together, these produce eight readings of a comparative income statement.

The thresholds follow boundaries in the 2021 Australian Census income categories. They are analytical choices, rather than official poverty designations. The census variable records usual weekly personal income before deductions for people aged 15 and over; it does not, by itself, establish a household's material hardship. [ABS Census Dictionary](https://www.abs.gov.au/census/guide-census-data/census-dictionary/2021/variables-topic/income-and-work/total-personal-income-weekly-incp)

In the gallery example, a statement about women's higher rate of low personal income passes the discovery-stage gap test under all eight readings. The project also reports a different result for residents of areas with high residential mobility: that income statement holds under only three of the eight combinations. The distinction makes sensitivity visible. A reader can see whether the conclusion depends on a particular threshold or comparison.

![An income statement opened beside a grid showing all eight declared readings passing the discovery-stage gap test.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/fb6454d00f0bf9a3d16794be500008678bd085f0/assets/gallery/urban-needs-10-readings.jpg)

*Four income lines and two reference groups produce eight readings. This example passes under each; the grid concerns the declared interpretations, not every possible definition of need.*

The interface calls a statement “clear” when it holds under every admissible reading, “arguable” when it holds under some, and “untenable” when it holds under none. These labels answer a different question from statistical confirmation on areas kept aside from the search. A statement can pass further statistical testing yet remain sensitive to its definitions. The interpretation checks use discovery data and add context to the existing testing process.

Readings also carry source labels, such as analyst, convention or authority. A configurable ordering determines which readings govern the assessment, while proposed alternatives remain visible separately. This makes the basis for choosing a definition inspectable, although the software does not establish the legitimacy of an authority simply because a source has been labelled that way.

Competing explanations receive similar treatment. The Melbourne example introduces an area's share of people outside occupied private dwellings, alongside its share of rented dwellings. The software compares groups within strata defined by these attributes, then pools the gaps to assess how much of the original association remains.

For the high-mobility-area income statement, the project reports that stratifying by renting explains about half of the observed gap. Such a result can suggest a useful next investigation. It cannot establish that renting causes the difference. Likewise, the non-private-dwelling measure covers more than aged-care accommodation, and area characteristics cannot be assigned to every resident. A gap that survives these checks may still reflect unmeasured factors.

Users can also examine causal support under alternative declared graphs. Language models may propose additional graphs or rival explanations, but those proposals remain separately labelled. In the recorded demonstration, a proposed graph was rejected because its arrows formed a cycle. That is a structural check; an accepted graph still requires substantive evidence before its causal assumptions can be trusted.

![The interpretation panel separates declared readings and rival explanations from model proposals, including causal graphs.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/fb6454d00f0bf9a3d16794be500008678bd085f0/assets/gallery/urban-needs-14-structure.jpg)

*The panel displays the assumptions attached to an analysis and the alternatives proposed by a language model. Proposed interpretations do not automatically change the record's classification.*

The model's expanded search role is another substantial addition. It can seed new statements, modify a parent statement, combine two parents, or reflect on a retained candidate to propose a refinement. The search adjusts the share of its proposal budget assigned to these roles according to how often their suggestions survive selection. Survival measures usefulness within this search process, rather than truth.

The designated workflow gives the model discovery-stage information for these requests. Its proposed statements face the ordinary evaluation process, while its suggested interpretations and causal structures remain marked as proposals. According to the project record, 33 model-generated statements entered a continued demonstration search, 21 naming their parents. A refinement concerning unpaid caring was subsequently retained and confirmed within the project's testing procedure. These are reported demonstration results, not an independently replicated study.

![A model-assisted search with an opened unpaid-care statement, its interpretation checks and rival explanations.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/fb6454d00f0bf9a3d16794be500008678bd085f0/assets/gallery/urban-needs-15-model-run.jpg)

*An opened statement in the model-assisted demonstration. Its confirmation status, readings and rival checks describe different aspects of the evidence.*

To make that process traceable, the update exports lineage in PROV-JSON: statements are linked to the activities that generated them, their parents and the responsible agents. Model contributions receive their own attribution. The broader [W3C PROV framework](https://www.w3.org/TR/prov-overview/) supports exchanging information about how an output was produced. Here, the practical benefit is a record that can accompany a result when it leaves the interface, rather than relying on a screenshot alone.

The scientific opportunity is to make disagreement more precise. Researchers and planners could distinguish disputes about a numerical pattern from disputes about a threshold, a reference population or an explanatory assumption. Showing those choices may also help public discussion of whose circumstances count as evidence of need. It does not supply the community priorities, service information or ethical judgement required to decide what should be done.

The reusable interpretation component is intended for other evidence domains, including law and policy, although those integrations are not yet implemented. The present Melbourne example also lacks alternative levels for its normative statements, and users cannot yet enter their own readings directly on the page. Its immediate contribution is narrower and tangible: a finding can now travel with a clearer account of the terms under which it holds, the alternatives tested, and how it was proposed.

*Images: Noetarium screenshots, MIT licence. Underlying data: ABS, 2021 Census of Population and Housing, General Community Profile; ABS data used with permission from the Australian Bureau of Statistics. CLUE: City of Melbourne. Both data sources CC BY 4.0. Analysis and classifications are the project's.*

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
