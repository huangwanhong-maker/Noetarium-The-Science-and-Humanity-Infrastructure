# The Regimes of a Norm, Produced by a Model and Named by Its Record

- **Status:** draft (2026-12-04), awaiting the author's review; nothing here is committed.
- **Activity:** research.
- **Decisions:** [ADR 0210](../../../development/decisions/0210-norms-read-from-the-record.md) (proposed); nomos's [decision 0021](../../../foundations/nomos/development/decisions/0021-norms-as-constraints.md) (proposed).
- **Theory:** [domains/communities/theory/norms-as-constraints.md](../../../domains/communities/theory/norms-as-constraints.md), §6.
- **Source formalism:** Huang (2026), *A Three-Register Operator Formalism for Initial Manifesture Norm Formation* ([docs/discussion/2026-12-01-initial-manifesture-norm-formation](../../../docs/discussion/2026-12-01-initial-manifesture-norm-formation/)).

## 1. Question

The author's formalism names regimes of a norm in three registers: a tacit equilibrium, bottom-up crystallisation, a dead letter, top-down directive capture, a retentive (zombie) norm, contestation, a horizon shift and interpretive capture. This experiment asks two things of each regime.

- Can a discrete model of agents produce it? In the model, agents read the record of one another's acts, answer breaches, and write and vote on carriers.
- Does nomos's profile name it from the run's record alone, without being told the setting?

The second is the test that matters. A society's record is all the communities domain has, so a regime the profile cannot name from a record would be invisible there.

## 2. Model and Reading

The model is nomos's `formation` (decision 0021).

- **Agents.** Twenty agents play a symmetric 2×2 game with a random partner. Each reads `k` of the last ten acts in the memory (Young's adaptive play) and best responds, erring with probability ε.
- **Kinds.** An agent's kind also sets three things:
  - how far it predicts others from the carrier in force rather than from conduct;
  - what complying with the carrier is worth to it, which may be negative (a contrarian);
  - how readily it answers a breach (vengefulness, after Axelrod 1986).
- **Scribes.** A scribe reads the memory every few periods and proposes a carrier for the act it sees most. An attuned scribe reads conduct alone. An anchored scribe weighs its archive against conduct. A proposal passes by vote.
- **Enforcement.** An enforced carrier refuses every act against it. A refused act leaves no trace in the memory others read.
- **Determinism.** Every draw comes from a calx stream keyed by what it is for.

Each run produces a record: acts done and refused, answers and inscriptions. The profile (`levels.hpp`) reads the record with its default thresholds, exactly as it would read any society's record:

| Threshold | Value |
|---|---|
| Least lower bound of Wilson's interval for regular | 0.8 |
| Least refused share of breaching attempts for enforced | 0.9 |
| Least refused share of all attempts for pressed | 0.1 |
| Windows | 4, or as declared |

The regime is the profile's marks, not the setting.

## 3. Results

Each row is one run. Compliance is with the carrier the regime concerns, or with the first act where no carrier is written. The figures are from `regimes.json`.

| Run | Regime of the formalism | Setting | Compliance | Refused | Breaches answered | Registers by window | Marked |
|---|---|---|---|---|---|---|---|
| custom | pre-symbolic tacit equilibrium | stag hunt; k = 3, ε = 0.05; no scribe, no answers | 0.970 | 0 | 0 of 120 | R R R R | custom |
| tacit norm | the same, kept by peers | as the custom, with five vengeful elders | 0.970 | 0 | 117 of 120 | R R R R | tacit norm |
| written and followed | bottom-up crystallisation | coordination (4, 1); ε = 0.03; an attuned scribe every 100 periods | 0.987 | 0 | 0 of 38 | RM RM RM RM | written and followed |
| dead letter | dead-letter directive | a carrier of stag imposed on a memory of hare; not enforced; valued by none | 0.030 | 0 | 0 of 3,880 | M M M M | dead letter |
| captured | top-down directive capture | the dead letter, enforced | 1.000 | 283 | none | OM ORM ORM ORM | enforced, written and followed, captured |
| zombie | retentive (zombie) norm | the capture, enforcement ended at period 4001 | 0.498 | 283 | 0 of 3,874 | OM ORM M M | zombie |
| internalised | back-action, γ_{M→R} > 0 | the zombie, agents valuing compliance at 2 | 0.989 | 155 | 0 of 85 | ORM ORM RM RM | written and followed |
| interpretive capture | interpretive capture | the ground changes at 3001 so that the other act pays; a scribe anchored on its archive | 0.342 | 0 | 0 of 5,919 | RM RM M M M M | zombie |
| attuned rewriting | attuned breakthrough | as above, the scribe attuned | 0.984 | 0 | 0 of 92 | RM RM RM RM RM RM | written and followed |
| contested | antagonistic coupling (Hopf contestation) | symmetric coordination; agents valuing defiance at −2; an attuned scribe every 200 periods | 0.504 | 0 | 0 of 2,976 | ∅ R M R M … R | contested |

The registers by window read each window of the profile in three registers. O: attempts that break the constraint are refused. R: what is done keeps it and what is tried does not press against it. M: a carrier stating it is in force. They follow the theory note's Definition 3.1.

Four results stand out.

- **Answers alone tell a custom from a tacit norm.** The two runs draw the same acts (compliance 0.970 in every window). Only the answers to breaches tell them apart: none in one run, 117 of 120 in the other.
- **Enforcement explains the capture, but does not sustain it.** Conduct is held entirely while the carrier is enforced: 283 attempts are refused, 22% of them in the first window and 3% in the last. The capture is marked by that fall in refusals.
  - Once enforcement ends, conduct returns to hare within a window. The carrier stays and is marked a zombie.
  - Conduct stays only when agents value the carrier themselves, as in the internalised run. This is the formalism's downward coupling γ_{M→R}.
  - The reason is stochastic stability (§4): hare is left by one mistake, stag only by three.
- **Contestation as a stochastic cycle.** The scribe writes whichever act is done, and the contrarians leave whatever is written.
  - The scribe wrote 30 carriers, alternating between the two acts.
  - Compliance with the carrier in force is 0.03 in the first fifth of each span and 0.03 in the last (means over 29 spans).
  - Over the run, the first act's share swings between about 0.01 and 0.99 from one window to the next. Each window is one carrier's span of 200 periods.
  - Read in registers, the first act's constraint alternates R and M and never reaches RM: it is written exactly when conduct has left it.
  - This is the formalism's antagonistic coupling. Because the scribe acts at discrete moments, it gives a stochastic sawtooth, not the Hopf limit cycle of its continuous reduction.
- **The interpreter decides where the ground changes.** Once the ground changes, an archive-anchored scribe keeps the old carrier and conduct leaves it (marked zombie). An attuned scribe rewrites the carrier at period 3100, and the new carrier is followed (0.984 on its span).

### 3.1 Manifestation at Constant Conduct

This is the horizon shift. Agents are coupled to no carrier: belief 0, motive 0, no enforcement. Two scribes differ only in their threshold (0.95 and 0.8); both read 60 acts every 100 periods, and ε = 0.3.

- The two runs' 3,000 acts are identical, actor by actor and act by act. The keyed streams make conduct the same function of the draws whatever the carriers.
- The loose scribe writes at period 100. The strict scribe writes only at period 3,000, the last.

So the manifest register changed while the relational one did not, by a difference in the interpreter alone.

*Caveat.* The formalism's Theorem 7 rotates one interpreter continuously toward the relational state. Here two fixed interpreters are compared, which shows the conclusion (M moves at constant R) but not the rotation.

## 4. Stochastic Stability, Exactly

With one situation and one kind, the memory is a Markov chain on 2⁸ sequences (memory 8, sample 3), and its stationary law is solved exactly by GTH elimination.

- **In the stag hunt (4, 0; 3, 3)**, leaving stag takes one mistake and leaving hare takes three. Hare, the risk-dominant convention, is stochastically stable, as Young (1993) and Kandori, Mailath and Rob (1993) predict.
- **A carrier of stag valued at 2 reverses the resistances** to 3 and 1, and stag becomes stochastically stable.
- **The exact laws agree with the resistances.** As ε falls from 0.2 to 10⁻⁴, the ratio π(all stag)/π(all hare) follows the slope ±2 that the resistances' difference predicts (figure 2).

This is the discrete counterpart of the formalism's downward coupling. A carrier that agents value changes which convention a population keeps in the long run. One they do not value changes nothing (§3.1).

## 5. What This Does Not Show

- **No continuous dynamics.** The formalism's continuous reductions are not run here: the fold with its threshold G_crit, the Hopf bifurcation, and the rotation of the kernel. They are in `foundations/klimax/registers` (ADR 0194). No mean-field limit of the discrete model is derived to connect the two.
- **Thresholds are declared.** The marks are readings under declared thresholds. Other thresholds would move the boundaries between marks; the thresholds have not been varied.
- **One seed per regime.** Each regime is one run of one seed. The marks are not given with their frequency over seeds.
- **No humans and no language models.** The agents follow declared rules. Whether persons or language models behave as either kind of scribe is the empirical question the theory note's §9 proposes for Koinonia.

## 6. Reproducing

```sh
bash research/experiments/2026-12-04-norms-as-constraints/run.sh
```

The script builds `regimes.cpp` with g++ under `~/.cache/science-build/norms-regimes/` (in about six seconds) and writes `regimes.json`. `figures.py` then writes the two figures, in the house style of the gallery.

- `assets/gallery/norms-01-regimes.jpg`: the ten runs. In each panel the curve is conduct, the strip above is the carrier in force, and the wash is enforcement.
- `assets/gallery/norms-02-stochastic-stability.jpg`: the exact chain.

A second run reproduces `regimes.json` byte for byte.

## 7. References

- Axelrod, R. (1986). An evolutionary approach to norms. *American Political Science Review* 80(4), 1095–1111.
- Grassmann, W. K., Taksar, M. I. and Heyman, D. P. (1985). Regenerative analysis and steady state distributions for Markov chains. *Operations Research* 33(5), 1107–1116.
- Huang, W. (2026). *A Three-Register Operator Formalism for Initial Manifesture Norm Formation*. Manuscript.
- Kandori, M., Mailath, G. J. and Rob, R. (1993). Learning, mutation, and long run equilibria in games. *Econometrica* 61(1), 29–56.
- Young, H. P. (1993). The evolution of conventions. *Econometrica* 61(1), 57–84.
