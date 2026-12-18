# Landmark deformation and local strain

[`deformation.hpp`](include/developmental_biology/growth/deformation.hpp)
fits a planar thin-plate spline to pairs of corresponding landmarks. Use
the same material points in both images to interpret a local strain as
tissue deformation. Matched anatomical landmarks from different specimens
give an interpolated shape comparison. The correspondence alone does not
identify growth, cell rearrangement or mechanical stress as its cause.

This calculation retains size, position and orientation. For comparisons
after removing these effects see [shape statistics](README.md).
Register the coordinates in consistent physical
units before fitting. Link `developmental_biology::growth` with C++20.

```cpp
#include <developmental_biology/growth/deformation.hpp>
#include <iostream>

int main() {
  using namespace developmental_biology::growth;
  Landmarks early{{0,0},{1,0},{1,1},{0,1},{.5,.5}};
  Landmarks late{{0,0},{1.2,0},{1.2,1.1},{0,1.1},{.65,.6}};
  ThinPlateSpline warp(early,late,.01);
  auto local = warp.evaluate({.4,.3});
  if (local.collapsed || local.inverted()) return 1;
  std::cout << local.maximum_stretch << " " << local.minimum_stretch << " "
            << local.logarithmic_area_rate(2.) << "\n";
  auto held_out = warp.leave_one_out();
  std::cout << std::abs(held_out.back()) << "\n";
}
```

Here the first four landmarks describe an affine stretch. Deleting the
central control leaves an affine prediction of $(0.6,0.55)$, missing the
recorded center by approximately 0.07071 length units.

## Model and regularization

Following [Bookstein's landmark warp formulation](https://user.engineering.uiowa.edu/~aip/papers/bookstein-89.pdf),
use the kernel $U(r)=r^2\log r$ with $U(0)=0$ and a degree-one polynomial.
The two coordinate functions share a system with $K_{ij}=U(|p_i-p_j|)$,
rows $P_i=(1,x_i,y_i)$ and target coordinates $Q$.

$$
\begin{pmatrix} K+\lambda I & P \\ P^\top & 0 \end{pmatrix}
\binom{W}{A}=\binom{Q}{0},\qquad
f(p)=[1,x,y]A+\sum_i U(|p-p_i|)W_i.
$$

* The default $\lambda=0$ interpolates the data. Positive smoothing
  permits landmark residuals. The parameter has units of squared
  source length. Multiplying all source lengths by $s$ calls for
  multiplying $\lambda$ by $s^2$ to keep equivalent smoothing.
* `warp(p)` returns $f(p)$. `rms_residual()` measures the root mean
  squared Euclidean mismatch at the controls. `roughness()` reports
  $\operatorname{tr}(W^\top K W)$, using the kernel normalization above.
  It vanishes on affine maps.
* `leave_one_out()` returns measured minus predicted position for each
  landmark when omitted. For augmented matrix $M$ above, the Schur
  complement gives $W_i/(M^{-1})_{ii}$. This
  [radial basis deletion identity](https://www.maths.tcd.ie/EMIS/journals/DRNA/pdf/fasshauer-2008-lecture5.pdf)
  holds at fixed smoothing. It assesses predictability within a particular
  pair of images. For out-of-specimen claims, keep entire specimens
  separate during training and evaluation.

Coordinates are translated relative to the first landmark and divided
by the largest distance from it, separately for source and target.
Scaling the kernel changes an affine term absorbed by the polynomial
because $P^\top W=0$. `affine_part` and `bending_part` report this
particular normalized decomposition in target units. Their sum gives
`point`. The fit uses pivoted QR, projects residual weight roundoff
off the affine modes, then checks all normalized equations. It requires
3 to 2048 distinct, numerically noncollinear source points. Leave-one-out
prediction requires the remaining points to span the plane on every
deletion. Unresolved systems or deletion diagonals raise an exception.
The dense fit and computing all deletion residuals each cost cubic time.
Storage is quadratic. A new position or derivative costs linear time.

## Reading the strain

`evaluate(p)` differentiates the fit analytically, including the zero
first derivative of the kernel at a landmark. Rows of `gradient` give
the two components of the target in source coordinates. With
$F=Df$, `green_strain` is the Green–Lagrange strain
$(F^\top F-I)/2$. The singular values of $F$ are principal stretches.
`principal_angle` is the direction of maximum stretch in the source
plane modulo $\pi$. It is empty when the two stretches are numerically
indistinguishable.

`signed_area_ratio` is $\det F$. The map is marked `collapsed` when
the determinant is unresolved relative to the squared largest stretch.
`inverted()` identifies a resolved reversal of orientation.
`logarithmic_area_rate(dt)` uses $\log(\det F)/dt$ and requires a
positive time interval and a resolved positive determinant.
Check these quantities throughout the region of interest. A smooth
fit can fold between perfectly matched landmarks. No global
injectivity test, time interpolation or extrapolation bound is supplied.

## Checks and recent work

[51 checks](tests/check_deformation.cpp) include the square corner
weights $(2,-2,2,-2)$, giving roughness $16\log 2$ and a local fold,
affine strain under rotation, changes of units and deletion failures.
[The Python reference](tests/deformation_reference.py) uses
[SciPy's RBFInterpolator](https://docs.scipy.org/doc/scipy/reference/generated/scipy.interpolate.RBFInterpolator.html)
and explicit refits. On the seven-landmark fixture the exact and
smoothed deletion RMS errors were 0.43863508 and 0.42157991.
Analytic gradients agreed with fourth-order differences of the
independent fit within $3\times10^{-11}$.

[Recent applications of strain tensors](https://doi.org/10.3390/math14010012)
extend shape comparison beyond visualization. A
[2026 preprint on Bayesian outline warping](https://arxiv.org/abs/2612.14989)
models an underlying boundary as well as a thin-plate deformation.
Here both landmark sets and their correspondence are given, and
smoothing is chosen by the caller.
