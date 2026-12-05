# Neuromorphic Computing

*Status: draft (2026-12-06). Proposed by [ADR 0216](../../development/decisions/0216-machines-that-compute-with-spikes.md), which awaits the user's review.*

This bridge carries spiking networks from their meaning in neuroscience onto the machines of the computer-engineering domain, and compares what the machine does with what the network means. It is a bridge at height 1 over [neuroscience](../neuroscience/) and [computer-engineering](../computer-engineering/README.md), written in C++ from the start.

## 1. Purpose

The user asked on 2026-12-06 for a simulator of hardware for spiking networks, with energy, onto which such networks can be deployed. What names a neuron and its network is neuroscience's, in its `snn`. What names a core, a router and a joule is computer engineering's. The deployment joins them and stands above both. Its design is §10 of the idea record [2026-12-06-neuromorphic-machines](../../development/ideas/2026-12-06-neuromorphic-machines.md). Its theory note, [theory/networks-on-machines.md](theory/networks-on-machines.md), proves what the mapping computes and says why the comparison with the meaning is statistical.

A deployment goes through five stages.

- **Lowered.** Voltages, weights, decays, delays and drives are rounded into the machine's formats, every rounding reported.
- **Partitioned.** Neurons are divided among cores by calx's partitioner, minimising the cores each spike reaches beyond its own, within each core's neurons and synapse words.
- **Placed.** The parts go onto the mesh by calx's quadratic assignment.
- **Routed.** Multicast tables are written from XY trees.
- **Admitted.** The image must pass the machine's claims.

It then runs at both levels of the machine, where the two agree spike for spike, and against the network's own run in snn, where they agree in their statistics.

## 2. Modules

| Module | Holds | Status |
|---|---|---|
| `networks` | A network as data: populations of LIF neurons with delta synapses, every synapse explicit, a Poisson drive, the time step. Brunel's network (model A) at any scale, its weights fixed or scaled to keep C_E J. Its run in snn (L0), on any number of threads with the same spikes. The statistics a deployment is compared by: each population's rate, mean coefficient of variation and Fano factor | draft: 6 checks |
| `deployment` | Lowering with every rounding and clamp reported. Mapping by calx's partitioner and quadratic assignment, with a share of each core when a network should be spread. The image written by computer engineering's builder and refused, with the reason, when it does not fit. The squares L1 = L2 and L0 ≈ L1 | draft: 11 checks |
| `recipes` | Networks of other kinds (current-based synapses, plasticity, structured connectivity), lowered by declared rules | planned |

## 3. Checks

`node domains/neuromorphic-computing/tests/run-tests.mjs` builds and runs 17 checks in 2 programs. Among them:

- **Brunel's network.**
  - Every neuron receives exactly C_E and C_I synapses, none from itself.
  - Its drive is η ν_thr C_E.
  - At scale 0.1 with Brunel's J, snn fires regularly at the mean-field theory's rate: 85.7 Hz against 85.8 Hz, CV 0.13.
  - With J scaled to 1 mV, it fires irregularly near that rate, in partial synchrony, which is reported.
- **Lowering.**
  - J = 0.1 mV becomes 410 units of 2⁻¹² mV, and −gJ exactly −2048.
  - The decay lies within half a unit of u0.16, and the delays are 15 steps.
  - Nothing is clamped.
- **Mapping.**
  - The partition is within capacity, and its connectivity Σ (λ − 1) equals the count of cores reached beyond each neuron's own.
  - The quadratic assignment's cost equals the unicast links and is above its bound.
  - The XY trees use fewer links.
  - On cores of 5,000 synapse words the deployment is refused, with its reason.
- **The exact square.** 2,000 steps of Brunel's network on a 4 × 4 machine give the same 21,194 spikes at L1 and at L2.
- **The statistical square.**
  - Regular regime: over one second, each population's rate is within 3% of snn's and its CV within 0.05.
  - Irregular regime: six realisations at each level agree by Welch's t (every |t| < 3, about 0.4 for rates and 1.1 for CVs).

## 4. Dependencies

- **Domains:**
  - neuroscience (`snn`: the LIF neuron with delta synapses, the Poisson input, the recorder, Brunel's mean-field theory);
  - computer-engineering (`description`, `neuromorphic`).
- **Foundations:**
  - calx (`optimisation`: partitioning and placement; `random`);
  - morphe, physis and symploke, beneath the two domains.

## 5. References

- Brunel, N. (2000). Dynamics of sparsely connected networks of excitatory and inhibitory spiking neurons. *J. Comput. Neurosci.* 8, 183–208.
- Çatalyürek, Ü. V., and Aykanat, C. (1999). Hypergraph-partitioning-based decomposition for parallel sparse-matrix vector multiplication. *IEEE Trans. Parallel Distrib. Syst.* 10, 673–693.
- Lin, C.-K., Wild, A., Chinya, G. N., et al. (2018). Mapping spiking neural networks onto a manycore neuromorphic architecture. *PLDI*, 78–89.
- Monteforte, M., and Wolf, F. (2010). Dynamical entropy production in spiking neuron networks in the balanced state. *Phys. Rev. Lett.* 105, 268104.
- Rhodes, O., et al. (2018). sPyNNaker: a software package for running PyNN simulations on SpiNNaker. *Front. Neurosci.* 12, 816.
