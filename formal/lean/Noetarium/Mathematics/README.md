# Finite certificate identities

The nine modules below use Lean 4.36 and Std. The [field runner](../../../../development/tools/check-field-methods.mjs) includes them with `--lean`. To run the proofs and audit independently, start in the repository root.

```sh
root="$PWD/build/lean-certificates"
mkdir -p "$root/Noetarium/Mathematics" "$root/tmp"
export TMPDIR="$root/tmp" LEAN_PATH="$root"
cd formal/lean
for name in Finite Word Exchange Readout Reversal Area Risk Thermal Overlap
do
  stem="Noetarium/Mathematics/${name}Certificates"
  lean -DautoImplicit=false -DrelaxedAutoImplicit=false -DwarningAsError=true \
    -o "$root/$stem.olean" "$stem.lean" || exit 1
done
lean -DwarningAsError=true Tests/FiniteCertificates.lean
```

The [audit](../../Tests/FiniteCertificates.lean) inspects imported definitions and theorems in each module. It rejects new axioms and dependencies outside `propext`, `Classical.choice` and `Quot.sound`, including unfinished proof terms. It reports theorem dependencies including generated lemmas. Twenty-eight exact examples exercise assignment weights, conditional draws, the thermostat ledger, finite innovation moments, readout order, detector errors, time reversal, spatial aggregation, upper-tail funding costs, rolling heat reports and overlapping service needs using Lean's kernel.

## Algebra, fields and topology

[FiniteCertificates.lean](FiniteCertificates.lean) collects the basic identities.

| Statement | What it checks | What the caller still establishes |
|---|---|---|
| `combine_vanishes`, `membership_sound`, `elimination` | A finite linear combination of zero generator values vanishes. A concrete elimination identity holds in every commutative ring. | The polynomial witness is an identity and the input point satisfies the equations. |
| `bracket_map`, `local_maps` | Determinant scaling and local maps on two-coordinate simple factors | The transformation is invertible when required. |
| `binary_edge_minor`, `quartet_relations`, `internal_edge` | Necessary edge minors and Fourier equations | Positivity, nonzero denominators and statistical assumptions |
| `contracted_connection`, `antisymmetric_derivative` | Cancellation of a pair of connection terms | Connection, chart and field conventions |
| `boundary_equivalence` | Given chain maps and the homotopy equation, a cycle bounds precisely when its projection bounds. The proof constructs a lifted filling. | Verification of those hypotheses for the particular chain contraction |
| `dyadic_residual` | The integer numerator of a simultaneous residual exists | Spectral estimates and analytic bounds |
| `cone_square`, `cone_cycle`, `homotopy_filling`, `shear_inverse`, `shear_commutes` | The mapping cone is a complex and homotopic maps give isomorphic cones with an explicit inverse. | The differentials, maps and homotopies satisfy the stated laws. |
| `gauss_update` | An Ampère step preserves the electric Gauss residual. | Discrete continuity and vanishing divergence of curl |
| `plucker4`, `plucker4_chart` | The Plücker relation and reconstruction of a two-vector where the first coordinate is invertible | Choice of chart and invertibility witness |

### Bilateral measurements

The `Bilateral` namespace proves the geometric and statistical identities in [bilateral shape analysis](../../../../domains/developmental-biology/growth/bilateral.md). Conjugation followed by a unit phase is an isometric involution. On a pair of labels the even and odd parts are orthogonal. The theorem `partition` splits the sum of squared deviations into within-individual and between-individual parts when each row has zero centered sum. Applied once per tangent coordinate, it gives the variance ledger. `sign_statistic` shows why the permutation test only needs cross products for pairs whose signs disagree. The theorem concerns arithmetic. Independence and exchangeability are statistical assumptions.

## From a presentation to unique words

[WordCertificates.lean](WordCertificates.lean) connects four checks to equality of words under the original equations. Letters are elements of `Fin k` numbered in the chosen alphabet order. A word has a natural-number rank given by its positive digits in base $k+1$. Shortlex reduction decreases this rank even between a common prefix and suffix.

1. Check that every oriented rule decreases shortlex.
2. Join both branches of every nonempty overlap and inclusion. A decomposition of the two prefixes leaves exactly these cases or disjoint rewrites. The proof constructs a commuting square for the disjoint case.
3. Justify each completed rule by a conversion under the original equations. The lemma `peak_origin` treats a new rule obtained from two reductions in earlier rules.
4. Join the two sides of every original equation using the completed system.

`Rewriting.Certificate.normal` proves existence and uniqueness of an irreducible descendant. `Rewriting.Certificate.decides` proves that replayed terminal traces have equal endpoints if and only if the input words are interconvertible under the original equations. `right_inverse_only` proves the asymmetry of the bicyclic monoid with one relation $ab=1$ by checking all critical cases. The argument assumes a completed system with the four properties. Completion itself can diverge.

## Replica exchange and switching

[ExchangeCertificates.lean](ExchangeCertificates.lean) enumerates assignments without replacement and proves their correspondence to permutations. With distinct columns each assignment occurs once. Expanding over the first column gives the permanent recurrence used by [Hamiltonian exchange](../../../../domains/molecular-science/exchange/hamiltonian.md). The conditional path product telescopes and satisfies detailed balance, even when the reverse move presents its columns in a different order. Interpreting the weights as probabilities requires nonnegativity and normalization. The formal identities specify the needed inverse witnesses.

For [switching paths](../../../../domains/molecular-science/exchange/switching.md), the scalar thermostat identity reverses the velocity-noise rotation. The finite path theorem gives the work ledger including integration error and heat. It assumes the stated update equations. Equilibrium preparation, path overlap and numerical conditioning require separate checks.

## Filtering and conditional moments

[ReadoutCertificates.lean](ReadoutCertificates.lean) factors the two-readout Schur complement, proves agreement between sequential and joint conditioning with invertible pivots, and recovers total first and second moments for a finite normalized innovation distribution. The scalar trace proof equates any valid finite series of updates with information accumulation and completes the square for its residuals. The permutation theorem applies to independent observations of the **same static quantity**. It does not reorder measurements across physical evolution.

## Time reversal under partial observation

[ReversalCertificates.lean](ReversalCertificates.lean) proves a finite data processing inequality for [the detector comparison](../../../../foundations/klimax/criticality/reversal.md). Use integer path weights and encode each rational detector row by integer multiplicities summing to $k>0$. For words of length $m$, the total recorded mass grows by $k^m$. If the ensemble of possible paths is closed under reversal and the detector respects the state and symbol parities, the sum of absolute forward–backward differences grows by at most the same factor. Dividing by twice the respective total masses proves contraction of total variation. The caller supplies the list of possible paths, its closure under reversal and the row and parity certificates.

The binary triple lemma explains a blind spot. Stationarity alone gives equal counts for each triple and its reverse when the supplied integer weights have exactly equal initial and terminal pair marginals. Empirical windows cut from a finite sequence can have different end pairs. The orientation lemmas prove that complementing all signs preserves the squared score and that the sum of squared signed differences over all orientations equals the orbit size times the sum of squares. The relative entropy inequality, calibration assumptions and significance of an observed time series require separate arguments.

## Spatial support and aggregation

[AreaCertificates.lean](AreaCertificates.lean) proves [the overlap transfer](../../../../domains/geography/remap/) conserves the integral on a partition. It gives the signed outside term on clipped support. A linear reconstruction preserves the same integral when the first moments also close. Applying the transpose gives the same pairing with every target contrast. These identities work in a commutative ring with the stated row sums.

For nonnegative rational weights, a covered mean lies between the smallest and largest **positive-weight** observations. The exact square decomposition attributes the reduction in variation to within-target variation on the *same* support. In the two-cell example, the initial variation of 24 falls to 6 after merging one of the two area units at value 2 with a unit at value 8. The other unit stays at 2. The missing 18 is the within-cell sum of squares. Masks, intersections, numerical tolerances and the choice of spatial measure must be validated independently.

## Disaster liquidity and upper tails

[RiskCertificates.lean](RiskCertificates.lean) verifies the rational bounds used for [adverse transport and funding decisions](../../../../domains/policy/liquidity/#verify-the-optimization). An allocation of tail mass extends to a full law by sending unused mass through a kernel with unit row sums and zero cost. Conversely, selecting a fraction of each destination's mass gives a feasible allocation at the same tail score, even with empty columns. The projection assumes nonnegative transport costs.

* `Tail.dual` bounds every feasible allocation by a free threshold, a nonnegative price and nonnegative row slacks that cover all origin–destination losses.
* `Tail.minorant` uses one feasible allocation with affine lower estimates at capacity vertices. A bound at every vertex extends to any convex combination whose interpolated estimates lie below its losses.
* `minimax` combines these inequalities when the two certificates agree. A feasible chosen plan then attains the global optimum if all feasible competitors, including itself, meet the stated representation and support hypotheses.

Scores are multiplied by the tail mass. Divide only when it is positive. The [numerical fixture](../../../../domains/policy/liquidity/tests/check_liquidity.cpp) moves $1/5$ at unit cost 2, retains $1/10$ at loss 10, and assigns the moved mass to loss 30. The score is 7 and the tail mean is $70/3$. The audit checks a matching upper bound for **all** allocations. It leaves construction of the feasible polygon, accounting histories, supporting planes and the solver's rounding error to the caller.

## Inverse observations and survey design

[ThermalCertificates.lean](ThermalCertificates.lean) verifies the integer identities in [satellite heat reconstruction](../../../../domains/oceanography/reef_heat/). A rounded report of $d$ is equivalent to a daily total between $7d-3$ and $7d+3$. Subtracting known contributions from a prefix difference preserves those bounds with the same offset. The daily admissibility theorem proves why the zero and positive branches are exhaustive. Temperature monotonicity gives an interval of compatible references. Summing difference constraints along any path proves that a negative cycle rules out a feasible assignment. The solver still has to build the correct graph and find a valid witness. The `missing_day` theorem establishes the exact range 31.00–31.03 °C for the guide's week.

[OverlapCertificates.lean](OverlapCertificates.lean) constructs the four cells of a two-indicator population from its marginals and overlap. It verifies the six-indicator cutoff used in the [World Bank example](../../../../domains/social-provision/overlap/mpm.md) and characterizes all exits after clearing the three infrastructure deficits. The `diameter` theorem proves equivalence of a uniform bound after publication and a bound over pairs of populations whose reported moments could coincide. The midpoint construction requires separate symmetric error intervals. The two-service example exhibits a common reading attaining a width of twice the tolerance. A separate finite game theorem proves that a mixture of adverse scenarios can certify a lower bound on worst-case regret against any randomized decision.

The modules do not verify the C++ parsers or floating-point arithmetic. A proof about a certificate explains which properties an implementation must check.
