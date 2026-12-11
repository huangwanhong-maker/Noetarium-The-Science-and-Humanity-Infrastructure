# The Emerging Computing Workbench

Status: **draft** (2026-12-11), proposed by [ADR 0223](../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md) and [ADR 0224](../../development/decisions/0224-hardware-and-its-surroundings.md), both awaiting the user's review. The work was called Energeia until ADR 0224, at the user's word that it is about emerging computing, with the profiling of energy as one of its instruments. Its colour and port are provisional.

The Emerging Computing Workbench is a work of the infrastructure: computers made of matter, run together. Every simulator of the physical-computing domain is an experiment here. A task is carried onto a substrate, and the claims of the texts it reproduces are tested against it. The energy of one verified result is then booked from the wall plug down to the primitive: either from the substrate's declared profile, or from the hardware that runs it, device by device, in its surroundings. Each figure carries its source, and the physical floor stands beneath it.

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

**Hardware in its surroundings** (ADR 0224). A profile gives the eleven stages' figures as a list. A system instead declares the devices that run the substrate, with the zones they stand in and the environment around them:

- the lasers and converters;
- the heaters, thermoelectric coolers and refrigerators;
- the pumps, cameras and controllers;
- the supplies through which they draw from the wall;
- the making of each.

Each device is of one of eighteen kinds, each with a model in `computer::hardware`, and books to one of the eleven stages. A refrigerator's work follows from the heat that reaches its zone and the temperatures it lifts that heat between. A heater's power follows from the ambient. A supply's losses are booked with each device it feeds. Each figure may vary with the ambient or with a zone's temperature by a declared law.

The account of a system is exact when no figure moves it both ways. Otherwise it is an enclosure, with the interval actually attained inside it and the figures that move it both ways named (the theory note, §1.8). A profile translates into a system whose account is the profile's exactly, so the two descriptions agree where they meet. The domain's catalogues (`domains/physical-computing/devices/`) hold 125 devices with their sources. Its examples (`systems/`) hold three systems: an interferometer mesh on a bench, a quantum processor in a dilution refrigerator, and a chemical reservoir in an incubator.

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
| Hardware | The substrate's hardware as devices in their zones: its profile translated, or an example system. Zones are drawn as bands from warm to cold, and the devices as cards with their energy, joined by their supply lines, with the heat each refrigerator lifts. A device chosen shows its figures, each editable; a figure may be removed or another declared, and the account is asked again. A sweep of any figure (the ambient, a utilisation, a device's figure) draws the whole, its enclosure and its largest stages across the range |
| The account | What the account books, how, and why |

It is drawn by day on warm paper, by night on a dark ember. A terracotta (#B5523B) marks what is chosen or in the hand, and a slate violet what is read; these colours are provisional. Hairlines and serif type throughout. Stages take the visualization layer's validated inks, each also named; a verdict and a claim are told by a glyph and a word as well as a colour.

## 3. Running It

```
python applications/emerging-computing-workbench/engine.py build        # the ledger and every family's engine (a minute or two each)
python applications/emerging-computing-workbench/serve.py              # http://127.0.0.1:9270/
```

The engines can also be built from the page (the lamp at the top). The server keeps one process of each engine running, a request a line. Only 127.0.0.1 is bound unless `--host` says otherwise. On a public address nothing is built without the server's token (`--token`), and runs are held within smaller limits.

| Route | Answers |
|---|---|
| `GET /api/status` | the engines: written, built, current |
| `GET /api/catalogue` | every built family's experiments |
| `GET /api/profiles` | the declared profiles |
| `GET /api/keys` | the parameters a profile may declare |
| `GET /api/floors` | the physical floors |
| `GET /api/kinds` | the kinds of device a system may use, each with its inputs and stage |
| `GET /api/devices` | the device presets, each figure with its grade and source |
| `GET /api/systems` | the example systems, their presets resolved |
| `POST /api/run` | a run and its account: `{experiment, params, profile? \| system?, overrides? \| system_overrides?, baseline? \| baseline_system?, rule?}` |
| `POST /api/account` | the account alone, for figures changed by hand: `{profile \| system, overrides? \| system_overrides?, workload, rule?, baseline?}` |
| `POST /api/translate` | the system of devices whose account is a profile's: `{profile, overrides?}` |
| `POST /api/sweep` | a system's account across a figure's values: `{system, system_overrides?, variable, values, workload \| experiment and params, rule?}` |
| `GET /setup`, `POST /setup/run` | the recipe that builds the engines |

## 4. What It Stands On

- **The physical-computing domain:** its simulators, `computer::overheads`, `computer::hardware`, its profiles, its catalogues of devices and its example systems.
- **The API:** `api/cpp/science/physical_computing.hpp` and `physical_computing/<family>.hpp`, one engine for each family and one for the account alone (`api/cpp/engines/physical-computing/`), and `science.physical_computing`.
- **The visualization layer:** `energy/` (the ladder, share, tornado, verdicts, utilisation, floors, a run's series and fields, many accounts side by side, a system's zones and devices, a sweep).

The page computes no energy.

## 5. Checks

`tests/run-tests.mjs` checks the page:

- its modules and elements exist;
- every view is drawn;
- no page module computes an energy;
- the recipe builds every written engine.

It then reads the lines of `tests/check_workbench.py`, which starts the server on a free port and checks:

- the catalogue, the profiles and the floors;
- every experiment run at its defaults, with its account held to its invariants: the whole the sum of its stages at both ends, the share in [0, 1], verdicts following the ratio, standing said;
- a figure changed by hand;
- refusals;
- the kinds, presets and example systems: a profile's translation books what the profile books, each example system runs in its substrate's place, a device's figure changed by hand moves the account, and every point of a sweep lies within its enclosure.

`tests/drive.py`, not in the suite, drives the page in headless Chrome over the DevTools protocol (`--all` runs every experiment together) and saves pictures.

## 6. What the Runs Show

All 134 experiments of the eighteen families run at their defaults with no fault, the slowest in under five seconds. `python applications/emerging-computing-workbench/tally.py` runs them again and tallies their accounts into `data/cache/emerging-computing-workbench/tally.json`. ADR 0223 §4.2 gives the figures. In brief:

- **The primitive is small.** It is less than a hundredth of the whole in 51 of the 92 accounts that book it.
- **The overheads decide.** The largest stage is most often the idle power between results, then control.
- **Verdicts change at the wall plug.** Of 24 substrates superior to their digital baseline at the core alone, 10 stay superior with every overhead counted, 8 become undecided and 6 inferior. Only the photonic mesh's verdict is complete; the others hold on what is declared.
- **The figures are declared.** Almost every account rests on grade-C figures.

## 7. Not Built

- A common task carried onto several substrates at once, so that their accounts compare the same result rather than each its own.
- Accounts over a range of a parameter (the energy as a function of the size of the problem, and its crossover with the baseline).
- Profiles and devices measured here (grade A).
- Systems for more than three substrates; the devices of the other families described as systems.
- Several baselines (a GPU, an accelerator) beside the scalar core.
- A run's account kept as a document and its figures shared.
- The robot swarms of ADR 0218, which have no simulator.
