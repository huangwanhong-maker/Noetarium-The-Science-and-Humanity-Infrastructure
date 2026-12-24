# Noetarium adds critical transition tools for urban risk research

20 November 2026

**Summary:** Noetarium has added tools for investigating how connected systems lose stability, with potential applications to urban development and risk management. The software can examine populations by age, economies by sector and records organised by block and district, while reporting the assumptions and simulated error rates behind a warning. Its first demonstrations use constructed systems; applications to observed city records are the next research step.

A city's development changes both the demands placed on its services and the way its neighbourhoods depend on one another. Monitoring growth or disruption captures part of that story. Understanding whether a system is becoming less able to recover from disturbances asks a different question, one that matters for the study of urban resilience.

Noetarium's latest release adds a toolkit for examining that question. Its critical transition detectors analyse records over time, look for particular forms of declining stability and report how sensitive their tests are under stated assumptions. Available through Dynamics Lab and programming interfaces, the tools are designed to handle the structured records common in urban development science: many places, many population groups and several geographic levels. [Project decision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/d082a809485571a37cf208af2b39135e1ecd778c/development/decisions/0135-detectors-of-critical-transitions.md)

The urban relevance lies partly in interdependence. The IPCC's assessment of cities and infrastructure describes how damage to one system can generate impacts elsewhere, including disruption spreading through energy and other services. [IPCC, Chapter 6](https://www.ipcc.ch/report/ar6/wg2/chapter/chapter-6/) Studying those connections requires more than a single citywide indicator. The new tools provide ways to analyse several variables together, although detecting instability in a record does not itself model the pathways of a cascading failure.

One mechanism they examine is *critical slowing down*. In certain systems approaching a stability threshold, small disturbances take progressively longer to decay. Fluctuations can become larger and more persistent. Those changes offer possible warning signs when the system and its forcing meet the relevant assumptions. Abrupt changes driven by a large shock, random switching or rapidly changing conditions can follow other mechanisms, with different warning possibilities.

![Dynamics Lab analyses a simulated system approaching a fold, showing increasing variance and persistence, falling recovery rates and the operating characteristics of each test.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d082a809485571a37cf208af2b39135e1ecd778c/assets/gallery/dynamics-lab-26-a-fold-approached-slowly.jpg)

*A constructed system approaches a threshold at which a stable state disappears. The charts show several indicators and their test results. This is a mathematical demonstration, with detection rates calculated for a declared simulation scenario.*

For urban development research, a central feature is the distinction between size and composition. A population divided into age groups has both a total and a set of proportions. An economy divided into sectors has the same distinction. If all groups grow together, the total changes while their shares can remain unchanged. A method that examines only the shares can therefore miss a change carried by the system's overall size.

The toolkit transforms compositions into coordinates suitable for joint analysis and can retain the total separately. One constructed population check illustrates why: a slowing component appears in the total, while the proportions alone do not reveal it. This gives researchers a way to ask whether an apparent demographic or economic transition concerns overall scale, the balance between groups, or both. Establishing the mechanism in a real population would still require evidence beyond the statistical pattern.

Geographic aggregation poses a related problem. A city's total can conceal redistribution between neighbourhoods; differences between neighbourhoods can conceal a movement they all share. The new hierarchy tools examine group totals or means alongside the contrasts within each group, keeping both kinds of change available for analysis.

In a committed check, eight simulated blocks belong to two districts. Blocks in each district share a component whose recovery rate declines. The district totals carry a slowing signal that the blocks' relative shares within their district miss. The record is constructed, but the lesson for measurement is concrete: the geographic level and the choice between totals and shares affect what an indicator can detect.

![Four coupled simulated variables in Dynamics Lab show growing joint fluctuations as their restoring rates decline.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d082a809485571a37cf208af2b39135e1ecd778c/assets/gallery/dynamics-lab-29-a-ring-slowing-together.jpg)

*A separate four-variable ring model demonstrates shared slowing through measures of joint variation. These variables are abstract components, rather than observations from four neighbourhoods.*

The analysis can also estimate a dominant pattern of change across the declared units. In a network check, where the restoring rate of one unit is reduced, the estimated pattern concentrates there. For future urban studies, that offers a route to examining whether a signal is widespread or associated with particular locations. Its interpretation depends on which variables were observed and how they represent the urban process of interest.

Risk management also needs to know how a warning can be wrong. Work by Carl Boettiger and Alan Hastings showed that commonly used early warning indicators can have substantial error rates even under favourable assumptions, and argued for explicitly measuring the trade-off between false alarms and missed signals. [Boettiger and Hastings, 2012](https://arxiv.org/abs/1204.6231)

Noetarium addresses that problem by comparing a record's change with simulated records from a fitted model of fluctuations without the proposed slowing. A declared alternative supplies a specific slowing scenario. Running the analysis on both gives estimates of false-alarm and detection rates at the available record length. These are conditional simulation results, whose relevance depends on how well the fitted model represents the record.

Each assessment can return a signal, no signal or an undecidable result. A finding of no signal requires evidence that the test could have detected the declared alternative and that the observed change is small relative to it. Limited information or sensitivity to analysis choices can leave the result undecidable. Very short or irregularly sampled records can be refused with an explanation. This matters for city research, where the available observations may be too sparse to support the intended question.

The release's noise example makes the distinction visible. Its restoring rate remains fixed, but the disturbances become more persistent over time. Variance and autocorrelation rise in a way that resembles slowing down. Because the analysis cannot exclude the changing noise as the explanation, the overall result remains undecidable. A visually convincing trend is therefore accompanied by a reason to withhold a stability conclusion.

![A simulated record driven by increasingly persistent noise produces rising warning statistics but an undecidable overall assessment.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/d082a809485571a37cf208af2b39135e1ecd778c/assets/gallery/dynamics-lab-27-noise-that-reddens-is-not-slowing.jpg)

*The system's restoring rate is unchanged. The changing disturbances imitate familiar warning patterns, illustrating why the source of a fluctuation matters when interpreting risk.*

For urban development science, the immediate contribution is a research framework for testing how stability signals depend on population structure, spatial scale and connections between places. For risk managers, the prospective benefit is a clearer basis for deciding whether a record supports a warning, warrants further observation or cannot answer the question. An operational warning would also need a defined adverse outcome, useful lead time and an assessment of the consequences of acting or waiting.

The present release establishes the tools through mathematical models and constructed records. Its checks include cases designed to show slowing and cases designed to expose a detector's limits. Demonstrations on observed city records and a dedicated Urban Studio workspace remain planned. Testing against independently identified transitions, including periods without a transition, will be essential before claims about practical urban warning performance can follow.

*Images: Noetarium screenshots, MIT licence. All systems shown are simulations. The block, district and population examples described in the article are constructed checks, not empirical findings about a city.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
