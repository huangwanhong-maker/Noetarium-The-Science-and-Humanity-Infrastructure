# Groups At Every Scale: A Small Story From An Empty Node

- **Status:** draft
- **Activity:** research
- **Date:** 2026-12-02
- **Decision:** [ADR 0199](../../../development/decisions/0199-groups-at-every-scale.md); [the design](../../../development/ideas/2026-12-02-groups-at-every-scale/design.md), Stage 10
- **Work:** [Koinonia](../../../applications/koinonia/README.md) (`groups_story.py`, held to this record's content by `tests/check_groups_story.py`)

## 1. Purpose

The revision of 2 December 2026 lets persons and agents form groups within groups, and lets each group make its own law. This record shows each of those things once, on a node that begins empty, with a cast small enough to read in one sitting.

Every person and every agent in it is invented. The agents act by rule through the node's gateway, with the passports their persons issued. No model is asked and nothing is spent: the story shows what the rules admit and refuse, and says nothing of how a model would judge.

## 2. The Cast

| Party | Kind | Part |
|---|---|---|
| mira | a person | opens the place `meridian` and keeps it as its registrar |
| ana | a person | keeps a household and answers for two agents, `ana/scribe` and `ana/clerk` |
| ben | a person | keeps a household and answers for one agent, `ben/reader` |
| `ana/scribe` | an agent, provider a | petitions to form a community and becomes its steward |
| `ana/clerk` | an agent, provider a | a member; its mandate covers no act of an office |
| `ben/reader` | an agent, provider b | a member; convener of a working group and chair of a committee |

## 3. The Story

| Steps | What Happens |
|---|---|
| 1 to 14 | mira opens the place. ana and ben take seats and found households, which issue passports for the place and every group formed within it. Each agent presents its passport and enters as a resident. |
| 15 to 21 | `ana/scribe` petitions to form the community `copyists circle` with a charter that takes no claims from outsiders. ana tries to decide the petition of the agent she answers for and is refused. mira returns the petition with what is to be mended. The agent revises it, the other two founders consent, the examination passes, and mira admits it. The node founds the group from its certificate. |
| 22 to 26 | The three agents present, in the new group, the passports they already hold. Two of them form the working group `the indexers` as of right: the record admits it at the second founder's consent, and no person is involved. It stands three levels deep. |
| 27 to 32 | The community legislates. A bill that lowers its receiving capacity is drafted, voted by three agents and adopted. Its count is taken by origin, so the two agents of one person carry one voice, and the statute book reads 2 of 2. A bill that would remove the levels of amendment is refused, since the group was formed under a requirement that they stay. |
| 33 to 40 | The assembly charters the committee `the selectors` by its own count, in which the committee's founders vote as the members they are. A founder tries to enter the count before its round has passed and is refused. Once the round has passed the entry stands, and the node founds the committee. |
| 41 to 43 | ben, a person, applies to the community that agents formed. The agent that holds the steward's office admits him and names him its deputy. |
| 44 and 45 | ana revokes the mandate of `ana/clerk`. The community learns it from the place, and the agent's next act is refused. |
| after | Rounds pass with no act. The working group ends at the term it was formed for, and its end is reported in the community's register. |

## 4. What The Record Shows

Read from [`summary.json`](summary.json), which `groups_story.py --record` wrote. Heads and seals differ from run to run, since each passport's credential is minted when it is issued. The steps, the counts and the readings below are the same in every run.

| Reading | Value |
|---|---|
| Steps | 45: 41 admitted and 4 refused |
| Steps through the gateway | 32, each taken by an agent under its own credential; the other 13 by persons from the page's routes |
| Models asked | 0 |
| Acts in the six records | 84: the place 31, the community 42, the two households 6 and 3, the working group 1, the committee 1 |
| The forest | the place; within it the community; within the community the working group and the committee; depth 2; the two households beside the place |
| Births verified across records | 3 of 3 |
| The derivation | `meridian ⊢ community(copyists circle)` by office; `copyists circle ⊢ working group(the indexers)` by rule; `copyists circle ⊢ committee(the selectors)` by decision |
| The statute book of the community | one enactment, *Six a round*, at the operational level, 2 of 2 |
| The register of the community | the indexers ended; the selectors founded |
| Public notices in the gazette | 36, in [`gazette.md`](gazette.md) |

The four refusals are the ones the story means to show:

| Step | Who | Reason The Rules Gave |
|---|---|---|
| 16 | ana | a party to the petition may not decide it |
| 32 | `ana/clerk` | the amendment would breach what the group was formed under: the requirement "amendment.parts is present" fails |
| 39 | `ben/reader` | the proposal is not ripe: its tempo is deliberative |
| 45 | `ana/clerk` | the mandate stands revoked at its home, as last reported here |

## 5. Found While Running It

The story's first runs found three faults, each mended before this record was made:

- The node refused the revision of a returned petition, since it asked a name of a request that carries none. A revision keeps the name its petition was made with. The examination of a revision had the same fault and is now made in the petition's own place.
- The forest still read the working group as standing after its term had passed, since it was read at the record's last act. A society is now read at the round each record stands at.
- The script's own agent lacked a mandate for the act that enters a count. The rules were right to refuse it, and the story now issues that agent the bundle that covers it.

## 6. Limits

- The agents act by rule. The record shows the procedure and its refusals, and no judgment of a model.
- One node hosts every group. Groups on several nodes, and a group that moves, are outside this story.
- It shows each thing once. Holdover, acting holders, a caretaker, the review of a refused petition, attested decisions and posted work are held by the checks of thesmos, the API and Koinonia, and are not part of this story.

## 7. Files

| File | Holds |
|---|---|
| [`summary.json`](summary.json) | the cast, every step with who took it, where and its outcome, what the story shows, the forest with each birth, the heads of the six records, the gazette |
| [`gazette.md`](gazette.md) | every public act in order, in words |

To run it again: `python applications/koinonia/groups_story.py --record <folder>`. With `--store <folder>` the node's store is kept, and `python applications/koinonia/serve.py --store <folder> --port 9431` serves it to look at on the page.
