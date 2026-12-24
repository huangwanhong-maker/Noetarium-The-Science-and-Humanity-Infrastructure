# Urban Studio tests public funding choices with city ballots and economic records

21 November 2026

**Summary:** Noetarium's Urban Studio now searches project funding orders on Warsaw's participatory-budget ballots and simulates a hypothetical Melbourne care fund using European economic aggregates. The Warsaw reanalysis finds a selection leaving 3.8% of voters without a funded choice, compared with 7.9% in the recorded result. Melbourne's example exposes competing rankings for local re-spending and a separate care-value formula. New APIs, learned rules and benchmark readers support further research, while proportionality and local calibration remain open questions.

The order in which a city commits limited funds can change which projects fit its budget. When payments arrive over time, their sequence can also change how money moves through households and businesses. A new Noetarium release brings both questions into Urban Studio, its research workspace for examining urban decisions.

The update connects economic evaluators to the studio and its programming interfaces, adds a search over participatory-budget project orders, and draws calibration inputs from published economic records. Two demonstrations make the choices concrete: a reanalysis of Warsaw's ballots and a simulated care fund for Melbourne's areas. In Warsaw, order means the sequence in which projects are considered for selection. In the Melbourne model, it also sets the monthly timing of grants. [Release decision](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/26d308ff89b15c87992ecf21c6f0c2ba41a97a9f/development/decisions/0141-evolutionary-allocation-on-real-problems-and-records.md)

The Warsaw case uses the dataset labelled 2023 in Pabulib: 78,904 voters, 138 projects and a budget of approximately PLN 30.3 million. Its metadata records voting in June 2022. The ballots preserve which projects each voter approved, allowing different selections to be compared against the same preferences. [Pabulib dataset](https://pabulib.org/download/Poland_Warszawa_2023.pb)

The search considers orders of projects. It walks an order, funding each project that still fits and skipping those that do not. It starts with orders supplied by three established approaches: ranking by approvals, ranking by approvals per unit of cost, and the Method of Equal Shares with its completion. Evolutionary variation then explores alternatives under two objectives: reducing the share of voters with no approved project funded and increasing the total approvals attached to funded projects.

The committed demonstration reports the following results:

| Selection | Voters with no approved project funded | Approvals attached to funded projects |
|---|---:|---:|
| City's recorded selection, reproduced by approval-ranked greedy | 7.9% | 290,845 |
| Greedy by approvals per unit of cost | 5.8% | 392,518 |
| Method of Equal Shares | 4.7% | 349,558 |
| Retained search result with the lowest unrepresented share | 3.8% | 355,392 |
| Another retained search result | 4.4% | 389,106 |

An approval is a voter–project pair: one person can contribute several to the total. These figures therefore answer two different questions about a selection. The search returns alternatives among which an improvement on one measure can require a concession on the other. Its reported frontier concerns the selections retained by that run; a global optimum for Warsaw is not established.

The comparison also leaves an important democratic question open. Equal Shares is designed around formal representation guarantees for groups of voters. Lowering the number of voters with no funded choice does not by itself establish those guarantees. The project could not check extended justified representation at this scale and makes no claim that its searched selections are more proportional. Assessing project quality and social benefit would require further criteria. [Equal Shares' fairness guarantees](https://equalshares.net/benefits/mathematical-guarantees/)

The Melbourne demonstration asks what happens after an allocation is made. Thirteen eligible areas are drawn from prepared 2021 Census records. Each makes an illustrative claim of A$2,000 for every person recorded as needing assistance with core activities, producing roughly A$4.47 million in claims against a hypothetical A$2 million fund. The fund and claim amounts are declarations of the example.

Areas are considered in order, with a partial award allowed when the remaining fund cannot meet a claim. Positive grants arrive a month apart. Each candidate then runs through a declared 24-month economy of households, firms and trade with an outside economy. The studio reports grant-related local re-spending alongside a separate formula that weights funding by assistance need and gives diminishing returns to larger awards.

![Urban Studio displays retained Melbourne allocations, an allocation mapped across the areas, the order of grants and the economic calibration assumptions.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/26d308ff89b15c87992ecf21c6f0c2ba41a97a9f/assets/gallery/allocation-economy-01-field-and-allocation.jpg)

*A retained allocation in the Melbourne demonstration. The page shows the calibration inputs, funding amounts, grant order and computed readings. Its amounts and outcomes describe the declared model.*

In the recorded run, the allocation with the highest local re-spending fully meets three areas' claims and partially meets a fourth. Its A$2 million in grants generates approximately A$2.13 million of subsequent re-spending within the grants' own areas. Cumulative re-spending can exceed the original injection because money passes through repeated transactions.

Another retained allocation spreads funding across nine areas. It produces approximately A$1.92 million in local re-spending, about 10% less, and has the highest score under the separate need-based formula. Four of the eight retained plans are undominated under the stated economic comparison: total local re-spending and how many areas fall below a declared re-spending threshold. The care-value formula remains visible alongside that comparison. These are model criteria, rather than measured care outcomes.

Calibration gives the economic assumptions a traceable origin, while also exposing their limits. The example reads domestic-consumption, wage and supply shares from the EU27's 2022 input–output accounts. It then fits a spending parameter to a euro-area ratio constructed from household consumption and the average M1 money stock. M1 includes currency and overnight deposits. [Eurostat's account definitions](https://ec.europa.eu/eurostat/web/esa-supply-use-input-tables/information-data); [ECB's monetary aggregates](https://www.ecb.europa.eu/stats/money_credit_banking/monetary_aggregates/html/index.en.html)

Those European aggregates serve as illustrative substitutes for Melbourne economic records. In particular, a national domestic-purchasing share is applied within a model of city areas, despite the difference in geographical scale. Opening balances, idle money, the threshold of cash shortage and aspects of external spending also remain declared. Matching the consumption-to-money ratio therefore identifies a spending parameter conditional on those settings; it does not calibrate every behaviour or establish predictive accuracy for Melbourne.

The calibration tool reports those unresolved quantities and refuses a target ratio beyond the range its simulated economy can reach. This makes a failed match informative: it can expose an incompatible assumption about money held idle, rather than silently returning a fitted number. [Calibration implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/26d308ff89b15c87992ecf21c6f0c2ba41a97a9f/domains/economics/ledger/include/economics/ledger/calibrate.hpp)

![The studio shows sampled tests of grant-order effects, resource checks, two retained allocations for comparison and the search record.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/26d308ff89b15c87992ecf21c6f0c2ba41a97a9f/assets/gallery/allocation-economy-02-commutation.jpg)

*Crosses mark pairs of grants whose order changes the model's result in sampled states. The page also presents resource checks, comparison controls and the recorded search. The checks concern the declared system's properties.*

The release broadens the routes for testing allocation methods. Its APIs now accept an economy of places, a declared law of holdings or laws learned from a record as evaluators. New operations learn a reusable allocation rule, calibrate the economy and search budget orders. The same mechanisms can therefore be examined through scripts as well as the studio's templates. [Studio documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/26d308ff89b15c87992ecf21c6f0c2ba41a97a9f/applications/urban-studio/plugins/allocation/README.md)

A generated seven-area experiment tests the reusable-rule approach. Trained on 30 cases and evaluated on 30 held-out cases from the same family, a linear rule reached 99.6% of the mean value of the exact best orders. Searching separately with 100 evaluations per case reached approximately 99.97%. Those results concern the generated family and its declared value formula; transfer to the city datasets requires further testing.

Published optimisation benchmarks provide another check on the generic engine. On the OR-Library's seven small multidimensional knapsack problems, the best of three seeds reached five optima, with a reported maximum gap of 0.85% on the others. On three harder 100-item cases, the gap to published best-known values reached 11.2%. This comparison shows both the reach and the computational limitations of a general allocation representation. [OR-Library benchmark descriptions](https://people.brunel.ac.uk/~mastjjb/jeb/orlib/mknapinfo.html)

For urban development and risk-management research, the prospective value is a clearer account of competing goals. A recovery fund, neighbourhood investment programme or participatory budget could be examined for whom it reaches, which preferences it represents and what its assumed economic flows favour. Local behavioural evidence, appropriate representation checks and outcome studies would be needed to judge practical use. The current release supplies a working environment in which those questions can be posed with the assumptions and alternatives visible.

*Images: Noetarium screenshots, MIT licence. Underlying area records: ABS, 2021 Census, CC BY 4.0. Economic inputs: Eurostat and ECB, with sources acknowledged. The Melbourne fund, claims, timing, behavioural settings and care-value formula are illustrative project declarations.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

