# A companion seen in three observables

[`joint_orbit.hpp`](include/astronomy/astrometry/joint_orbit.hpp) refines a candidate orbit using along-scan astrometry, stellar radial velocities and relative photometry. Time is measured in barycentric seconds from one reference epoch. Angles are radians. The observer must supply a common time convention, calibration, parallax factors and out-of-transit velocity measurements. The star's gravitational parameter, radius and quadratic limb law are fixed. For the broader problem see [EXOFASTv2](https://arxiv.org/abs/1907.09480) and the [argument-of-periastron convention](https://arxiv.org/abs/2212.06966).

## One orbit, three predictions

The ascending node here is the companion crossing **towards** the observer, at a position angle measured east from north. The other node differs by π. Write $h=e\cos\omega$, $k=e\sin\omega$, $\ell=M+\omega$. These are companion elements. Even a circular orbit has a well-defined mean longitude. The relative semimajor axis follows $n^2a^3=GM_\star(1+q)$ with the mass ratio $q=M_p/M_\star$. In the orbital plane rotate $(\cos E-e,\sqrt{1-e^2}\sin E)$ by $\omega$ to get $(x,y)$.

- The companion projects to $a(x,y\cos i)$ in axes aligned with the node. Rotate into north and east and multiply by $-q/(1+q)$ for the stellar reflex displacement. This assumes negligible companion luminosity. Expressed in AU the displacement adds directly to the two parallax factors.
- A positive spectroscopic velocity means recession of the **star**. Its orbital term is $a q\dot y\sin i/(1+q)$. In the circular case the term passes through zero at mid-transit.
- Whenever $y\sin i>0$, the projected separation in stellar radii sets the occulted light. Integrate over the finite exposure by equal midpoint samples. The stellar disc, limb darkening and ingress are handled by [the transit library](../transits/include/astronomy/transits/light.hpp).

## Fitting and interpreting a result

```cpp
#include <astronomy/astrometry/joint_orbit.hpp>
namespace aa = astronomy::astrometry;

aa::JointFit refine(const aa::BinaryData& observations, aa::Companion seed) {
  auto fit = aa::fit_joint(observations, seed);
  if (!fit.converged) throw std::runtime_error("try another orbital seed");
  return fit;
}
```

Provide a candidate near the correct period and transit phase. Group numbers for velocities and brightness each start at zero and are contiguous. At each nonlinear trial, a single weighted QR fit determines position, proper motion, parallax, velocity offsets per instrument and flux normalizations per light-curve group. The eight orbital parameters vary together through damped least squares. The log coordinates for period, mass ratio and radius ratio preserve positivity. A non-transiting trial can leave radius unconstrained. A singular final Jacobian raises an error.

The covariance includes correlations with the nuisance parameters. Its rows follow `Companion`, then east and north position, east and north proper motion, parallax, velocity offsets and flux scales. Use it only locally at a converged interior solution, with independent Gaussian measurement errors. Inspect parallax and all offsets and scales. Unconstrained linear solutions can be physically unusable. Different period aliases, stellar-parameter uncertainty, changes in photocentre during transit, light travel time, activity, dilution, spectroscopic line distortions and instrument correlations are outside this model.

The [test](tests/check_joint_orbit.cpp) generates a six-day eccentric orbit using bisection and true anomaly and checks the circular limit against the separate transit model. It fits 80 scans, 48 velocities from two groups and 165 fluxes in three transits. On 32 independent noise draws the nominal 95% mass-ratio interval contained the injected mass ratio 31 times. Held-out velocities use later epochs without another fit. [Follow-up tests](followup.md) address trial selection and cadence separately.
