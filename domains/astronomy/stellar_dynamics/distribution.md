# Reconstructing a stellar distribution function

Given a steady spherical tracer density $\nu(r)$ in a potential $\Phi(r)$, several distributions of orbital angular momentum may give the same density. [`distribution.hpp`](include/astronomy/stellar_dynamics/distribution.hpp) implements isotropic Eddington inversion and its Osipkov–Merritt generalization. It predicts the shape of a velocity profile, including a finite escape speed, without fitting a Gaussian. Use C++20 and `astronomy::stellar_dynamics`.

```cpp
#include <astronomy/stellar_dynamics/distribution.hpp>
#include <iostream>

int main() {
  using namespace astronomy::stellar_dynamics;
  // GM, length scale, total tracer count, anisotropy radius
  auto model = SphericalDF::plummer_model(1,1,1,1.3);
  auto local = model.reconstruct(1);
  auto profile = model.projected(.8,.38);
  std::cout << local.density << " " << local.moments.radial.second << "\n";
  std::cout << profile.surface_density << " " << profile.density << "\n";
}
```

Here `profile.density` is about 0.675009 per unit velocity, conditional on projected radius 0.8. Use `VelocityChannel::sky_radial` or `sky_tangential` for the two proper-motion directions, also expressed in physical velocity units. Distance, aperture, measurement error and selection enter separately in an observation model.

## Convention and inversion

Use consistent mass, length and time units and set $\Phi(\infty)=0$. The relative potential $\Psi=-\Phi$ is positive. With anisotropy radius $r_a$, write $A=1+r^2/r_a^2$, $Q=\Psi-(v_r^2+A v_t^2)/2$, where $v_t$ is the magnitude of the two tangential components. Isotropy is the default $r_a=\infty$. The model assumes $f=f(Q)$ and gives $\beta(r)=1-1/A$.

The augmented density $h(\Psi)=A\nu(r)$ must vanish at zero. Rescaling the two tangential velocities by $\sqrt A$ makes the integration spherical. For $Q>0$ the Abel inverse is

$$
f(Q)=\frac{1}{\sqrt{8}\,\pi^2}
\left[\frac{h'(0)}{\sqrt Q}+\int_0^Q\frac{h''(\Psi)}{\sqrt{Q-\Psi}}\,d\Psi\right].
$$

The [galpy reference](https://docs.galpy.org/en/latest/reference/dfeddington.html) gives the conventional inversion. This implementation retains the boundary term. Supply `AugmentedDensity` with value and second derivative as functions of **relative potential**, slope at zero, maximum binding and a length scale for sightline integration. The caller is responsible for matching the tracer profile to the potential. The built-in models use equal scale lengths for the tracer and gravitating matter. The tracer normalization can differ from the mass.

* For the Plummer model, $x=\Psi a/(GM)$ and $k=a^2/r_a^2$ give $h\propto (1-k)x^5+kx^3$. At $r_a/a=3/4$ the distribution first reaches zero at maximum binding. For smaller radii it becomes negative at high binding.
* For the Hernquist cusp, $h\propto x^4/(1-x)+kx^2(1-x)$. The density diverges at the origin and the on-axis projected column is infinite. The solver rejects the singular endpoints. Near maximum binding it evaluates the derivative using the distance to the pole. Quadrature panels grow geometrically from angular width $\sqrt{(\Psi_{\max}-Q)/Q}$ after substituting $\Psi=Q\cos^2\theta$. Near the central sightline the first depth panels resolve the projected radius.

`distribution` and `cumulative` return signed $f(Q)$ and $F(Q)=\int_0^Q f(q)dq$, zero outside the bound region on the low-energy side. The latter integrates the Abel kernel analytically before quadrature. `phase_density` and `reconstruct` reject encountered negative values. A positive integral or a grid of positive samples does not prove positivity everywhere. Recheck convergence by increasing the quadrature order and the number of sightline panels for sharp cutoffs and high velocities.

## Going back to data

`reconstruct(r)` integrates the recovered distribution over velocity space. It returns the density, both radial and one-component tangential second and fourth moments, and their mixed fourth moment. Compare these with the [Jeans solution](README.md#from-a-mass-profile-to-observable-velocities) for the same potential, tracer and anisotropy.

For one velocity component $v$ along an axis with radial direction cosine $\mu$, set $D=\mu^2+(1-\mu^2)/A$. Integrating the two unmeasured velocities gives

$$
p(r,v,\mu)=\frac{2\pi}{A\sqrt D}F\left(\Psi-\frac{v^2}{2D}\right).
$$

`marginal` returns this local number density per unit velocity. `projected(R,v,axis,panels)` integrates it over depth $z$ with $r=\sqrt{R^2+z^2}$ and divides by the independently integrated surface density. The corresponding direction cosines are $z/r$, $R/r$ and zero. A negative distribution can still integrate to a positive marginal. Inspect the distribution itself before using any projected likelihood.

## Verification and current research

The [checks](tests/check_distribution.cpp) compare analytic Plummer and Hernquist inversions, a linear density whose entire distribution comes from the boundary term, and the sign change at critical anisotropy. The [SciPy calculation](tests/distribution_reference.py) directly integrates the two unmeasured velocities and depth for three directions. Numerical integrals of the resulting profiles reproduce independently calculated projected Jeans moments.

The six anisotropic reference values use galpy 1.12.2. Its Hernquist potential takes twice the total mass as its amplitude. The following code reproduces the comparison in natural units.

```python
import numpy as np
from galpy.df import osipkovmerrittdf
from galpy.potential import HernquistPotential, PlummerPotential

for pot in (HernquistPotential(amp=2., a=1), PlummerPotential(amp=1., b=1.)):
    df = osipkovmerrittdf(pot=pot, ra=1.3, rmax=1e6)
    print(df.fQ(np.array([.03, .22, .77])).tolist())
```

[The spherical distribution function chapter](https://galaxiesbook.org/chapters/I-04.-Equilibria-of-Collisionless-Stellar-Systems_6-Spherical-distribution-functions.html) covers anisotropy and the inverse problem. [JFlow](https://arxiv.org/abs/2505.00763) explores learning a more flexible phase-space representation from incomplete kinematics. [A 2026 study of rotating cusps](https://arxiv.org/abs/2607.17763) examines stability, a distinct issue even for positive distributions. [Relativistic Eddington inversion](https://arxiv.org/abs/2610.33150) changes the underlying field and matter assumptions. These calculations use a fixed Newtonian field and a nonrotating population.
