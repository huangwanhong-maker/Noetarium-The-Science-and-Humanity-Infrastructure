# Spiking Networks Carried onto Machines

*Status: draft (2026-12-06), with [ADR 0216](../../../development/decisions/0216-machines-that-compute-with-spikes.md). Activity: learning and use.*

This note states what the bridge does to a network when it deploys it. It proves the facts about the mapping that the checks rely on, and says why a network on a machine is compared with its meaning by statistics and not spike by spike. The machine's own levels and its energy are in the computer-engineering domain's note, [machines-levels-and-energy.md](../../computer-engineering/theory/machines-levels-and-energy.md).

## 1. Three Descriptions of One Network

- **L0, the meaning:** the network as neuroscience states it. Leaky integrate-and-fire neurons with delta synapses, integrated by snn's exact propagator in double precision, with a Poisson drive drawn from calx's streams.
- **L1, the functional machine:** the same graph lowered to the machine's fixed point (§2), stepped by the machine's timestep semantics, with its own counter-based generator for the drive.
- **L2, the machine of transactions:** L1's arithmetic carried by cores, routers and a barrier on calx's discrete-event kernel.

L1 = L2 exactly. This is Proposition 3.4 of the domain's note, checked on every deployment of the bridge's checks. L0 ≈ L1 holds only statistically (§4).

## 2. Lowering

**Definition 2.1.** Voltages are carried in millivolts above the resting potential, so that E_L = 0, in s8.12: steps of 2⁻¹² mV over ±256 mV. The pieces are lowered as follows.

- The decay α = exp(−dt/τ) goes to u0.16.
- A weight w goes to the machine's weight format (s3.12 on reference-1), nearest-even.
- A delay goes to round(delay/dt) steps in [1, D − 1].
- A drive of rate ν goes to the machine's Poisson table at λ = ν dt, its weight to the accumulator's format.
- The refractory period goes to round(t_ref/dt) steps in as few bits as hold it.

Every rounding is reported as its worst relative error, and every value clamped into its format is counted.

**Proposition 2.2.** Nearest-even rounding of x > 0 to n fraction bits has relative error at most 2^{−n−1}/x. Hence:

- the decay's relative error is at most 2⁻¹⁷/α;
- Brunel's J = 0.1 mV, which is 409.6 units, becomes 410, an error of 0.4/409.6 ≈ 0.098%;
- −gJ = −0.5 mV is exactly −2048 units.

*Proof.* The rounding error is at most half a unit, 2^{−n−1}. ∎

*Remark.* The program updates v ← α v + a and rounds once per step. The error committed in a step is at most half a unit, 2⁻¹³ mV, plus |v| times α's error. The bound grows with time while the neuron does not fire, and is reset when it does. This holds for one neuron; §4 says why it says nothing about the network.

## 3. Mapping

**Definition 3.1.** A network with neurons V and synapses E ⊆ V × V is mapped in two stages.

1. **Partition.** The neurons are divided among k cores by a map part: V → {0, …, k − 1}, found by calx's partitioner. It works on the hypergraph with one vertex per neuron, weighing (1, in-degree) against each core's (neurons, synapse words), and one net {i} ∪ targets(i) per neuron with targets.
2. **Placement.** The parts are placed on the mesh by an injection π, found by calx's quadratic assignment. The flow is F(p, q) = |{i : part(i) = p, some target of i in q}|, for p ≠ q, and the distance D is the mesh's Manhattan distance.

For neuron i, let T_i = part(targets(i)) ∖ {part(i)} be the other cores its spike must reach.

**Proposition 3.2.** The partition's connectivity Σ_i (λ_i − 1) is Σ_i |T_i|: the packets launched if every spike were sent once to each other core it reaches.

*Proof.* λ_i = |{part(i)} ∪ part(targets(i))| = 1 + |T_i|. ∎

**Proposition 3.3.** The quadratic assignment's cost Σ_{p ≠ q} F(p, q) D(π(p), π(q)) is the number of links those packets traverse under shortest routing:

U = Σ_i Σ_{q ∈ T_i} D(π(part(i)), π(q)).

The links of the XY multicast trees actually written satisfy

L = Σ_i |⋃_{q ∈ T_i} XY(π(part(i)), π(q))| ≤ U.

*Proof.* Group the terms of U by (part(i), q). Each source i with part(i) = p and q ∈ T_i contributes D(π(p), π(q)), and F(p, q) counts exactly those sources. A union of paths has at most the sum of their lengths in links, and an XY route is a shortest path. ∎

*Caveat.* The quadratic assignment therefore minimises an upper bound on the traffic of tree multicast, not that traffic itself. Its Gilmore–Lawler bound is a bound on U, not on L. The checks report U, L and the bound side by side (survey part 4, §4.7).

**Remark 3.4 (packing and spreading).** The connectivity cost alone rewards putting every neuron in as few cores as can hold it:

- a network that fits in m cores of k has λ_i ≤ m for every neuron;
- spreading it over all k cores makes λ_i approach min(k, |targets(i)|).

Packing therefore minimises traffic and the energy of routing. But it leaves most cores idle and serialises each step's work in the few that are busy. The deployment's option `capacity` takes a share of each core instead, trading traffic for parallelism within a step. The experiment of 2026-12-06 measures the trade on reference-1.

## 4. Why the Comparison with the Meaning Is Statistical

A balanced network of integrate-and-fire neurons is chaotic. Two runs whose initial states differ in the last bit part after a few spikes, with a positive Lyapunov exponent in the network's state (Monteforte and Wolf 2010; London et al. 2010).

The machine's arithmetic differs from L0's in every step (§2). Its drive is a different realisation of the same Poisson law: the machine's generator, not snn's streams. So L1 and L0 are two realisations of one stochastic system, and only their statistics can agree.

The bridge compares them in two ways.

- **Mean-driven, regular regime** (Brunel's J at reduced scale; coefficient of variation about 0.13). A single realisation's rates and coefficients of variation are stable, and one pair is compared within tolerances: rates within 3%, CVs within 0.05.
- **Irregular, partly synchronous regime** (J scaled to keep C_E J). One realisation of the reference differs from another by several hertz. Six realisations at each level are compared by Welch's t on each population's rate and mean CV, requiring |t| < 3.

*Caveat.* The second comparison is a test without stated power: agreement within it does not bound the difference. A test with a declared smallest difference of interest and its power is survey part 4's recommendation, and is not written.

## 5. References

- Brunel, N. (2000). Dynamics of sparsely connected networks of excitatory and inhibitory spiking neurons. *J. Comput. Neurosci.* 8, 183–208.
- Çatalyürek, Ü. V., and Aykanat, C. (1999). Hypergraph-partitioning-based decomposition for parallel sparse-matrix vector multiplication. *IEEE Trans. Parallel Distrib. Syst.* 10, 673–693.
- London, M., Roth, A., Beeren, L., Häusser, M., and Latham, P. E. (2010). Sensitivity to perturbations in vivo implies high noise and suggests rate coding in cortex. *Nature* 466, 123–127.
- Monteforte, M., and Wolf, F. (2010). Dynamical entropy production in spiking neuron networks in the balanced state. *Phys. Rev. Lett.* 105, 268104.
- Rotter, S., and Diesmann, M. (1999). Exact digital simulation of time-invariant linear systems with applications to neuronal modeling. *Biol. Cybern.* 81, 381–402.
