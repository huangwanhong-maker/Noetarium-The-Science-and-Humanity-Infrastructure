# Vertex mechanics of planar cell sheets

Use `<developmental_biology/tissues/vertex.hpp>` and link
`developmental_biology::tissues`. Coordinates, lengths and energies may
use any consistent system of units. The example describes two squares.

```cpp
using namespace developmental_biology::tissues;
Sheet strip{{{0,0},{1,0},{2,0},{2,1},{1,1},{0,1}},
            {{{0,1,4,5},1,4,3,.2},{{1,2,3,4},1,4,4,.7}},.4,.1};
auto rest = evaluate(strip);
auto cut = divide_cell(strip, 0, {0,.25}, {0,1});
auto result = relax(cut, {0,1,2,3,4,5});
```

`rest.energy()` is 1. The interior edge of length 1 contributes 0.4 once,
and the outer edges of total length 6 contribute 0.6. The horizontal chord
splits the left cell into areas 0.25 and 0.75. Its right endpoint also
appears in the boundary of the neighbouring cell. The six original vertices
remain fixed in the relaxation. Inspect `result.converged` and the residual
`max_force` before treating a configuration as stationary.

## Energy and response

For each cell specify its vertex indices counterclockwise, target area and
perimeter, then the two elastic moduli. Supply the interior and exterior
line tensions at the level of the sheet. The energy is

$$
E=\sum_c \left[\frac{K_c}2(A_c-A_c^*)^2+
\frac{\Gamma_c}2(P_c-P_c^*)^2\right]
+\sum_{\{i,j\}}\lambda_{ij}\|x_i-x_j\|.
$$

Areas use a translated shoelace formula. In length and energy units $L,E$,
the moduli have units $E/L^4,E/L^2$, and tension has units $E/L$. A negative
line tension favours interface extension. Pressure is $-K_c(A_c-A_c^*)$.
Contractility is $\Gamma_c(P_c-P_c^*)$ before line tension is added.

`evaluate(sheet,v)` reports forces $-\nabla E$ and the **positive** Hessian
action $\nabla^2 E\,v$. The derivative of a unit edge direction $u=e/\|e\|$
is $(I-uu^\mathsf T)\,\delta e/\|e\|$. Each quadratic penalty contributes
an outer product of shape gradients and a term proportional to the existing
stress. The tests compare a nonstationary case to independent symbolic
derivatives in [reference.py](../tests/reference.py). Translational modes
have zero curvature. The code also checks torque and reciprocity.

## Topology and time

- `relax` uses overdamped steps with Armijo backtracking. Failed trial
  geometries are discarded. The energy history includes the initial state.
  The steps are optimization iterations. They have no calibrated time scale.
- `exchange(sheet,u,v,length)` makes a T1 change on a shared edge with
  trivalent interior endpoints. The current pair of cells loses the edge,
  the opposite pair gains it, and the segment turns through a positive
  right angle about its midpoint. This requires four distinct cells,
  two nontriangular incident faces and previously disjoint opposite cells.
- `divide_cell(sheet,c,point,normal)` requires a single transverse chord
  missing all cell vertices. The negative side retains index `c` and the
  positive side is appended. Each daughter receives target area in proportion
  to geometric area and target perimeter in proportion to its square root,
  keeping the target shape index $P^*/\sqrt{A^*}$ for positive targets.
  Callers can change that modelling choice in the returned cells.
- Moves are explicit. Their energy may increase. Each returns a new sheet
  after checking orientation, edges and vertex incidence. The geometry uses
  floating-point planar predicates. Avoid nearly coincident coordinates
  and unresolved intersections. The validation sweep costs quadratic time
  in mesh size, suitable for small sheets. Between changes of connectivity
  the mechanical sums scale with the total number of polygon sides.

## Method survey

[Vertex models of epithelial morphogenesis](https://pmc.ncbi.nlm.nih.gov/articles/PMC4052277/)
reviews the relation between geometry, tension and packing.
[Mechanocellular models](https://pmc.ncbi.nlm.nih.gov/articles/PMC5379025/)
discuss additional sources of active behaviour. The
[VertAX preprint](https://arxiv.org/abs/2604.06896) studies differentiable
mechanics for parameter estimation. A [2026 extended vertex model](https://arxiv.org/abs/2609.03691)
investigates detachment and rupture through inverse T2 moves. Inverse fitting,
tearing, curved sheets and changes triggered by kinetic laws remain open.
The implemented derivatives assume fixed connectivity throughout each evaluation.
