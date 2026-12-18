# Following shape through time

[Shape regression](include/developmental_biology/growth/trajectory.hpp) estimates a constant-speed path in [Kendall's space of planar landmarks](README.md). It treats each observation as one equally weighted set of corresponding landmarks. Ages may be irregular or repeated. For example, use labeled points at a leaf base, the left margin, the tip and the right margin. Measure centroid size separately if size is of interest. A similarity transform of any observation leaves its shape unchanged.

```cpp
#include <developmental_biology/growth/trajectory.hpp>
#include <iostream>

int main() {
  using namespace developmental_biology::growth;
  Shape a({{0,0},{-1,1},{0,2},{1,1}});
  Shape b({{0,0},{-1,1},{0,3},{1,1}});
  Shape c({{0,0},{-1,2},{0,4},{1,2}});
  auto fit = geodesic_regression({0.,1.,3.}, {a,b,c});
  if (!fit.converged) return 1;
  auto halfway = fit.predict(1.5);
  std::cout << fit.speed() << " radians per day\n"
            << std::sqrt(fit.mean_squared_distance) << " radians RMS\n"
            << distance(halfway,b) << " radians from the second observation\n";
}
```

The model answers how quickly an ordered outline changes its proportions after removing size, translation and rotation. A straight line in one tangent space can distort a longer arc. Here each residual is an intrinsic distance to its own predicted point. The example is synthetic. A shared trajectory across specimens does not account for individual variation, dependence among repeated measurements, or errors in correspondence.

## Fit and differential

Let $u=(t-\bar t)/(\max t-\min t)$ and $v$ be a horizontal tangent at shape $p$. The objective is the sample mean of $d(\exp_p(uv),x_t)^2$. The implementation starts at the intrinsic mean with zero velocity. It stores an offset relative to the earliest time, which preserves training coordinates when the absolute epoch is large. `times.origin()` rounds the mean epoch to a double. Read `center` for the fitted shape at the mathematical mean, even if the mean falls between representable epochs. `velocity` is measured in radians per full training span. `speed()` divides its norm by that span.

The [Jacobi-field method for Kendall shape space](https://doi.org/10.1007/s10851-020-00945-w) gives derivatives that account for the change of tangent plane along a geodesic. For planar shapes we use complex projective space. Transport each logarithmic residual back to $p$ and set $r=u\|v\|$. The following factors give the negative gradient of half the squared distance in the three orthogonal subspaces. Here $\operatorname{sinc}(x)=\sin(x)/x$ with value 1 at zero.

| Component | Move the origin, carry velocity parallel | Vary velocity |
|---|---|---|
| Along $v$ | $1$ | $u$ |
| Along $iv$ | $\cos(2r)$ | $u\operatorname{sinc}(2r)$ |
| Complex orthogonal complement | $\cos r$ | $u\operatorname{sinc}r$ |

The optimizer divides the velocity gradient by the mean of $u^2$, then backtracks on the true loss. `residual` is the norm of the scaled first-order condition. Check `converged` before interpreting a result. A fit can exhaust the iteration limit or hit the short-arc boundary. There is no global optimality claim. All training predictions must lie on an arc of length below $\pi/2$. Extrapolation reaching $\pi/2$ from the fitted center is rejected. A logarithm at an orthogonal pair is ambiguous and raises an exception.

## Independent triangle calculation

The [tests](tests/check_trajectory.cpp) perturb positions and velocities separately along each curvature direction. They also compare an imperfect trajectory to an ordinary great circle. A centered triangle in an orthonormal contrast basis with coordinates $(1,z)$ maps to the sphere by stereographic projection. Its Kendall distance is half the angle between the two sphere vectors. Fit a three-dimensional rotation and a single angular speed directly in SciPy.

```python
import numpy as np
from scipy.spatial.transform import Rotation
from scipy.optimize import least_squares
z = np.array([-.36+.12j,-.12+.02j,.02+.04j,.21+.23j,.54+.17j])
y = np.stack((2*z.real,2*z.imag,1-abs(z)**2),1)/(1+abs(z[:,None])**2)
u = np.linspace(-.5,.5,5)
def model(x):
    return Rotation.from_rotvec(x[:3]).apply(
        np.stack((np.sin(x[3]*u),0*u,np.cos(x[3]*u)),1))
def error(x):
    y0 = model(x)
    c = np.sum(y0*y,axis=1)
    v = y-c[:,None]*y0
    n = np.linalg.norm(v,axis=1)
    return (v*(np.arctan2(n,c)/np.maximum(n,1e-30))[:,None]/2).ravel()
fit = least_squares(error,[0.,0.,0.,1.5],jac='3-point',
                    gtol=1e-13,xtol=1e-13,ftol=1e-13)
np.set_printoptions(precision=16)
print(fit.x[3]/2, np.sum(fit.fun**2)/len(z), model(fit.x)[2])
```

This gives an arc length near $0.7999964374$ radians and a mean squared distance near $0.00527700104$. The fitted sphere midpoint maps back by $z=(x+iy)/(1+z_{\rm sphere})$.

## Alternatives

The [hierarchical geodesic polynomial model](https://pmc.ncbi.nlm.nih.gov/articles/PMC10323213/) addresses curved trajectories and repeated observations within subjects. [Retraction-based regression](https://arxiv.org/abs/2606.02116) explores less costly alternatives to exponential maps on general manifolds. Here the exponential is available in closed form. Subject-specific effects, confidence regions and acceleration models remain future work. For paired local stretch and area change in physical coordinates use [deformation maps](deformation.md).
