# Botanical growth and packing

An L-system can count buds long after drawing the whole plant has become
impractical. For smaller generations the same rules produce a rooted 3D
skeleton. A second model follows insertion around a flower head, from exact
gap counts to divergence angles, curved spirals and finite packing.

These C++20 headers form `developmental_biology::botany`. They use Morphe
integer matrices and rationals and Physis rotations. No data files are
needed. Angles are in radians. Choose one unit of length throughout.

```cpp
#include <developmental_biology/botany/architecture.hpp>
#include <developmental_biology/botany/packing.hpp>
#include <developmental_biology/botany/primordia.hpp>
#include <iostream>

int main() {
  using namespace developmental_biology::botany;
  const LSystem tree("X", {{'X', "FL[+>!X][->!X]"}});
  std::cout << tree.census(100).count('X').str() << '\n';  // 2^100 buds
  Turtle turtle;
  turtle.step_factor = .5;
  const auto plant = develop(tree, 9, turtle);
  const auto s = statistics(plant);
  std::cout << s.tips << ' ' << s.order << ' ' << s.total_length << '\n';

  const auto turns = rim_counts(6).turns(2, 1);
  std::cout << turns.str() << '\n';                       // 5/13
  const auto head = Receptacle::cap(2.75, 1.15);
  const auto xyz = positions(head.spiral(37));
  const auto best = optimize_divergence(head, 37);
  std::cout << fit_divergence(xyz).divergence << ' '
            << spacing(xyz).minimum << ' ' << best.minimum_separation << '\n';
}
```

The nine-level tree has 256 drawn tips, Strahler order 9 and total length
9. On the cap, changing the common angle from the golden angle to about
2.40446 increases the minimum chord from 0.75990 to 0.76434.

## 1. Parallel rewriting and exact growth

[`lindenmayer.hpp`](include/developmental_biology/botany/lindenmayer.hpp)
implements deterministic context-free parallel rewriting (D0L). Generation
zero is the nonempty axiom. Replace every symbol simultaneously. Each
visible ASCII symbol has at most one rule, a missing rule copies its symbol,
and an empty successor erases it. Square brackets are fixed. The axiom and
each successor must balance independently, including every prefix having
at least as many pushes as pops. This restriction makes the words safe to
interpret with a branch stack.

`alphabet()` lists reachable symbols in discovery order. The entry
\(M_{ij}\) of `incidence()` counts copies of output \(i\) from input \(j\).
With axiom counts \(\eta\), `census(n)` evaluates \(M^n\eta\) by squaring.
It counts commands too. The default 65,536-bit budget applies to power and
count entries and to the final total. `growth_series()` returns ascending
integer coefficients of

\[
  \sum_{n\ge0} y_n z^n =
  \frac{u^T\operatorname{adj}(I-zM)\eta}{\det(I-zM)} .
\]

The default row \(u^T\) sums all symbols. Pass a symbol to count only it.
Faddeev–LeVerrier computes both polynomials with exact division. Common
factors and trailing zeros remain. For `A → AB`, `B → A` starting at `A`,
the length series is \((1+z)/(1-z-z^2)\). These dense operations suit
small alphabets. With \(m\) symbols the series costs \(O(m^4)\) integer
operations and a census costs \(O(m^3\log(n+1))\), excluding bit costs.

`slice(n, first, count)` and `visit(n, first, count, callback)` use a
zero-based arbitrary-precision offset. Both stop at the end of the word.
The latter emits one character at a time and returns the emitted count.
Lengths at each remaining depth saturate at `first + count`. An explicit
stack can thus skip entire productions and extinct branches. The table has
\((n+1)m\) cells, limited to about a million and a conservative 512 Mibit
bound on their integer payload. Use `census` for much deeper counts.
`word(n)` materializes up to a million characters by default.
`stream(n, limit, callback)` throws on excess after emitting the allowed
prefix. The limit must leave room for one extra symbol in `size_t`.

## 2. From a word to branches

[`architecture.hpp`](include/developmental_biology/botany/architecture.hpp)
interprets a stream in a local right-handed frame. The initial heading,
left and up axes are \(+x,+y,+z\). `Turtle::frame` rotates all three and
`origin` translates the base. Composing normalized quaternions keeps
turns local to the current branch.

| Symbol | Action |
|---|---|
| `F` | Draw an internode along the heading. Add its endpoint with the current attachment as parent. |
| `L` | Record an organ with the current node and frame. |
| `[` and `]` | Save and restore node, frame, step and radius. |
| `+` and `-` | Positive and negative yaw about local up. |
| `&` and `^` | Positive and negative pitch about local left. Positive pitch lowers the heading. |
| `\` and `/` | Positive and negative roll about the heading. |
| `\|` | Turn through half a revolution about local up. |
| `>` and `!` | Multiply step and radius respectively by their configured factors. |

Other characters have no geometric action. In the example, residual `X`
buds outnumber drawn tips two to one. Default budgets allow a million
symbols and 4,096 stacked states. Extremely short internodes at large world
coordinates lose precision. Recenter the plant if a step fails the relative
displacement check at \(\sqrt{\epsilon_{\rm double}}\).

`statistics` validates parent order and accumulates path lengths, cylindrical
volume and downstream tip counts in linear time. Node zero is the base. A
plant without drawn edges has zero tips and order zero. Other tips have
order one. Each parent takes the largest child order, plus one if several
children tie at that maximum. Bracket depth measures stack state and can
differ from branch order. `pipe_radii(plant, r, p)` returns
\(r\,T_i^{1/p}\) for \(T_i\) downstream tips, including a virtual pipe
at the base. Equal tip demand with \(p=2\) conserves cross-sectional area.
The model assumes straight cylindrical segments and ignores overlaps,
collisions, loads and differences in leaf demand.

## 3. From circular insertion to the golden angle

[`primordia.hpp`](include/developmental_biology/botany/primordia.hpp)
implements the specific indexed circular model of
[Prusinkiewicz (2026), system 3 and theorem 4](https://doi.org/10.1080/00029890.2025.2600904).
`fibonacci_rim(n)` starts at **stage one** with label 1 and one short gap.
Short gaps become long. At even predecessor stages, split every long gap
into short then long, labeling the inserted point from its left neighbor
plus the old population. At odd stages reverse the split and use the right
neighbor, wrapping at the seam. All updates read the same old circle.
`rim_angles(n, ratio)` embeds it in increasing azimuth and returns angles
in label order. Both explicit routines default to at most a million sites.

The simpler substitution `S → L`, `L → LS` suffices for the population
counts. With \(F_0=0,\ F_1=1\), stage \(n\) has \(F_n\) points.
For \(n\ge4\), `rim_counts(n).turns(l, s)` gives the exact fraction of
a turn from label \(i\) to \(i+1\) for integer gap units \(l\ge s>0\),

\[
  \frac{F_{n-3}l + F_{n-4}s}{F_{n-1}l + F_{n-2}s}.
\]

The last-to-first arc has one fewer long and one more short gap at even
stages, with the opposite correction at odd stages. For any fixed positive
ratio the ordinary step tends to \(\varphi^{-2}\) turns. A ratio of
\(\varphi\) already gives that angle at every stage from four onward.
This specialized contextual rule is independent of the turtle alphabet.

## 4. Curved spirals and spacing

[`phyllotaxis.hpp`](include/developmental_biology/botany/phyllotaxis.hpp)
samples a disk, spherical cap about \(+z\), or paraboloid
\(z=h(1-\rho^2/R^2)\). `sample(t, azimuth)` accepts an area fraction
from apex to rim and returns position and outward unit normal.
`spiral(N, divergence, phase)` puts site \(i\) at fraction
\(t=(i+1/2)/N\) and azimuth \(\mathrm{phase}+i\,\mathrm{divergence}\).
Equal areas refer to annular bands. Voronoi areas may differ. Index order
runs outward and need not follow initiation time.

- For the disk, \(\rho=R\sqrt{t}\). A cap of polar opening \(\alpha\)
  uses \(\sin(\theta/2)=\sqrt{t}\sin(\alpha/2)\) on the sphere of radius \(R\).
- For the paraboloid, set \(b=2h/R\), \(u^2=1+b^2\rho^2/R^2\) and
  \(a^2=1+b^2\). Integration of \(2\pi\rho\sqrt{1+b^2\rho^2/R^2}\)
  gives \(u^3-1=t(a^3-1)\). Factoring the differences preserves the flat limit.
- `fit_divergence(points, axis, origin)` uses projected azimuth increments
  about an oriented axis, removes their circular mean, unwraps and fits an
  intercept and slope against consecutive indices. It reports the slope
  modulo one turn, mean increment, resultant length and angular RMS.
  Near-axis positions, unresolved mean directions and ambiguous half-turns
  fail. Missing indices, axis error and phase slips can bias the estimate.
  Low resultant length warrants inspecting the sequence.

[`packing.hpp`](include/developmental_biology/botany/packing.hpp) computes
all pairwise Euclidean distances in quadratic time and linear storage.
`spacing(points, Sphere{R, center})` instead uses shortest great-circle
distances after checking the sphere. Each site contributes one nearest
neighbor to the statistics. Ties select the lower index. The histogram
of absolute index differences is a diagnostic for local spiral families.
It cannot by itself identify the visible parastichies of an observed head.

`optimize_divergence(surface, N, tolerance)` searches for the largest
minimum **chord** among fixed area bands with a common angular step
\(\delta\). For each index difference \(k\) the distance obeys

\[
 d_{ij}^2=(\rho_i-\rho_j)^2+(z_i-z_j)^2+
          4\rho_i\rho_j\sin^2(k\delta/2).
\]

A trial separation gives a lower bound on the sine squared. Take the
strongest bound per lag, exclude the corresponding open intervals around
multiples of \(2\pi/k\), then scan their union over \([0,\pi]\).
Reflection covers the other half-turn. Bisect in distance and recompute
the attained minimum from the returned angle. `upper_estimate` is a
floating-point bisection bound. The relative tolerance concerns the gap
in distance, with no guarantee on angular error or uniqueness. The search
accepts 2–1,024 sites and tolerances in \([10^{-10},1)\). Worst-case
storage is quadratic and work per trial is \(O(N^2\log N)\). Half the
attained gap is a nonoverlap radius for equal balls centered at those
sites. Rim containment, freely relocated sites and surface-disk packing
are outside this optimization.

## 5. Verification and further methods

Build `check_developmental_biology_botany` using the
[domain instructions](../README.md). The [checks](tests/check_botany.cpp)
compare literal rewriting against streaming and exact matrix powers,
including a Fibonacci word longer than \(2^{64}\). SymPy supplied an
independent four-symbol matrix power and adjugate. SciPy supplied intrinsic
ZYX rotations, paraboloid area quadrature with scalar inversion, nearest
neighbors by `cKDTree`, and a 20,001-angle `pdist` scan with Brent
refinement at the eight highest local maxima. NumPy supplied a detrended
angular unwrap and linear fit. The circular tests independently count
gaps for every consecutive pair and closure through stage 18. The exact
formula is also tested at stage 2,048. These are synthetic numerical
checks. The parameters have no species calibration.

| Method family | Scope and sources |
|---|---|
| Developmental grammars | [Lindenmayer (1968)](https://pubmed.ncbi.nlm.nih.gov/5659071/) introduced parallel development. [D0L growth theory (1973)](https://doi.org/10.1016/1385-7258(73)90017-6) studies the resulting length sequences. [Prusinkiewicz (2025)](https://doi.org/10.1016/j.jtbi.2025.112142) traces the later use of these systems. |
| Plant architecture | [Developmental models (1988)](https://algorithmicbotany.org/papers/developmental.sig1988.html) and [parametric L-systems (1992)](https://www.algorithmicbotany.org/papers/hanan.dis1992.html) extend symbolic branching to richer organ geometry. [Quantifying modular plants](https://doi.org/10.1111/nph.15045) discusses Strahler order. [Lehnebach et al.](https://doi.org/10.1093/aob/mcx194) review the assumptions and limitations of pipe models. |
| Surface patterns | [Vogel (1979)](https://doi.org/10.1016/0025-5564%2879%2990080-4) and [Ridley (1986)](https://doi.org/10.1016/0025-5564%2886%2990013-1) motivate prescribed spirals on disks and surfaces of revolution. [Sunflower observations](https://pmc.ncbi.nlm.nih.gov/articles/PMC4892450/) include both Fibonacci and other spiral counts. |
| Mechanistic and inverse models | [Staddon (2026)](https://doi.org/10.1103/9yk5-b4q2) investigates pattern selection with a growing-domain Keller–Segel model. [Ghrer, Godin and Wuhrer (CVPR 2026)](https://openaccess.thecvf.com/content/CVPR2026/papers/Ghrer_Learning_to_Infer_Parameterized_Representations_of_Plants_from_3D_Scans_CVPR_2026_paper.pdf) infer parameterized plants from 3D point clouds. Both address questions beyond the forward geometry and ordered-point fit here. |
