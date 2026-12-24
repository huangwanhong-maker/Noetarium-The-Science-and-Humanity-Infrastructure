# Urban Studio adds city finance tools and expands climate and waste accounting

22 November 2026

**Summary:** Noetarium's Urban Studio now examines city-learning programmes, public finances, land-value scenarios, greenhouse-gas inventories and municipal waste flows. New modules distinguish ordinal scores from numeric quantities, project-cost recovery from captured land-value gains, and standalone emissions savings from combined savings. The demonstrations use invented cities and declared assumptions, alongside Eurostat records for local-government sectors in 28 European countries. The release provides research tools for examining development plans, with local evidence, published assessment forms and links between the accounts still to be developed.

Urban development joins questions that are often analysed separately: whether an institution can carry out a plan, whether it can finance it, and what the plan changes in the physical city. Noetarium's latest Urban Studio release adds tools for examining each of those questions with its inputs and accounting rules stated explicitly.

A new *Programmes and public finance* plug-in follows learning programmes, scores capacity assessments, projects public accounts and compares land-value financing scenarios. The existing *Materials and flows* plug-in gains greenhouse-gas inventories, mitigation comparisons and municipal waste accounts. The bundled city examples are invented; a separate data product supplies real Eurostat records for national local-government sectors. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/development/release-notes/2026-11-22.md)

The programme tools begin with a measurement problem. A capacity score such as “limited,” “developing” or “established” supplies an order, but does not establish equal distances between levels. The scorecard module therefore supports rules such as the weakest component, median, threshold or profile. A numeric mean requires declared values for the levels, and comparisons can be checked for sensitivity to re-coding those values.

Each statement can retain its evidence and assessor. Weaknesses can then become needs in a learning programme, linked to activities, action plans and results. In the fictional three-city cohort, the scorecards generate nine needs, one reached by no activity. Two of three contribution claims satisfy the example's evidence requirements; the third is held back because a competing explanation remains unaddressed. These are assessments of the supplied evidence chain, rather than independent estimates of a programme's causal effect. [Programme and scorecard design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/development/decisions/0144-knowledge-programmes-and-scorecards.md)

The finance tools examine what a government could afford under a declared set of accounts and assumptions. They map account lines to categories, calculate ratios, schedule loans and project future years. A debt-capacity calculation finds the largest additional annuity loan that maintains a specified debt-service coverage floor in every repayment year, subject to a declared debt-stock ceiling.

The definitions matter. Different institutions can use the same ratio name for different quantities, so the module declares a ratio through its numerator and denominator. Growth rates, coverage floors and warning thresholds are inputs. The resulting capacity is conditional on those settings, rather than an imported jurisdictional borrowing rule. [Local-government finance design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/development/decisions/0145-the-finances-of-local-governments.md)

Alongside invented city accounts, the data library contains local-government-sector records for 28 European countries, plus four European aggregates. They cover revenue, expenditure, interest, debt and GDP, with derived debt dynamics. These are national aggregates for the local-government sector, not individual municipal budgets. The studio's example follows France's sector and draws a range of possible debt paths from historical variation. Such a range depends on the chosen model and record; it does not establish a city's creditworthiness.

Land-value tools extend the financing question to a project's surrounding parcels. They take declared values with and without a project, then compare instruments including a betterment levy, sales of development rights, tax increment and developer obligations. They keep two ratios separate: how much project cost is recovered and how much assumed land-value uplift is captured. The tax-increment calculation also reports revenue diverted from other jurisdictions under the declared revenue shares.

In the invented tram-line example, four instruments together recover approximately 77% of the project cost and take 82% of the assumed uplift. The account also identifies a parcel whose combined charges exceed its assumed increase in value. That flag makes overlapping claims visible; its legal treatment depends on the relevant rules. Land-readjustment calculations separately check area balances, value retained by owners, reserve-land revenue and assignment of replacement plots. The uplift estimates and statutory parameters remain caller declarations. [Land-value design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/development/decisions/0146-land-value-capture-and-readjustment.md)

The climate additions tackle a related accounting problem: several measures can claim the same avoided emissions. The inventory module organises entries by the sectors and scopes used in the Global Protocol for Community-Scale Greenhouse Gas Emission Inventories, or GPC. Entries can contain activity and an emission factor, a stated amount, or a notation explaining why a figure is absent. The software reports completeness at the BASIC and BASIC+ levels, keeping missing information visible. [GPC framework](https://ghgprotocol.org/ghg-protocol-cities)

A small constructed example shows why mitigation measures must also be read together. A source emits 400 tonnes of carbon dioxide. An efficiency measure reduces its activity by 20%, while cleaner energy cuts its emission factor by 50%. Each appears to save 80 or 200 tonnes when evaluated alone. Together they leave 160 tonnes, so the combined saving is 240—not the 280 obtained by adding the standalone claims. [Worked comparison](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/api/tests/check_emissions.py)

| Attribution in the constructed example | Efficiency credited | Cleaner energy credited | Total credited |
|---|---:|---:|---:|
| Each measure assessed alone | 80 t | 200 t | 280 t |
| Efficiency applied first | 80 t | 160 t | 240 t |
| Cleaner energy applied first | 40 t | 200 t | 240 t |
| Average marginal credit across both orders | 60 t | 180 t | 240 t |

The tool displays standalone savings, marginal savings in the chosen order and Shapley values, which average marginal contributions across possible orders. In the larger invented town, seven measures have a joint saving of about 0.85 million tonnes of CO2-equivalent at their full declared effect, compared with 0.87 million tonnes when credited alone. A pathway with staged introduction and growing activities misses its declared 40% reduction target for 2030 by approximately 0.46 million tonnes. [Inventory and mitigation design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/development/decisions/0147-community-emissions-and-their-mitigation.md)

Those figures concern the entered, hypothetical inventory. Its BASIC account is complete, while BASIC+ is flagged incomplete because livestock emissions are not estimated. Measures act as declared reductions in activity or emission factors; transfers of demand between entries, such as electrification, require additional modelling. The simple uncertainty calculation also leaves shared-factor correlations for further work. These limits shape what the projections can establish.

The waste tool follows material from estimated generation through collection, recovery and disposal. Its framework draws on UN-Habitat's Waste Wise Cities Tool and calculates the share of generated municipal waste collected and managed in controlled facilities, the quantity defined by SDG indicator 11.6.1. [Official indicator metadata](https://unstats.un.org/sdgs/metadata/files/Metadata-11-06-01.pdf)

The demonstration uses an invented city of 100,000 households, with 90 synthetic household weighing records distributed across three strata and nine areas. Survey estimates provide generation totals and intervals. Facilities are assessed against a cumulative ladder of declared control criteria, and residues from recovery are counted once when they enter a disposal facility's gate record. The account flags residues declared beyond the quantity that the gate received.

Facility criteria are an important boundary. The template's checklist is invented; the published Waste Wise Cities assessment forms are not bundled. The reported interval carries household-survey uncertainty through the calculation, while facility quantities are treated as measured inputs. It therefore does not represent every possible source of error in a real waste assessment. [Waste-account design](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7036f702c05f75f26af8a55c1b9f03f93293f996/development/decisions/0148-municipal-solid-waste-and-sdg-11-6-1.md)

For urban development and risk-management research, these additions make several planning questions computable without hiding their definitions. A programme can be examined for unmet needs, an investment for its financing assumptions, a climate package for overlapping savings, and a waste system for losses or inconsistent flows. The immediate demonstrations establish calculations under declared inputs; practical use requires local records and appropriate assessments.

The modules currently answer those questions separately. Captured land revenue is not yet carried automatically into fiscal projections, and the waste account is not yet connected to the emissions inventory. Building those links, supplying versioned assessment schemes and emission factors, and testing programme claims against field evidence would help turn the present research tools into a stronger basis for evaluating city plans.

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

