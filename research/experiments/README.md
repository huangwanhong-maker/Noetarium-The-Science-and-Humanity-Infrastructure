# experiments: One Record per Experiment

*Status: draft (2026-11-05).* Research.

## 1. Purpose

An experiment asks one question and keeps everything needed to answer it again: the code at a stated version, the parameters, the data and their provenance, the results, and what they do and do not show.

## 2. The Record

Each experiment is a directory `YYYY-MM-DD-slug/` holding:

- `README.md`, the record:
  1. the question, and why it matters;
  2. the method;
  3. the code version (the commits of the libraries used);
  4. the parameters;
  5. the data, with source, licence and retrieval date;
  6. the results, with their numbers;
  7. the figures;
  8. the caveats.
- `CMakeLists.txt` and the C++ of the study, built against the foundations and the domains as a project of its own, which writes its results to `results/`.
- `results/`: small tables (CSV or JSON) from which every figure and number of the record is drawn. They are committed; large or licensed inputs stay in the data library's cache.
- `figures.py`, which draws the figures from `results/` in the house style of [`style/search_style.py`](style/search_style.py) and saves them as `assets/gallery/search-NN-subject.jpg` (1600 × 1000).
- `gallery.md`: the record's pictures and captions for [docs/gallery.md](../../docs/gallery.md).

## 3. Index

| Date | Experiment | Question |
|---|---|---|
| 2026-11-05 | [Six Searches on One Landscape](2026-11-05-search-on-a-landscape/README.md) | How six algorithms of different kinds move over one two-dimensional landscape, at equal numbers of evaluations |
| 2026-11-05 | [Benchmarking Continuous Search](2026-11-05-benchmarking-continuous-search/README.md) | Which continuous searches solve which functions, in which dimensions, at what cost (a COCO-style comparison) |
| 2026-11-05 | [Kepler's Third Law Rediscovered](2026-11-05-keplers-third-law/README.md) | Whether genetic programming typed by physical dimensions finds T = 2π√(a³/GM) in JPL's DE440 where untyped search does not |
| 2026-11-05 | [A Body Learns to Move](2026-11-05-a-body-learns-to-move/README.md) | How far the robotics domain's rabbit on the Moon can be tuned, and the trade-off of speed against power |
| 2026-11-05 | [Fronts in Three Objectives](2026-11-05-fronts-in-three-objectives/README.md) | How five many-objective searches cover simplex, sphere and disconnected fronts |
| 2026-11-05 | [Repertoires of an Arm](2026-11-05-repertoires-of-an-arm/README.md) | How quality-diversity searches illuminate everything a twelve-jointed arm can reach |
| 2026-11-05 | [Rugged Landscapes](2026-11-05-rugged-landscapes/README.md) | How NK landscapes turn rugged with k, enumerated whole, and how searches fare as they do |
| 2026-11-05 | [A Walk past Melbourne's Sensors](2026-11-05-a-walk-past-melbournes-sensors/README.md) | The shortest closed walk past the city's 134 pedestrian counters, and how eight searches approach it |
| 2026-11-05 | [Search across Machines](2026-11-05-search-across-machines/README.md) | Takeover on topologies, the cost of synchronisation on heterogeneous workers, and islands on deceptive problems |
| 2026-11-05 | [Quantum Search](2026-11-05-quantum-search/README.md) | Grover adaptive search on the exact law of its device, against classical search, and the quantum-inspired EA as a product distribution |
| 2026-11-05 | [Fitting Neurons](2026-11-05-fitting-neurons/README.md) | Which of a spiking neuron's parameters its firing determines, and the repertoire of firing classes it can produce |
| 2026-11-05 | [The Genetic Algorithm as a Population](2026-11-05-the-genetic-algorithm-as-a-population/README.md) | A GA with fitness-proportional selection as a Wright–Fisher population: fixation, drift and balance |
| 2026-11-05 | [Tuning an Image Pipeline](2026-11-05-tuning-an-image-pipeline/README.md) | Tuning eikon's vessel reconstruction on synthetic phantoms, and how tuned chains overfit |
| 2026-11-05 | [Designing a District](2026-11-05-designing-a-district/README.md) | A district of Melbourne's Hoddle Grid redesigned under objectives from several domains |
| 2026-11-05 | [A District's Economy: the Problem](2026-11-05-a-district-economy-the-problem/README.md) | One planning problem for three models of people: the ground floors, their hours and the links of a district, valued by the spending they capture |
| 2026-11-05 | [A District's Economy without a Model](2026-11-05-a-district-economy-without-a-model/README.md) | What searches find when the people are interpolated from the counters and the evaluation is a black box, and where they are blind |
| 2026-11-05 | [A District's Economy as a Flow](2026-11-05-a-district-economy-as-a-flow/README.md) | People as conserved streams on the network, with their circulation and tides, and what a search that uses the model's linearity buys |
| 2026-11-05 | [A District's Economy as a Field Theory](2026-11-05-a-district-economy-as-a-field-theory/README.md) | People as a field with an action S on the district's space–time complex, solved in its modes, and what the action's locality buys a search |
| 2026-11-05 | [Walkers of the Hoddle Grid](2026-11-05-walkers-of-the-hoddle-grid/README.md) | Walkers as agents, calibrated to the counters: a week, a street closed, a festival's crowd, and the street's regime decided online |
| 2026-11-05 | [Households of the Centre](2026-11-05-households-of-the-centre/README.md) | Households choosing the centre's dwellings, calibrated to rents and the Census: supply shocks, Schelling's limit, and the planner's permits |
| 2026-11-05 | [Owners and Occupiers](2026-11-05-owners-and-occupiers/README.md) | The uses of the Hoddle Grid's buildings 2002–2024 as agents on a nested chain: why vacancy persists, and interventions under a budget |
| 2026-11-06 | [The First Physical Substrates](2026-11-06-first-physical-substrates/README.md) | One example of each simulator of the physical-computing domain's fluids, chemical and molecular families, each held to a closed form or a published result, for the gallery's §15 |
| 2026-11-13 | [Turbulence, and Systems of Different Kinds Evolving Together](2026-11-13-turbulence-and-co-evolution/README.md) | Four case studies of the Dynamics Lab: a cascade of turbulence in a shell model, with what is exact of it held and what is measured given with its error; a coupling written as a term of an action against a wire one way; a fluid, its chemistry and a species evolving together; and behaviours coupled unequally, where the one that listens less leads |
| 2026-11-16 | [Population Dynamics: Melbourne and Lagos as Fields, 1975 to 2020](2026-11-16-population-dynamics/README.md) | A city's people read as a field whose laws are learned as a fluid's (growth, spread, crowding, drift) on GHS-POP's 1 km grid: neither city holds a Fickian spread; in Melbourne the record's modes place the change best (+0.87), in Lagos only a drift outward along the settled landscape beats uniform growth (+0.09); Gompertz's law fits Lagos's slowing total to 0.6% |
| 2026-11-18 | [Needs in the City of Melbourne, Searched by Evolution](2026-11-18-needs-in-melbourne/README.md) | Statements of need evolved on half of the areas, admitted through a reusable holdout, confirmed once each on the areas never seen: in ten generations (1.8 s) 537 judged, 55 admitted, 28 confirmed by e-LOND; young people on low incomes around the universities, unpaid care given by older people in settled areas, and care needed most where homes for the aged are likely; every strategy of survival compared |
| 2026-11-16 | [Evidence in Space and Time: Rats in the East Village and the Lower East Side, 2024](2026-11-16-evidence-in-space-and-time/README.md) | The Urban Studio's evidence plug-in on New York City's rodent inspections and complaints: a resident's channel counted (a complaint 6.8 times as likely where rats are found), 399 claims weighed with repeated reports counted once (80 established, 3 refuted), 37 surveys worth buying within a budget, and the conclusions held against the quarter after (Brier 0.234 against the prior's 0.249; overconfident at the ends) |
| 2026-11-26 | [The Grammar of Melbourne's Event Spacetime](2026-11-26-event-grammar/README.md) | A district's event complex read as a foam whose words are its events' stars, its grammar learned and priced prequentially, year by year: the censuses change nothing of the topology and the permits write χ; the surroundings tell almost nothing of what an event does, and a regime in force saves 7% of the code; every birth gives each neighbour one interface; the segments of each named street share its permits |
| 2026-12-03 | [A Grammar of Molecules Whose Letters Are Simplices](2026-12-03-grammar-of-molecules/README.md) | QM9, ZINC250k and MOSES read as words of simplices glued along faces: the treewidth census and its residue, a ladder of contexts priced in bits held out, generation, eight properties of QM9 read over a derivation's parts, and an oriented reading that separates every configuration of ZINC250k ([ADR 0208](../../development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md)) |
| 2026-12-04 | [The Regimes of a Norm, Produced by a Model and Named by Its Record](2026-12-04-norms-as-constraints/README.md) | The regimes of the author's three-register formalism (a custom and a tacit norm, crystallisation, a dead letter, capture, a zombie, internalisation, interpretive capture and attuned rewriting, contestation, manifestation at constant conduct) produced in nomos's model of formation and each named by the profile from its run's record alone; the exact chain's resistances reversed by a valued carrier (ADR 0210, proposed) |
| 2026-12-04 | [Scrutiny of an Invented Act: Readings, Regimes and Results in Spaces Without Distance](2026-12-04-scrutiny-of-a-law/README.md) | An invented relief on tips and six variants scrutinised under every admissible reading and every regime conduct settles to, judged by seven criteria in their own spaces (amounts, shares, subsets, partitions, a ladder, Pareto's order): standings, pivots, history, the frontier and covers, loopholes by counterfactual closing; the declared choices varied; enforcement swamped where penalty × capacity is small, an independent integration agreeing in 60 of 60 cells (ADR 0211, proposed) |
| 2026-12-05 | [A Corpus of Language in Place and Relation, Read in Its Three Registers](2026-12-05-language-in-place-and-relation/README.md) | Glossotheca's Melbourne template (the City's public art and the Census, real; residents, sayings and a made language, invented): relations read holding, contested and ended; a conversation shown to a family in winter alone; the City's 93 inscriptions saying no language, so that every language's visibility is undetermined; Mandarin's share turning, which Abrams and Strogatz's model cannot; the relational event model recovering its process, and on a record drawn sender first keeping inertia and losing nearness (0.12 for 1.5) where the receiver-choice model keeps it (ADR 0215, proposed) |
| 2026-12-06 | [Brunel's Network on a Machine of 64 Cores: Exact at Two Levels, Packed Against Spread, and Where Its Energy Goes](2026-12-06-neuromorphic-machines/README.md) | 2,500 neurons deployed on reference-1 and run at the machine's two levels, which agree spike for spike and action for action in every partition. Spread over 64 cores each step is 2.6 times faster for 1.8% more energy than packed into 20. In biological real time 91% of the energy is idle residence, and packing with empty cores gated off halves it. Periodic ticks are exact while every core's backlog stays within the least delay. Every coefficient is of grade C, and the core's leakage is the first worth calibrating (ADR 0216, proposed) |
| 2026-12-11 | [From the Primitive to the Wall Plug: Energy Accounts of Every Substrate and the Factors of Their Verdicts](2026-12-11-from-the-primitive-to-the-wall-plug/README.md) | Every substrate's verified result booked from its primitive to the wall plug, and the factors on which each verdict turns: the record behind the technical note of ADR 0223 and ADR 0224 |
| 2026-12-15 | [Planets Crossing Their Stars: Sixty-Five Stars Searched Without Being Told](2026-12-15-planets-crossing-their-stars/README.md) | Kepler's light of stars chosen by a rule after the search was fixed, in three trials: every planet the archive confirms on twenty stars found and passed; the eclipses of pairs of stars refused but two that look like transits; parts of swinging stars' light passed by two faults, each mended between trials and refused in the next; what the search misses on Kepler-10's own light, and six planets found blind out to 385 days |

The first experiments are case studies of the search foundation heuresis ([ADR 0073](../../development/decisions/0073-the-search-foundation-heuresis.md)): what its algorithms do, how they compare, and what they find on real problems of the domains. The next are the urban-science domain's agent-based models ([ADR 0075](../../development/decisions/0075-agents-in-the-city.md)).
