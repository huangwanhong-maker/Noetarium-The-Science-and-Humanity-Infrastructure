# Machines, Their Levels of Description and Their Energy

*Status: draft (2026-12-06), with [ADR 0216](../../../development/decisions/0216-machines-that-compute-with-spikes.md). Activity: learning and use.*

This note states what the computer-engineering domain computes and proves the facts its code relies on. The design it implements is the idea record [2026-12-06-neuromorphic-machines](../../../development/ideas/2026-12-06-neuromorphic-machines.md) (design §3–§9). The numbering of propositions P1–P10 follows the design's §13.

## 1. Fixed-Point Arithmetic

**Definition 1.1 (formats).** A format F = sQm.n or uQm.n is a set of raw integers:

- R(sQm.n) = {−2^{m+n}, …, 2^{m+n} − 1};
- R(uQm.n) = {0, …, 2^{m+n} − 1}.

Each raw value r denotes r·2^{−n}. The width is m + n, plus 1 for the sign.

**Definition 1.2 (rounding and overflow).** Let x be dyadic and F a format with n fraction bits. Write y = x·2ⁿ and q = ⌊y⌋.

- **Rounding:**
  - floor gives q;
  - toward zero gives q, or q + 1 when y < 0 and y ∉ ℤ;
  - nearest-even gives q + 1 when y − q > ½, or when y − q = ½ and q is odd, and q otherwise;
  - stochastic, with u uniform on {0, …, 2^s − 1} where s is the number of bits dropped, gives q + 1 when u < (y − q)·2^s, and q otherwise.
- **Overflow:** a rounded value outside R(F) is replaced, under *saturate*, by the nearest end of R(F); under *wrap*, by its residue modulo 2^width, read in two's complement when F is signed.

The code computes these on 128-bit integers and is held to morphe's exact rationals (the arithmetic check, and 3,000 random neuron programs in the neuromorphic check).

**Proposition 1.3.** Stochastic rounding is unbiased: E[round(y)] = y.

*Proof.* P(q + 1) = (y − q)2^s / 2^s = y − q, so E = q + (y − q) = y. ∎

**Proposition 1.4.** Addition with wrap is associative and commutative on R(F). Addition with saturation is commutative but not associative.

*Proof.* Wrap is addition in ℤ/2^w, an abelian group. For saturation, in s7 (R = [−128, 127]): (100 ⊕ 100) ⊕ (−100) = 127 − 100 = 27, but 100 ⊕ (100 ⊕ (−100)) = 100. ∎

*Remark.* Proposition 1.4 is why a machine's accumulators should wrap. The order in which deliveries arrive then cannot change any sum, and every non-associative operation (the program's saturation) is applied once per step to an order-free sum. Lava's bit-accurate Loihi model has this structure too, as survey part 4 reads it.

## 2. Neuron Programs

**Definition 2.1 (semantics).** A program is a sequence of assignments x_k ← e_k [ρ_k, ω_k]. An expression denotes an exact dyadic value; its number of fraction bits f(e) is fixed by the formats alone:

- f(a ± b) = max(f(a), f(b));
- f(a·b) = f(a) + f(b);
- f(a ≫ k) = f(a) + k and f(a ≪ k) = f(a);
- f(c ? a : b) = max(f(a), f(b));
- f(fit(e, F, …)) = n(F).

An assignment to a numeric register rounds by ρ_k and fits by ω_k (Definition 1.2). Assignments are sequential. Both arms of a choice are evaluated, as in a datapath, so the operations of one execution, and their costs, are fixed by the program's text.

**Definition 2.2 (interval analysis).** Each node e carries an interval [lo(e), hi(e)] of raw values at f(e):

- a register's format gives its range;
- sums and differences combine endpoints, after aligning them;
- a product takes the extremes of the four corner products;
- min, max and choices take hulls;
- fit and rand take their format's range;
- magnitudes are clamped at 2^124.

An assignment *rounds* when f(e) > n(F), or when the interval, aligned to n(F), is not contained in R(F).

**Proposition 2.3 (soundness).** Every value e takes in an execution lies in [lo(e), hi(e)]. Hence an assignment marked as not rounding never rounds and never overflows.

*Proof.* By induction on e. Each rule is the image of a product of intervals under a monotone or bilinear map, and the stated endpoints bound that image. Clamping only widens. If the aligned interval lies in R(F) and f(e) ≤ n(F), alignment is an exact shift and the value is representable. ∎

The check confirms this on 3,000 random programs: no assignment marked as not rounding ever overflowed.

## 3. The Machine at Two Levels

**Definition 3.1 (timestep semantics).** Let D be the number of slots in each neuron's ring.

- At step t a core updates each neuron i:
  1. it reads and clears slot t mod D;
  2. it adds the neuron's drive, K_{i,t} spikes of weight w, with K drawn from the counter-based generator keyed by (key_i, t);
  3. it runs the program;
  4. it writes the state back;
  5. it sends a spike under key_i if the neuron fired.
- A spike of step s reaching a synapse of delay d ∈ [1, D − 1] adds its weight into slot (s + d) mod D of its target, by the accumulator's overflow rule.

**Proposition 3.2 (slot safety).** During the update of step s + 1, no delivery of a step-(s + 1) spike writes the slot being read.

*Proof.* The slot written is (s + 1 + d) mod D, and the slot read is (s + 1) mod D. They are equal only when D divides d, and 1 ≤ d ≤ D − 1. ∎

This is why deliveries may proceed while a core updates, at L2, and why the admission refuses d = D.

**Proposition 3.3 (the barrier is a termination detector).** In quiescent mode the controller issues tick t + 1 only after every delivery of every step-t spike has been accumulated.

*Proof.*

1. Each core reports DONE(t, e_c): the number e_c of deliveries its step-t spikes will make. The sum E_t = Σ_c e_c, cumulated over all steps so far, is the number of deliveries ever announced.
2. Each core reports IDLE(r_c) whenever its engine is idle, with r_c the cumulative number of deliveries it has accepted. Every accepted delivery is complete when its engine is idle, because the engine is first in, first out.
3. Each core's reports travel on one channel, in order, so the controller's latest r_c never exceeds what that core has completed.
4. The controller releases tick t + 1 when every core has reported DONE(t) and Σ_c r_c = E_t.
5. Every spike up to step t has been announced: the cores' DONE(t) are all in, and no spike of step t + 1 exists before tick t + 1.
6. Each r_c counts deliveries actually accepted, so Σ_c r_c ≤ E_t, and equality means all of them are complete. ∎

**Proposition 3.4 (P5: the two levels agree).** Suppose the accumulators wrap, the barrier is quiescent, and the image is admitted. Then the machine of transactions (L2) emits the same spikes, step for step, as the functional machine (L1). Every core performs the same multiset of counted actions at both levels.

*Proof.* By induction on t, with the hypothesis that before update t every neuron's state, and every slot that update t and later updates read, is the same at both levels.

1. **No delivery is lost or duplicated.** Admission checks that each key's tree of table entries reaches exactly the cores holding a row for it, each once.
2. **Every delivery arrives in time.** By Proposition 3.3, every delivery of a step-(t − 1) spike, or of any earlier spike, is accumulated before update t begins.
3. **Nothing interferes with update t.** By Proposition 3.2, deliveries of step-t spikes during update t touch only slots read by later updates.
4. **Accumulation agrees.** By Proposition 1.4, the slots hold the same sums whatever the order of arrival. A saturating accumulator voids this step; the code counts its saturations apart for that reason.
5. **The update agrees.** Drives and the program's draws are keyed by (key, t), not drawn from a stream, so update t computes the same values at both levels.
6. **The counts agree.** Each action is counted where it is performed, and the same updates and deliveries are performed. ∎

*Caveat.* In periodic mode Proposition 3.3 fails when the period is shorter than a step's work. Deliveries then reach a core after it has begun the update they were meant for. They are counted as *late*, their weights are lost, and Proposition 3.4 fails. The check shows both regimes.

**Proposition 3.5 (P2: partitions).** A run of the machine of transactions gives the same spikes, ticks and ledger in any partition into logical processes and on any number of threads.

*Proof.* This is calx's decision 0021: Parallel DEVS on integer ticks, every channel's latency at least 1, bags ordered by (source, sequence, port) with identifiers taken from the model, and conservative windows. Within a run, each component writes only its own row of the ledger. ∎

## 4. The Mesh

**Proposition 4.1 (mean hops).** Draw source and destination independently and uniformly on a w × h mesh. The mean Manhattan distance is (w² − 1)/(3w) + (h² − 1)/(3h).

*Proof.* The two coordinates are independent. For uniform a, b on {0, …, k − 1}, E|a − b| = (2/k²) Σ_{d=1}^{k−1} d(k − d) = (k² − 1)/(3k). ∎

**Proposition 4.2 (multicast trees).** The union of the XY routes from a source s to any set of destinations is a tree rooted at s. Each destination is on it, and each link carries one copy.

*Proof.* An XY route from s to v runs along s's row to v's column and then along that column. Every node u of the union is reached by exactly one route prefix: along the row to u's column, then along the column to u. Two routes passing u agree before u, so the union has no cycle. It is connected through s, so it has |nodes| − 1 links. ∎

**Proposition 4.3 (deadlock).** Routing by XY alone, or by YX alone, gives an acyclic channel dependency graph on a mesh. Routing that may take either has a cycle.

*Proof.* Under XY, a route never turns from a y-link to an x-link, and within each dimension it moves monotonically. So the links can be ordered: x-links by their direction and coordinate, then y-links likewise, with every dependency increasing in this order. Allowing both XY and YX closes the cycle east, north, west, south around any unit square. The code decides both by morphe's topological order and names the cycle (Dally and Seitz 1987). ∎

**Proposition 4.4 (P10: one link).** A single output fed by Poisson packets of one length, with service time 1/μ and load ρ < 1, is an M/D/1 queue. Its mean wait is ρ/(2μ(1 − ρ)) (Pollaczek and Khinchine).

*Caveat.* A router with N inputs contending for one output under Bernoulli traffic waits (N − 1)/N · p/(2(1 − p)) cycles (Karol, Hluchyj and Morgan 1987). With first-in, first-out input queues it saturates at 2 − √2 as N grows. The check holds the single-input case only, as survey part 2 notes.

## 5. Energy

**Definition 5.1.** A run's ledger gives the count n(c, a) of each action a by component c, and the residence τ(c, s) in each power state s. A table gives coefficients e(a) and p(s), each in an interval [low, high] with a grade and a source. The energy is

E = Σ_{c,a} n(c, a) e(a) + Σ_{c,s} τ(c, s) p(s).

**Proposition 5.2 (P3: linearity).** E under αA + βB is αE(A) + βE(B).

*Proof.* E is a linear form in the coefficients. ∎

**Proposition 5.3 (P4: exact bounds).** For any coefficients within their intervals, E lies in [E_low, E_high], and both ends are attained.

*Proof.* Every n and τ is non-negative, so E is monotone in each coefficient. Its extremes over a box are at the box's corners, and the corners of all-low and all-high coefficients attain them. ∎

**Proposition 5.4 (pushforward).** For a map g from components to groups, let E_g(G) = Σ_{c ∈ g⁻¹(G)} E_c. Then Σ_G E_g(G) = E, and pushing forward along g and then h is pushing forward along h ∘ g.

*Proof.* The fibres of g partition the components, and fibres compose. ∎

*Caveat.* Proposition 5.3 treats the intervals as independent. Coefficients that share a factor, such as every SRAM action sharing one bit cell, make the box too wide for comparing two designs. An affine parameterisation c(ϑ) gives exact bounds on E_A − E_B (survey part 3, §3.13). That is not yet written.

## 6. What Is Left Open

- **Data-dependent energy.** Energy depends on the data an action carries (toggles), and the operating point should index the counts (survey part 3). The account is linear in both, but it does not hold them yet.
- **Statistical comparison of levels.** L0 and L1 are compared only by tolerances on rates and coefficients of variation. A two-sample test with stated power is recommended by survey part 4 and is not written.
- **L3, L4 and L5.** Cycles, register transfer and gates are planned, with the survey's recommendation of our own register-transfer IR and IHP SG13G2 as the first node for calibration (survey part 5).
