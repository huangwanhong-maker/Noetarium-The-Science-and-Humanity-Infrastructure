# 0224. Hardware and its Surroundings: a Verified Result Booked Device by Device, and the Work Renamed the Emerging Computing Workbench

- **Status:** Proposed, built at the user's request (2026-12-11); it awaits the user's review.
- **Date:** 2026-12-11
- **Decided by:** Claude, at the user's request.
  - **The question.** On reading [ADR 0223](0223-energeia-the-energy-of-a-verified-result.md), the user asked:

    > "I wonder how you calculate energy, according to hardware differernces, energy consume by specfic hardware may differs. Like communication, observation etc's overheads. Oh! We only calculate approx. ideal computational primitives' energy consumptions?"

    Claude answered that communication is booked at memory and I/O and observation at readout. Hardware entered only as declared figures in one generic formula a stage, 2,057 of the 2,060 figures of grade C.
  - **The request:**

    > "Yes, i think we should make it more generalize and extensible~ So we can begin implement this, so that can even model hardware and surrounded devices, env etc's factors. And I think the name of the application should be change. It currently seems about energy, which is too broad, it is about emerging computing, with energy-profiling simulation equiped."

    Asked to choose a name, the user chose *Emerging Computing Workbench*.
  - **How it was done.** Claude wrote the formalism, the models, the account and its checks in the domain, the composition at the API, the drawings and the work's view. Two implementers wrote the two catalogues of devices from Claude's brief. Claude read their sources in samples, booked every preset, and wrote the example systems.
  - **Open to revision.** The kinds and their models; every figure of the catalogues; the examples; and the questions in §6.
- **Relates to:**
  - [ADR 0223](0223-energeia-the-energy-of-a-verified-result.md), the eleven-stage account this record generalises, and the work it renames;
  - [ADR 0216](0216-machines-that-compute-with-spikes.md), whose computer-engineering domain prices digital machines by coefficients with grades (§5, §6).

## 1. Context

ADR 0223's `computer::overheads` books a verified result in eleven stages from a profile: 38 parameters, one formula a stage. A converter is a figure of merit and a number of bits; a refrigerator is Carnot's factor at a declared fraction; the room is one temperature. What a real computer has around its substrate cannot be said in it:

- several converters and links;
- a laser with its own cooler;
- a mount that is heated in winter and cooled in summer;
- a pulse tube that runs whatever its load;
- supplies in a chain;
- a figure that drifts with temperature.

Nor can a change of hardware be asked of the account except by editing a profile's numbers. The user asked for the hardware, the devices about it and its environment to be modelled, and for the work to be named for what it is about.

## 2. Decision

### 2.1 A Computer as a System of Devices

The domain's `computer/hardware/system.hpp` declares a system S = (E, Z, D, φ, ζ, σ, ρ):

- **E, the environment:** its conditions, such as the ambient temperature and the facility's PUE, or any condition a law reads.
- **Z, the thermal zones:** each held at a temperature or following the ambient.
- **D, the devices:** each of a kind whose model computes its energy from its parameters.
- **φ, the supply** that feeds each device, through a chain to the wall.
- **ζ, the zone** each device dissipates into.
- **σ, the stage** each device books to, one of ADR 0223's eleven.
- **ρ, the roles:**
  - a source supplies a core;
  - a refrigerator cools one zone and rejects to another;
  - a drive of role `run` carries the power the run delivers into the medium.

Every parameter is a quantity: an interval with a grade (A, B or C) and a source. A quantity may carry a law (exponential, linear or Arrhenius) that moves it with a condition or with its zone's temperature. Examples are a leakage doubling every ten kelvin, or a laser's efficiency falling as its zone warms.

### 2.2 Eighteen Kinds, Each a Model

`models.hpp` holds eighteen kinds:

- core, converter, transducer and detector;
- memory and link;
- source, drive, pump and heater;
- refrigerator and controller;
- consumable, verifier and fabrication;
- supply, standby and generic.

Each kind declares its inputs with their units, admissible ranges and the direction in which each moves its energy. It computes four things: the energy a device draws per verified result, its draw while the system waits, its embodied energy, and the heat it leaves in its zone.

A refrigerator lifts the heat arriving in its zone by one of three rules:

- Carnot's factor at a declared fraction;
- a specific power;
- a constant input power with a capacity, a load beyond the capacity named as a fault.

A heater holds its zone above the ambient. A converter's role says whether it encodes or reads out.

A model owes three obligations:

- **M1:** it is monotone in every input in its declared direction;
- **M2:** it branches on what is declared, never on values;
- **M3:** it reads every input through the account's reader.

A new kind is a new model registered; a new device of a known kind is data.

### 2.3 The Account: Exact, or an Enclosure with its Attained Interval

`account.hpp` evaluates the devices in this order:

1. the cores;
2. the ordinary devices;
3. the sources, which read the cores they supply;
4. the refrigerators, in an order in which a stage rejecting into a colder stage's zone comes first.

Supplies' losses are booked with each device they feed. The PUE multiplies what is electrical. A first pass at the midpoints records every use of every variable with its direction. The theory note's §1.8 states three results:

- **Proposition 2.** With no variable used in both directions, the total is exact at two corners. Proposition 1 is its case of one device a stage. Otherwise the mixed variables' box is cut into cells (4,096 by default). The total is an enclosure, with the interval actually attained inside it, and the account says so and names the mixed variables. The ambient is the usual one, read falling by a heater and rising by a refrigerator.
- **Proposition 3.** Every profile translates into a system whose account is its own, stage by stage (`from_profile`).
- **Cascades compose as Carnot's factors do.**

Two rules were added while building (§4.3):

- the run's delivered power is booked once, at the drive of role `run`;
- a zone held below the ambient, into which heat arrives and that no refrigerator cools, is named as a fault.

Stages, floors, the tornado, utilisation and verdicts are ADR 0223's. `sweep` holds one variable at each value in turn.

### 2.4 Catalogues and Examples as the Domain's Data

`domains/physical-computing/devices/` (`noetarium.devices/1`) holds 125 presets in two catalogues:

- **Electronics:** converters, detectors, transducers, memories, links, controllers, supplies, Horowitz's digital operations.
- **Thermal and mechanical:** refrigerators from a laser's cooler to dilution units, heaters, sources, drives, pumps, consumables, fabrication.

Of their 249 figures, 164 are of grade B, from a datasheet or a published measurement with its page or section, and 85 of grade C, each with its reason.

`systems/` (`noetarium.hardware/1`) holds three examples, each naming the profile it opens into devices:

- the interferometer mesh on a bench;
- a superconducting processor in a dilution refrigerator;
- a BZ reservoir in an incubator.

`devices/README.md` and `systems/README.md` describe them.

### 2.5 At the API, in the Drawings and in the Work

- **The API.** `science/physical_computing/hardware.hpp` reads and writes systems and accounts as JSON. Systems are accepted wherever profiles are: in a run's account, in the account alone, and as a baseline. The ledger answers `kinds`, `translate` and `sweep`. `science.physical_computing` resolves presets and overrides, so that no engine reads a file.
- **The drawings.** The visualization layer's `energy/hardware.js` draws a system zone by zone: each device a card with its energy in words, supplies tied by dashed lines beneath the cards, and each refrigerator's heat carried to the zone it rejects into. It also draws a sweep with its enclosure and attained band.
- **The work.** Energeia is renamed the *Emerging Computing Workbench* (`applications/emerging-computing-workbench`, port 9270), at the user's word. Its cache moved with it. Its sixth view, Hardware, books a run's result on a system: the run's profile translated into devices, or an example system that opens it.
  - A device chosen in the drawing shows its figures. Each figure may be changed or removed, another declared, and the ledger asked again with the run's workload.
  - Any figure, the ambient first, may be swept.
  - New routes: `GET /api/kinds`, `/api/devices` and `/api/systems`, and `POST /api/translate` and `/api/sweep`. `run` and `account` take a system.

## 3. Alternatives Considered

- **More keys in a profile.** Rejected: every new device would be a new key and formula in the ledger, and two of one kind (two ADCs, two coolers) could not be said.
- **Bounds by global optimisation over the box.** Rejected: the account would no longer say whether its interval is exact. Monotone models give exactness wherever no variable is mixed, and an enclosure that converges where one is.
- **A transient thermal simulation of the zones.** Deferred: a verified result's energy needs the heat that arrives and the work of lifting it, not the zones' transients. A transient model would be a model of a kind, not a change to the account (§4.4).
- **Devices from the computer-engineering domain's tables.** Not now: its coefficients price a digital machine's actions event by event, and physical computing does not declare it (§6).

## 4. Consequences

### 4.1 Checks

- **`check_hardware` (63)** in the domain:
  - every kind against a case worked by hand;
  - a cryostat's two ideal stages costing one ideal stage;
  - capacity and an uncooled cold zone as faults;
  - drives carrying the run's power once;
  - laws;
  - Proposition 2 on random systems at every corner;
  - an enclosure converging as its cells shrink;
  - 300 random profiles translated stage by stage;
  - nine refusals.
- **`check_overheads` (59)**, unchanged.
- **The API's `check_physical_computing.py`** (36, from 15):
  - a system worked by hand, at 4 K behind a refrigerator, swept over the ambient against its closed form;
  - a thermostat beside a refrigerator as an enclosure naming the ambient;
  - every profile of the domain translated, its account compared at both ends of every stage;
  - a run and a baseline given as systems;
  - refusals;
  - every preset booked;
  - every example system booked with no fault.
- **The visualization layer's `energy-checks.mjs`** (32, from 25), run in a page.
- **The work's `check_workbench.py`** (1,339, from 1,316). It adds the kinds, presets and examples served; a profile's translation booking what the profile books; each example run in its substrate's place; a device's figure changed and one out of range refused; a sweep whose every point lies within its enclosure; and refusals.
- **`tests/drive.py`** (23 steps, not in the suite) walks the Hardware view by day and by night.

### 4.2 What the Examples Show

Each example was run on its experiment at its defaults.

- **The interferometer mesh on its bench** costs 3.81 nJ to 23.8 nJ a result, against its profile's 137 pJ to 4.3 nJ.
  - The FPGA that sequences it costs most, then the RF DAC and the laser's cooler; the primitive is 1.6 × 10⁻⁶ to 1.5 × 10⁻⁵ of the whole.
  - The mount's thermostat and cooler read the ambient both ways, so the account is an enclosure.
  - At the core alone the mesh is superior to its digital baseline; with every device, undecided.
- **The superconducting processor in its dilution refrigerator** costs 57.8 MJ to 1.11 GJ a result, exactly, against its profile's 89.4 MJ to 1.17 GJ.
  - The pulse tube is the largest device, about 230 MJ at the midpoints; the primitive is under 10⁻¹² of the whole.
  - The profile left control and embodied energy missing; the system books them, and only consumables remain missing.
- **The BZ reservoir in its incubator** costs 53.2 J to 859 J, exactly, against its profile's 0.032 J to 128 J.
  - The incubator's heater costs most, then the camera and the host.

On these three, the system's high end is 0.95 to 6.7 times its profile's, and its low end 0.65 to about 1,700 times. In each, the devices that decide are never the primitive.

### 4.3 Found while Building

- Two drives each booked the run's delivered power. The run's power is now booked once, at the drive of role `run`.
- A zone held cold with no refrigerator booked nothing for its cooling, silently. It is now a fault.
- A device's note was shown as its stage's reason for booking nought. It is now taken only from a device that books nought.
- The example of the dilution refrigerator named its experiment where the others name their profile. A system now names the profile it opens, which the page matches.
- The API's hand-worked workload read 64 bits in each of its readings, whose k_B T / C floor is about 10²⁰ J. Every readout fell below it, and the engine rightly said so. The workload now reads 8 bits a reading.
- The longer motto and a sixth tab made the header wider than the window. Its min-content width widened the whole page to 1,640 px, because the page's grid columns were not bounded below. They now are.
- The page's static check of elements read only `index.html`, so it would have failed on `run-error`, which the bench's own markup draws. It now reads the modules as well.

### 4.4 Not Built

- Transient thermal models of the zones, and heat exchanged between zones by conduction.
- Correlations between figures beyond what the system ties.
- Systems for the other sixteen families, and for the digital baselines.
- Editing a system's devices and zones on the page, beyond its figures.
- Devices measured here (grade A).
- Swarms.

### 4.5 Provisional

- The eighteen kinds, their inputs and their stages.
- The schemas `noetarium.hardware/1` and `noetarium.devices/1`.
- The number of cells.
- Every figure of grade C.
- The work's colour and port.

## 5. Placement in the Order

- **Foundations.** None changed. The graded interval and its arithmetic is general (computer-engineering's `energy` has its own), and is a candidate for a foundation (§6).
- **The domain.** `computer/hardware/`, beside `overheads.hpp`, which it leaves as it was; the catalogues and examples are the domain's data.
- **Above the domain.** The JSON and engines are the API's; the drawings the visualization layer's; the Hardware view the work's.

## 6. Questions for the User

1. The name *Emerging Computing Workbench* was chosen; its colour and port remain provisional.
2. Whether graded intervals (a value's interval, grade, source and law, with the arithmetic that keeps exactness) should move to a foundation, so that physical computing and computer engineering share them.
3. Whether physical computing should declare computer-engineering, so that a substrate's converters and controllers can be priced by that domain's machines and tables. Both stand at height 0, so a bridge may be the right place.
4. Whether the eleven stages, now booked from devices, should become the domain's convention for every claim of energy (ADR 0223, question 2).
5. Which devices to measure first, and whether systems should be editable on the page device by device.
