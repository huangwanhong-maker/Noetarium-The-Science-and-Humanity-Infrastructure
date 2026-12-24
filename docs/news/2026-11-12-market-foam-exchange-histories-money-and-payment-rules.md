# Market Studio traces exchange histories, money flows and the effects of payment order

12 November 2026 · Research News

**Summary:** Noetarium’s new Market Foam tools examine how exchanges unfold, money circulates and payment rules divide scarce resources. Synthetic examples show that changing payment order can change allocations, while identical outcomes can conceal different procedures. The implementation also records revisions to the underlying draft theory.

Noetarium has added eight tools to Market Studio for investigating a question that economic totals can leave unanswered: how did an outcome come about? The new Market Foam plug-in connects records of individual exchanges with analyses of valuation, money circulation and allocation rules. Committed on 12 November, it implements parts of Wanhong Huang’s draft generative–relational market formalism and makes its assumptions available for inspection. [Development record](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/603433ddcccac19cabda0915450a1819c6c4e166/development/decisions/0099-the-market-foam.md).

The supplied demonstration follows 24 simulated participants exchanging two goods and money across 2,195 events. Users can examine the record as a geometric structure: events form vertices, participants trace lines through time, and bands represent their holdings between exchanges. The program checks whether each kind’s total is conserved at every event.

![Market Studio displays the first 50 events in a synthetic exchange record, with participant lines and coloured holdings bands.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/603433ddcccac19cabda0915450a1819c6c4e166/assets/gallery/market-foam-01-the-record-as-a-complex.jpg)

*The first 50 events of the demonstration record. Lines and bands show participants, exchanges and holdings. Image: Noetarium; synthetic data.*

This representation makes the order and connections between exchanges explicit. It can also compare how that order changes when holdings are represented through a shared ledger. The ordering belongs to the model’s definition of linked events; it does not establish causes in a real economy.

Another tool fits reference values to observed exchange ratios and measures deviations from that benchmark. It then adds those deviations across each participant’s exchanges. This gives researchers a way to ask who consistently exchanges on more favourable terms within the record. The result is relative to the chosen model: it does not by itself distinguish bargaining power from differences in quality, a voluntary subsidy or other unrecorded circumstances.

Money receives a separate analysis. The tools calculate circulation relative to the stock held over time and simulate how an injection spreads through a spending network. In that simulation, spending shares, output and spending rates are specified assumptions. It provides a setting for exploring distributional effects, rather than evidence that a particular monetary intervention will produce those effects outside the model. [Theory and implementation notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/603433ddcccac19cabda0915450a1819c6c4e166/domains/markets/theory/generative-relational-formalism.md).

A particularly accessible example concerns three claims of 100, 200 and 300 against an estate of 200. Paying in proportion to claims gives approximately 33.33, 66.67 and 100. A different rule, the Talmud rule implemented in the demonstration, gives 50, 75 and 75. Under sequential payment, the second claimant can receive anything from zero to 200 solely because of their position in the order.

![Market Studio compares allocations of an estate of 200 among three claimants under different payment rules.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/603433ddcccac19cabda0915450a1819c6c4e166/assets/gallery/market-foam-04-dividing-what-is-short.jpg)

*The same claims and estate produce different allocations under different rules. The table compares mathematical procedures; it does not select a uniquely fair rule. Image: Noetarium.*

The example also exposes a subtle assumption: “pay everyone together” is incomplete unless the rates of payment are specified. Equal rates and rates proportional to claims lead to different answers. The development notes record five amendments to the draft formalism, including this distinction. Turning the theory into executable examples has therefore produced corrections as well as software.

A further demonstration asks what an outcome record can hide. Two hypothetical procedures assign the same probability to each final award but differ in whether participants are heard. The software separates the statistical difference visible in the awards from the difference concealed in the histories. In this example, the awards reveal none of it. Collecting more awards alone cannot distinguish the two specified procedures; information about the process is needed.

That distinction could matter for future studies of institutions, allocation systems and administrative decisions. Researchers need ways to identify which records can answer a question, and which omit the relevant information. Here the competing procedures and their probabilities are supplied by the analyst; the tool does not automatically discover an unknown process.

The current evidence consists of synthetic demonstrations and project checks, with applications to real transaction records still to be established. Its immediate contribution is a set of inspectable calculations connecting exchanges, rules and recorded outcomes—and a documented example of implementation helping to revise a theory. [Market Studio documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/603433ddcccac19cabda0915450a1819c6c4e166/applications/market-studio/README.md).

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

