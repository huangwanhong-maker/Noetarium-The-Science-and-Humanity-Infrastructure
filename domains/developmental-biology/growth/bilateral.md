# Bilateral shape variation with replicate measurements

How much of an apparent left–right difference is shared across leaves, how much varies by leaf, and how much could be measurement noise? [`bilateral.hpp`](include/developmental_biology/growth/bilateral.hpp) handles **object symmetry**. Both sides of a specimen are in the same configuration. Link `developmental_biology::growth`.

Label the base, left margin, right margin and tip in that order. The reflection fixes the two axial points and exchanges the two margins. The example supplies two synthetic digitizations of each of three leaves, with coordinates in the same unit on both axes.

```cpp
#include <developmental_biology/growth/bilateral.hpp>
#include <iostream>

int main() {
  using namespace developmental_biology::growth;
  Reflection flip({0,2,1,3});
  auto leaf = [](double shift, double height) {
    return Shape({{0,0},{-1+shift,1},{1+shift,1},{0,height}});
  };
  BilateralFrame frame(flip,leaf(0,3));
  auto result = bilateral_variation(frame,{
    {leaf(.10,3),leaf(.12,3)},
    {leaf(.05,2.8),leaf(.04,2.8)},
    {leaf(.14,3.2),leaf(.15,3.2)}});
  auto test = directional_test(result);
  std::cout << flip.distance_to_symmetry(leaf(.10,3)) << " rad\n"
            << result.asymmetric.measurement_variance << " rad^2\n"
            << test.extreme << " of " << test.configurations << '\n';
}
```

Use independent digitizations of each specimen. Repeating the same coordinates mechanically would supply zero measurement error by construction. A shared bias in placement can appear as directional asymmetry. A sample of three independent specimens gives just four distinct sign assignments up to global reversal. Its smallest possible two-sided probability is $1/4$.

## One specimen and its mirror

[Planar shape space](README.md) removes translation, positive scale and rotation. An involution $\pi$ on the labels induces the isometry $Jx_i=\overline{x_{\pi(i)}}$. The mirror returned by `mirror` is a normalized shape. The distance to the symmetric set is $d(x,Jx)/2$. Every fixed point gives this lower bound by the triangle inequality. When the minimizing geodesic is unique, its midpoint is fixed because $J$ reverses the geodesic. `nearest` rejects orthogonal preshapes, for which the midpoint is ambiguous. The distance still exists by continuity.

A common symmetric reference $p$ supplies the frame for comparing specimens. At the unit representative of $p$, use the phase $\lambda$ satisfying $\lambda Jp=p$. The differential $L=\lambda J$ is a real orthogonal involution on the horizontal tangent space. For $v=\log_p x$ the projections are

$$
s=(v+Lv)/2,\qquad a=(v-Lv)/2.
$$

Their real inner product vanishes. Mirroring the entire specimen preserves $s$ and negates $a$. `distance_to_symmetry` is intrinsic. The norm of $a$ measures an effect in the selected tangent space and can differ from that distance for large deformations.

## Balanced decomposition

Each of $n$ individuals has $r$ digitizations, with both counts at least two. For either component $z=s$ or $z=a$, let $z_i$ denote the mean across replicates and $\bar z$ the grand mean. The two sums of squares are

$$
B_z=r\sum_i\|z_i-\bar z\|^2,\qquad
W_z=\sum_{ij}\|z_{ij}-z_i\|^2.
$$

| Output | Interpretation |
|---|---|
| `directional` | $nr\lVert\bar a\rVert^2$, common left–right shift |
| `symmetric.between` | $B_s$, variation between symmetric specimen means |
| `asymmetric.between` | $B_a$, individual deviations from the common left–right shift |
| `symmetric.within`, `asymmetric.within` | $W_s,W_a$, replicate deviations |
| `total` | The five terms above sum to $\sum_{ij}\lVert v_{ij}-\bar s\rVert^2$. Each recording is counted once. |

Under independent additive errors of equal covariance in the chosen tangent space, `measurement_variance` is the trace estimate $W_z/[n(r-1)]$. The corresponding `individual_variance` subtracts that estimate from $B_z/(n-1)$ and divides by $r$. Negative estimates remain visible. Check replication, digitization error and reference sensitivity before interpreting a small component.

## Directional sign test

`directional_test` assumes independent individuals and invariance to swapping the sides of each entire individual under the null. Keep all replicates of a specimen together. A fixed symmetric reference must be chosen independently of side labels. The statistic is $\|\sum_i a_i\|^2$. For sign pattern $\epsilon$ the decrease from the observed statistic is $4\sum_{i<j,\epsilon_i\ne\epsilon_j}\langle a_i,a_j\rangle_{\mathbb R}$. This identity permits a small Gram matrix and $2^{n-1}$ assignments. The test counts ties in the upper tail with roundoff tolerance and supports 2 through 20 individuals. The variance summaries have no such enumeration cap.

## Research and checks

[Klingenberg, Barluenga and Meyer](https://doi.org/10.1111/j.0014-3820.2002.tb00117.x) developed the object-symmetry partition. [Klingenberg's review](https://www.mdpi.com/2073-8994/7/2/843) discusses measurement error and interpretation. Our coordinates use intrinsic logarithms at a supplied symmetric reference, so numerical sums of squares can differ from ordinary Procrustes ANOVA. [Mardia et al. (2026)](https://doi.org/10.1093/jrsssc/qlag028) study bilateral shape asymmetry using further registration and scoring methods. Matching symmetry for separate objects, missing landmarks, unbalanced designs and three-dimensional registration remain outside this implementation.

The [Lean proofs](../../../formal/lean/Noetarium/Mathematics/FiniteCertificates.lean) establish reflection, orthogonality, the row partition and the change in the statistic under sign reversal. [The tests](tests/check_bilateral.cpp) use known even and odd directions, an independent scalar sums-of-squares table, transformations of the reference and the samples, and full sign enumeration without identifying global reversals. For a closed outline without point correspondences see [elliptic Fourier analysis](outlines.md).
