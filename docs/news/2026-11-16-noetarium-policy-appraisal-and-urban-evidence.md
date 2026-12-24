# Noetarium adds policy appraisal and maps where to investigate next

16 November 2026

**Summary:** Noetarium has introduced Policy Studio and an urban evidence archive that connect studies, local reports and explicit assumptions to decisions. The new tools expose gaps in a programme's theory of change, compare acting with gathering more evidence, and select places worth investigating within a budget. A retrospective New York City example tests the urban model against later inspections.

Noetarium, the open-source science and humanities infrastructure, has added two workspaces for examining how evidence supports a decision—and where further investigation could change it. Policy Studio follows a proposed intervention through its causal claims, supporting studies, local conditions and costs. A new Urban Studio extension places reports on a map, weighs their relevance and selects locations where another survey could be worth its cost.

The additions, committed on 16 November, give the project's evidence and decision methods concrete working environments. Their examples address different scales: a vaccination programme in an invented district, a wholly fictional school-meals policy, and real inspection and complaint records from two New York City neighbourhoods. In each, the assumptions behind the result remain part of the record. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/46454a0d196d5befafda716f74e8e7daf4fbf702/development/release-notes/2026-11-16.md).

Policy Studio begins with a theory of change: a diagram of how an intervention is expected to produce an outcome. Each connection is a claim that needs support. The page marks the strength of that support, identifies the weakest link on its strongest path, and highlights unsupported connections through which every path must pass. Selecting a claim opens its studies and the conditions it needs to work.

The vaccination example makes the distinction concrete. It uses a documented dataset of 13 historical studies of BCG vaccination against tuberculosis, associated with the meta-analysis by Colditz and colleagues. Those studies supply evidence about vaccination. In the example's theory, a separate claim—that the district's proposed programme reaches newborns and results in vaccination—has no evidence attached. The programme-level question therefore remains “not yet shown”. The district, costs and valuations are invented; the example is an exercise in appraisal, not a new vaccination recommendation. [Historical dataset and documentation](https://wviechtb.github.io/metadat/reference/dat.colditz1994.html).

![Policy Studio shows the missing evidence between an invented district's programme and children receiving vaccination.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/46454a0d196d5befafda716f74e8e7daf4fbf702/assets/gallery/policy-studio-01-theory.jpg)

*Historical studies support one connection in the example's theory; programme delivery remains an unsupported link. Screenshot: Noetarium, MIT licence. Study data: Colditz and colleagues, through metadat; district and policy assumptions invented.*

The Evidence view displays individual studies and their pooled result, including how the estimate changes when one study is left out. A declared grading scheme records the steps behind an evidence rating. The supplied scheme inspired by GRADE is explicitly an example, rather than an official implementation of that system. A separate view examines the premises needed to apply findings to the proposed location and can pool evidence within declared groups of studies.

Options then become ledgers of effects, populations, costs and assigned values. The decision view compares adopting, rejecting and studying first, accounting for the cost and delay of collecting more information. In the entirely invented school-meals example, the model favours a study of roughly 18,500 pupils before deciding. That figure illustrates what follows from the supplied assumptions; no such study is reported as planned or conducted. [Policy Studio design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/46454a0d196d5befafda716f74e8e7daf4fbf702/development/decisions/0122-the-policy-studio.md).

A language model can help draft the theory's states and causal connections. It is asked for no effect estimate or evidence grade. Its proposed diagram becomes the working theory only after a person accepts it, and its claims still have no evidence attached. The feature offers a starting structure for discussion while keeping the task of substantiating that structure visible.

Urban Studio applies related questions to evidence located in space and time. Its new extension, *Evidence in space and time*, treats a claim as a proposition about an area during an interval. Reports have locations and times of their own, with declared uncertainty. Their contribution depends on how far those locations and intervals overlap the claim's. A reader can open a point on the map to inspect the reports moving its assessment.

The first example uses New York City's rodent inspections and 311 complaints for the East Village and Lower East Side. Its April–June 2024 archive contains 1,461 initial inspections and 105 complaints, evaluated against 399 claims about rat activity within small areas. Under the example's probability thresholds, the project reports 80 claims classified as established, three as refuted, 189 as open and 127 with no report bearing on them. These are model classifications of the archive, rather than a new municipal determination.

![Urban Studio maps inspection and complaint records alongside claims about rat activity in the East Village and Lower East Side.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/46454a0d196d5befafda716f74e8e7daf4fbf702/assets/gallery/urban-evidence-01-place.jpg)

*Reports and area-level claims appear together, with colour showing the direction and weight of evidence. Screenshot: Noetarium. Records: NYC Health and NYC 311. Basemap: OpenStreetMap contributors and Overture Maps Foundation, with building sources credited in the image.*

Repeated reports receive explicit treatment. Complaints sharing an address are grouped as a common origin, avoiding the assumption that every entry supplies independent evidence. Address grouping is a declared approximation: it does not identify who made each complaint. The workspace also shows what counting the reports independently would have produced, so the effect of that choice can be examined.

Source preservation affects the analysis directly. Files are recorded with digital fingerprints and chains of custody, then checked again when used. In a committed demonstration, changing the complaints file causes its 105 reports to stop contributing. The reported number of established claims falls from 80 to 69. The check detects a mismatch with the recorded file; it cannot establish that the original reports were true.

The same archive supports a decision exercise. Given specified treatment costs, losses from leaving rat activity untreated, survey accuracy and a budget, the model selects 37 areas to survey first. The selection maximises its calculated benefit within those declared constraints. It is a worked example of allocating information-gathering resources, with invented costs and accuracy assumptions, rather than an operational plan for New York City.

The project also reports a retrospective comparison with July–September inspections, kept outside the April–June evidence archive. Among 227 claim areas inspected later, its probabilities of finding activity scored 0.234 on the Brier score, compared with 0.249 for the baseline using the prior alone; lower scores indicate smaller probability errors. The comparison uses the later inspection counts and assumed inspector accuracy. It therefore tests a conditional prediction of what those inspections found. [Experiment record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/46454a0d196d5befafda716f74e8e7daf4fbf702/research/experiments/2026-11-16-evidence-in-space-and-time/README.md).

![The Urban Studio result panel compares the archive's probabilities with later inspection outcomes and the prior-only baseline.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/46454a0d196d5befafda716f74e8e7daf4fbf702/assets/gallery/urban-evidence-11-studio-map.jpg)

*The project-reported retrospective comparison includes its assumptions and errors. Predictions were closer to observed frequencies in the middle ranges and overconfident at the extremes. Screenshot: Noetarium; underlying inspection records: NYC Health.*

That result has limits. Inspection locations are selected, and conditions can change between quarters. NYC Health describes initial inspections as either responses to complaints or proactive visits, which matters when interpreting the relationship between complaints and findings. The experiment also reports that correcting repeated complaints left the aggregate scores unchanged to three decimal places, despite substantial effects on individual claims. [NYC inspection definitions](https://www.nyc.gov/site/doh/health/health-topics/rat-inspections.page).

For science and public decision-making, the potential value lies in making these dependencies inspectable. Researchers could compare competing causal accounts, examine which local premises remain unsupported, or test whether collecting another observation would change a choice. Public bodies could expose how costs, priorities and evidence combine in an appraisal, giving others more precise grounds to question it.

Both additions remain drafts. Policy Studio does not yet integrate systematic study searching and screening; the urban extension lacks a model linking neighbouring areas' underlying states and access rules for its holdings. Wider testing will be needed to establish their practical value. The new work nevertheless supplies a concrete basis for examining a consequential question: what would we need to learn before choosing differently?

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
