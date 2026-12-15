# From the Primitive to the Wall Plug: Energy Accounts of Every Substrate and the Factors of Their Verdicts

- **Status:** draft (2026-12-11 to 2026-12-12), awaiting the user's review; committed at the user's word on 2026-12-15.
- **Activity:** research.
- **Decisions:** [ADR 0218](../../../development/decisions/0218-a-simulator-for-every-family.md), [ADR 0223](../../../development/decisions/0223-energeia-the-energy-of-a-verified-result.md) and [ADR 0224](../../../development/decisions/0224-hardware-and-its-surroundings.md) (all proposed).
- **Theory:** [domains/physical-computing/theory/physical-computation.md](../../../domains/physical-computing/theory/physical-computation.md), §1.7 (the account) and §1.8 (hardware).
- **Work:** the Emerging Computing Workbench ([applications/emerging-computing-workbench](../../../applications/emerging-computing-workbench/)).
- **Note:** [docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug](../../../docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug/README.md), *Technical Note: Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View*.

## 1. Scope

Every simulator of the physical-computing domain is an experiment with an account of one verified result in eleven stages
and a verdict against a matched digital baseline. The record covers:

1. **The claims.** The outcome of the claims of the texts the simulators test, when their models are run.
2. **The primitive.** The primitive's share of a verified result's energy, and the largest stage of each account.
3. **The verdicts.** The movement of verdicts from the core alone to the wall plug.
4. **Hardware.** The cost of a run on the devices that carry it, in their zones and environment.
5. **The factors of the verdicts.** The baseline's precision, a better or a hard-wired baseline, utilisation, point
   estimates, a single measurement, and the baseline's algorithm.
6. **Size and chance.** The verdicts and the runs' own correctness as problems grow, and the reservoirs' outcomes over
   seeds.
7. **One task on three substrates.** One product of a matrix on three substrates, and the comparison of two accounts that
   share figures.
8. **Accuracy.** The error of the mesh's and the crossbar's realised product with their own errors switched on, and the
   crossbar's verdicts at matched accuracy.
9. **Reservoirs over size and under noise.** The gain of every reservoir with a size as it grows, and of every reservoir
   with a declared noise of observation as that noise rises.

## 2. Material

All of it is the domain's own: the 134 experiments in eighteen families, their declared profiles (almost every figure of
grade C), the two digital baselines (Horowitz's 45 nm figures in fp32 and int8), the catalogues of 125 devices and the three
example systems. The further studies declare four scenarios of their own, each said to be declared in `further.py`:
a hard-wired circuit at 45 nm, a digital annealer at the substrate's own odds, the delay line that beat a reservoir, and
baselines made cheaper by stated factors. Nothing is measured.

## 3. Method

- `run.py` runs every experiment once at its defaults, books its account against its matched baseline with its utilisation
  curve and tornado, books the three example systems device by device beside their profiles' accounts, and sweeps the
  ambient temperature of two of them. It writes `results/accounts.json`, `results/systems.json` and `results/meta.json`.
- `further.py` books the saved workloads again through the ledger with figures changed (studies of the baseline, utilisation,
  midpoints and single measurements), runs the experiments with a size over it, runs every reservoir over twenty seeds, carries one product of a matrix onto
  three substrates, comparing them with the figures they declare alike taken as one, switches the mesh's and the crossbar's
  own errors on (`errors_on`, `matched_accuracy`), runs the reservoirs over their sizes and their noise of observation
  (`reservoir_sizes`, `reservoir_noise`), and keeps one run of each family for the gallery (`trajectories`). It writes `results/further.json`;
  `further.py --only <study>` runs one study and merges it into that file.
- The note's `values.py` reads these files, writes every number the note reports, and asserts what the note says about them
  in words; `figures.py` draws its figures from the same files.

```
python3 research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/run.py
python3 research/experiments/2026-12-11-from-the-primitive-to-the-wall-plug/further.py
sh docs/reports/2026-12-11-from-the-primitive-to-the-wall-plug/build.sh
```

## 4. Results

The note reports them, every number written by its `values.py`; its sections 7 to 12 hold them. In brief, as of the run of
2026-12-12:

- **The claims.** 371 claims tested: 246 hold, 122 fail, 3 undecided. Of 7 reservoirs set NARMA10, one (the analogue
  reservoir, at one bias) beats both its linear twin and a delay line, by 1.04, and does so on all twenty seeds.
- **The primitive.** Under a hundredth of a verified result in 51 of 92 accounts that book it; the standby between results
  and the controller are most often the largest stage.
- **The verdicts.** Of 24 substrates superior at the core, 10 stay superior at the wall plug (14 are superior there in all),
  and only the interferometer mesh's verdict rests on a complete account.
- **The baseline's anatomy.** The processor's arithmetic is at most 13.4% of its own account (fp32; 0.83% in int8, and the
  median); its standby leads all 112. Swapping fp32 for int8 moves no verdict; the arithmetic 1,000 times cheaper moves none.
- **A better processor, a circuit.** The whole baseline made 3, 10, 30, 100 and 1,000 times cheaper leaves 12, 6, 4, 1 and 0
  superior verdicts: each superior verdict's headroom is the low end of its ratio. Against a hard-wired circuit (declared,
  grade C) none is superior: the 14 become undecided and 8 undecided become inferior.
- **Utilisation.** Superior verdicts run from 12 (substrate used 1% of the time, baseline always busy) to 21 (baseline used 1%);
  the baseline's utilisation moves the count by up to 9, the substrate's by at most 2.
- **Point estimates.** Every figure at its midpoint gives 22 superior and 90 inferior: 8 of the 18 undecided would be claimed.
- **One measurement.** No single figure overturns a decided verdict. Of the 18 undecided, 16 could be decided by one
  measurement depending on its value, 2 by none, and none whatever it found. The baseline's utilisation narrows the ratio
  most in 70 of 112.
- **The baseline's algorithm.** Against a digital annealer at its own odds the oscillator Ising machine stays superior at
  every size (low end at least 7.1). Against the delay line that beat them, the spin reservoir becomes undecided and the
  photonic delay and elastic reservoirs inferior.
- **Size.** Advantages that grow as converters are shared, the accuracy not held fixed (the crossbar's error 1.4% to 5.6%, its
  converter's rounding at a worst-case full scale, the wires adding at most 0.06%; the mesh's reported fidelity, 0.977 to
  0.479, is its insertion loss alone, since its fabrication errors are zero by default), and the pre-ADC optics with the frame; ch. 33's window, superior to width 256 and
  inferior from 1,024 against its upper edge of 559; the p-bits' advantage fading (15.2 to 7.03) as each update reads a
  longer row; ratios following an exponential baseline (the oscillators against exhaustive search; the quantum reservoir,
  inferior from 2 to 6 qubits, growing about 4 a qubit); and ratios that do not move (the delay reservoir; the diffractive
  network once its lit pixels stop growing).
- **Seeds.** On 13 of 14 reservoir tasks the outcome is the same on every seed, and on every task the default seed's outcome
  is the majority's; the BZ reservoir's one win in twenty is by a factor of 1.0006. Two NARMA10 streams diverged.
- **One task on three substrates.** An N × N product on the interferometer mesh, the memristive crossbar and ch. 33's lossy
  product, N from 4 to 32, each against the int8 processor doing the same real product: superior on each from N = 8 (the
  mesh undecided at 4). Against one another, with the figures two profiles declare alike taken as one (exact by the note's
  Proposition 13.1, held at 72 random interior points), every pair is undecided at every size; tying narrows each ratio by
  0.4 to 0.9 decades. The mesh's range moves toward its being the dearer as N grows; no single figure could show it the
  cheaper. At their defaults their accuracies are not alike: the mesh's fidelity (0.912 to 0.479) is its loss alone, the
  crossbar's error (1.4% to 6.0%) its converter's rounding, the lossy product's 6.2 bits a budget of photons.
- **Accuracy with the errors switched on.** The mesh's relative error grows as c(N) σ √N, with c from 2.06 to 2.39 over
  σ ≤ 0.02 and N from 4 to 32, within 4% of the first-order law c(N) = √(2(3N − 2)/N) derived from its structure (2.24 at
  N = 4, 2.42 at 32); to hold 2⁻⁶ it needs σ ≤ 0.0033 at N = 4 and 0.0012 at 32. The crossbar's error is 1.4% to 4.4% with no
  spread and 22% to 34% at a spread of 0.2. Booked at the least width of converter that holds 2⁻⁶ (8 bits at N = 4, 12 at 64),
  the crossbar stays superior at every side; at 2⁻⁸ it is undecided at N = 4 and 8, superior at 16, and out of reach at 32
  and 64 within 12 bits.
- **Reservoirs over size.** Of 8 reservoirs at five sizes on five seeds, 6 tasks end with a gain above 1 at the largest size:
  the photonic loop rises from 0.73 at 25 nodes to 1.10 at 200, the quantum reservoir from 0.83 at 2 qubits to 1.74 at 6, the
  microcosm on NARMA2 from 0.71 to 1.09; the analogue and channel reservoirs stay between 1.02 and 1.05; the BZ reservoir,
  the spin oscillators and the elastic network stay below 1, the elastic network falling from 0.98 to 0.57 as its delay line
  of N taps improves.
- **Reservoirs under noise.** Every gain above 1 falls below 1 at the smallest noise studied: the microcosm on NARMA2 from
  1.08 to 0.73 at 1%, on the square from 1.10 to 0.97, the quantum reservoir from 1.26 with exact expectations to 0.84 at
  10⁴ shots; the photonic loop falls from 0.88 to 0.42. The note proves that noise of observation never improves the best
  linear readout.
- **Found in the study's own program.** A first rebooking dropped each experiment's rule for repetitions and moved the
  magnetic memory cell's verdict; `further.py` now reproduces all 112 saved comparisons exactly before it changes anything.

## 5. Limits

Every profile's figures are declared, most of grade C; the baselines are one core at 45 nm in two precisions, and the
scenarios of the further studies are declared in the same way. The simulators are models: a superior verdict says that, on
the declared figures, the model's run costs less than the baseline's, not that a device does.
