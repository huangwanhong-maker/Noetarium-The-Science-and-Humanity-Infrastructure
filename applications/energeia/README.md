# Energeia

Status: **draft** (2026-12-11), proposed by [ADR 0223](../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md) and awaiting the user's review. The name, colour and port are provisional.

Energeia is a work of the infrastructure: computers made of matter, run together. Every simulator of the physical-computing domain is an experiment here. A task is carried onto a substrate, the claims of the texts it reproduces are tested against it, and the energy of one verified result is booked from the wall plug down to the primitive. Each overhead carries its source, and the physical floor stands beneath it.

It serves **research** (the claims of the monograph *Emerging Computing for Climate Changes* and of the chemistry and fluid-computing manuscripts, tested and set side by side) and **learning** (where the energy of a physical computer goes, stage by stage, and what each figure rests on). It also serves **use**: an account whose figures can be changed by hand and asked again.

*Caveat.* Every number is a simulation's, or a declared figure's in a profile of the domain. A figure without a source known to us is grade C, and the page says so. No figure is a measurement made here. A verdict holds only within the box of declared figures, and only on what is declared where a stage is missing.

## 1. Concepts

**A verified result, not a primitive.** Light that interferes in a mesh costs femtojoules. The laser that makes it, the converters at each end, the controller, the heaters that hold the phases, the time spent waiting between results and the making of the chip cost more, often by orders of magnitude. A substrate is judged by the whole.

**Eleven stages.** The domain's `computer::overheads` books these stages:

- encoding;
- the core;
- readout;
- memory and I/O;
- drive (what holds the medium in its working state, and the losses of the source that feeds the primitive);
- control and calibration;
- cooling (Carnot's work, at a declared fraction of it);
- consumables;
- idle (the power drawn between results, at a declared utilisation);
- verification;
- embodied energy (spread over the results of a lifetime).

The facility's PUE multiplies the electrical stages. The repetitions a noisy substrate needs multiply the per-run stages.

**Every figure declared.** A profile (`domains/physical-computing/profiles/*.json`) gives each parameter as an interval, with a grade (A measured, B derived from a model, C declared) and a source.

- A stage with nothing declared is missing. It is never booked as zero, and the whole is then a lower bound.
- A stage declared zero says why.
- A figure below its physical floor is a fault of the profile.

**Exact intervals.** Every parameter moves every stage one way, so the whole is exact at two corners of the box of figures (the domain's theory note, §1.7, Proposition 1).

**Two verdicts.** Each substrate is compared with a matched digital baseline. The baseline produces the same result in the operations the run says a digital machine needs, at a declared rate, its figures from Horowitz's measurements at 45 nm. The comparison is reported twice: at the core alone, as a report of the primitive makes it, and at the wall plug. Each verdict is one of:

- superior, where it holds at every point of both boxes;
- inferior, likewise;
- a tie;
- undecided.

A verdict that a stage missing on the side it turns against could overturn is marked as holding on what is declared.

## 2. The Page

The rail at the left lists every family's experiments.

| View | Shows |
|---|---|
| Bench | An experiment: what it carries onto the substrate, its model and sources, its parameters as a form. A run shows what it found: the claims it tested, each with a glyph and a word (✓ holds, ✗ fails, ◇ undecided) and its detail, its values, its series and fields, what the model leaves out, and a headline of what a verified result cost |
| Energy | One run's account: a headline, a ladder from the wall plug to the primitive with each stage's band, midpoint and floor (a stage chosen is read in words), the primitive's share of the whole, the verdicts at the core and at the plug, what the total turns on, the energy as the substrate is used more, and every declared figure of the substrate and of its baseline with its grade and source. A figure changed, removed or added by hand asks the ledger again with the run's workload; nothing is run again |
| All together | Every experiment run on its own task (one key runs them all), their accounts side by side (the primitive ◆ and the whole ● on one axis with their floors and both verdicts), the shares of their stages, a tally, and a ledger whose rows open their accounts |
| Floors | The floors at a temperature, wavelength, precision and cold stage, and by the bits a reading resolves |
| The account | What the account books, how, and why |

It is drawn by day on warm paper, by night on a dark ember. A terracotta (#B5523B) marks what is chosen or in the hand, and a slate violet what is read; these colours are provisional. Hairlines and serif type throughout. Stages take the visualization layer's validated inks, each also named; a verdict and a claim are told by a glyph and a word as well as a colour.

## 3. Running It

```
python applications/energeia/engine.py build        # the ledger and every family's engine (a minute or two each)
python applications/energeia/serve.py               # http://127.0.0.1:9270/
```

The engines can also be built from the page (the lamp at the top). The server keeps one process of each engine running, a request a line. Only 127.0.0.1 is bound unless `--host` says otherwise. On a public address nothing is built without the server's token (`--token`), and runs are held within smaller limits.

| Route | Answers |
|---|---|
| `GET /api/status` | the engines: written, built, current |
| `GET /api/catalogue` | every built family's experiments |
| `GET /api/profiles` | the declared profiles |
| `GET /api/keys` | the parameters a profile may declare |
| `GET /api/floors` | the physical floors |
| `POST /api/run` | a run and its account: `{experiment, params, profile?, overrides?, baseline?, baseline_overrides?, rule?}` |
| `POST /api/account` | the account alone, for figures changed by hand: `{profile, overrides?, workload, rule?, baseline?, baseline_overrides?}` |
| `GET /setup`, `POST /setup/run` | the recipe that builds the engines |

## 4. What It Stands On

- **The physical-computing domain:** its simulators, `computer::overheads` and its profiles.
- **The API:** `api/cpp/science/physical_computing.hpp` and `physical_computing/<family>.hpp`, one engine for each family and one for the account alone (`api/cpp/engines/physical-computing/`), and `science.physical_computing`.
- **The visualization layer:** `energy/` (the ladder, share, tornado, verdicts, utilisation, floors, a run's series and fields, many accounts side by side).

The page computes no energy.

## 5. Checks

`tests/run-tests.mjs` checks the page:

- its modules and elements exist;
- every view is drawn;
- no page module computes an energy;
- the recipe builds every written engine.

It then reads the lines of `tests/check_energeia.py`, which starts the server on a free port and checks:

- the catalogue, the profiles and the floors;
- every experiment run at its defaults, with its account held to its invariants: the whole the sum of its stages at both ends, the share in [0, 1], verdicts following the ratio, standing said;
- a figure changed by hand;
- refusals.

`tests/drive.py`, not in the suite, drives the page in headless Chrome over the DevTools protocol (`--all` runs every experiment together) and saves pictures.

## 6. What the Runs Show

All 134 experiments of the eighteen families run at their defaults with no fault, the slowest in under five seconds. `python applications/energeia/tally.py` runs them again and tallies their accounts into `data/cache/energeia/tally.json`. ADR 0223 §4.2 gives the figures. In brief:

- **The primitive is small.** It is less than a hundredth of the whole in 51 of the 92 accounts that book it.
- **The overheads decide.** The largest stage is most often the idle power between results, then control.
- **Verdicts change at the wall plug.** Of 24 substrates superior to their digital baseline at the core alone, 10 stay superior with every overhead counted, 8 become undecided and 6 inferior. Only the photonic mesh's verdict is complete; the others hold on what is declared.
- **The figures are declared.** Almost every account rests on grade-C figures.

## 7. Not Built

- A common task carried onto several substrates at once, so that their accounts compare the same result rather than each its own.
- Accounts over a range of a parameter (the energy as a function of the size of the problem, and its crossover with the baseline).
- Profiles measured on devices (grade A).
- Several baselines (a GPU, an accelerator) beside the scalar core.
- A run's account kept as a document and its figures shared.
- The robot swarms of ADR 0218, which have no simulator.
