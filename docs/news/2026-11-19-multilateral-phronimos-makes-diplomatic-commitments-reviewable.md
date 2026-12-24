# Multilateral Phronimos makes diplomatic commitments reviewable

19 November 2026

**Summary:** Noetarium has added a diplomacy domain and a new Multilateral Phronimos workspace for recording how complex partnerships are organised, what they promise, whose evidence they use and what remains unknown. Rather than turn cooperation into a single score, the research prototype keeps benefits, commitments and routes of challenge visible party by party.

International partnerships are often described in the language of shared goals: governments, UN bodies, cities, funders, civil-society organisations and communities promise to work together. But the practical record is usually scattered. A contribution may be published in one place, a decision in another, an indicator in a third; the people affected may have no recorded way to question a decision at all.

Noetarium's newly committed diplomacy domain and its first workspace, *Multilateral Phronimos*, are an attempt to give that record a more inspectable form. The software treats a partnership not as a flat list of members, but as an undertaking: a changing set of participants, typed relations, decisions and constraints. It is designed for use and comparative research, not as an institutional rating system or policy advice. [ADR 0132](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/7799daba0074d1656d97ca582edae252d3fce797/development/decisions/0132-diplomacy-and-multilateral-phronimos.md)

That distinction matters. The workspace can record that one organisation authorises another, that a community is affected by a decision, or that a fund transfers money to a programme. It does not infer that a relation is absent merely because it is not in the record. Each pair is shown as present, recorded absent, or *not observed* under a declared design of observation. In diplomacy and development research, that small third category is consequential: a blank source file should not silently become a claim that no connection exists.

![The Multilateral Phronimos round view shows an invented river-basin partnership as participants on a ring, with different kinds of relationship represented as threads.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/7799daba0074d1656d97ca582edae252d3fce797/assets/gallery/multilateral-01-round.jpg)

*The round view is deliberately leaderless. It marks the relations the record knows, the relations it has found absent and the much larger set it has not observed. This example is wholly invented.*

The same discipline shapes the treatment of decisions. A decision record carries who had authority, what evidence it rests on, who is affected and where it can be contested. The system can flag patterns such as a recommendation presented as a decision, a decision without recorded evidence, or an affected party with no recorded route of challenge. Those are diagnostics of the declared record, not findings of misconduct or verdicts on an institution.

The release also resists a common temptation in partnership dashboards: compressing diverse interests into one number. In Multilateral Phronimos, each party's benefit is evaluated under that party's own declared criteria. Values with different kinds of scale are not added together unless a user supplies and justifies a rule for doing so. A partnership can meet a stated standard only if the record supports the relevant benefit for every party; where a criterion or observation is missing, the result can remain undecided.

Commitments receive a similarly cautious treatment. The workspace screens them against declared criteria, using the UN's SMART framing by default. A commitment may be honoured, late, in progress, overdue or unreported. “Unreported” is important: a missing progress report is not automatically evidence that a promise failed. Whether a commitment is achievable is left undecided until someone is recorded as having made that judgement.

![The partnership view keeps the status of each commitment beside its criteria and reads benefits separately for every participant.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/7799daba0074d1656d97ca582edae252d3fce797/assets/gallery/multilateral-04-partnership.jpg)

*In the invented example, the interface does not average away conflict: Porthaven's bathing-day criterion remains arguable, while the fishers' stated catch criterion is untenable on the example evidence. These are properties of the supplied fictional record, not real-world results.*

One of the workspace's two initial plug-ins is intentionally fictional: the Arda Basin Partnership. Its three riparian states, commission, cities, development bank, fishers' association, decisions, figures and votes are all explicitly invented. That makes it possible to demonstrate what a reviewable record might show without presenting a simulated river partnership as empirical evidence. It also illustrates why the design stores the trail behind an assessment: a model run entered as a decision can be marked as lacking recorded authority, a venue for challenge and independent corroboration, rather than being accepted as neutral simply because it was computational.

The second plug-in begins with a real public source, but it makes its boundary unusually clear. It reads the Migration Multi-Partner Trust Fund's published IATI activities into a record of contributors, participating organisations, joint programmes, countries served and financial relationships. The IATI Activity Standard is designed to express activities, organisations, transactions and, where publishers include them, results information. [IATI Activity Standard 2.03](https://iatistandard.org/en/iati-standard/203/activity-standard/)

For this particular import, the project says the IATI files capture money and participation, not the fund's governance, allocation rules or programme results. Consequently, an indicator absent from those files is marked as unreported in this specific record—not as proof that the fund has no results reporting. The fund itself publishes governance material, reports and results information through its own website. [Migration Multi-Partner Trust Fund](https://mptf.undp.org/fund/mig00) A researcher or practitioner wishing to make a broader judgement would need to add and cite those further materials, rather than let the software imply that its first data source is complete.

![The real-data example maps the Migration Multi-Partner Trust Fund as its IATI activities describe it, and states what that publication does and does not cover.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/7799daba0074d1656d97ca582edae252d3fce797/assets/gallery/multilateral-12-migration.jpg)

*The open-data case makes a limitation visible: it records the published financial and participation relationships, while leaving governance and results to sources a person must add to the record.*

The workspace also includes tools for reading formal decision rules and, when a person supplies the file, General Assembly votes. These can show mathematical properties of a rule—such as members' a priori voting power—or locate voting patterns under declared assumptions. They are not measures of real influence, diplomatic intent or a country's political position. The voting reader deliberately does not download the United Nations file automatically; it is built to read a file obtained by a person from the [UN Digital Library record](https://digitallibrary.un.org/record/4060887).

This approach may be useful well beyond one application. Researchers studying partnerships could compare records without concealing their gaps. Participants could distinguish a documented commitment from one whose progress is unknown. Community groups might be able to see not only a decision that affects them, but whether a route to challenge it has actually been recorded. And those who build AI-assisted systems gain a place to expose when a model is being treated as evidence, rather than as an unexamined authority.

The contribution is still a research prototype. Only the domain's relations and partnerships modules are implemented; work on institutions, events, mandates, reviews and fuller negotiation models remains planned. The examples are not independent evaluations, and no evidence yet shows that use of the tool improves partnership outcomes. Its nearer-term value is methodological: making a multilateral claim carry its sources, assumptions, absences and contestable choices with it.

*Images: Noetarium screenshots, MIT licence. The Arda Basin Partnership is wholly invented. The Migration MPTF view is derived from the project's reading of its publisher's IATI activities, under ODC-PDDL; it is not an official fund assessment. Project diagnostics, classifications and computed displays are the project's.*

**Author:** Wanhong Huang

**Editor:** Wanhong Huang

**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)
