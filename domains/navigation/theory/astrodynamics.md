# Astrodynamics: Orbits Designed, Flown, Met and Found

*Status: draft (2026-12-17; [ADR 0254](../../../development/decisions/0254-astrodynamics.md), proposed).* The note says what the modules `satellites`, `interplanetary` and `cislunar` compute, proves the few results of their own, and states how far each is to be trusted. The laws that name no body are physis's, in its [decision 0034](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0034-the-mechanics-of-flight-in-space.md).

## 1. One Field, Four Questions

A spacecraft's state $x = (r, v) \in \mathbb R^6$ moves by $x' = f(t, x)$. Everything here is one of four questions asked of $f$ and its flow $\varphi$:

- **Design:** which initial state has the properties wanted?
- **Prediction:** where will it be, and what will it see or meet?
- **Correction:** what change of velocity brings it where it should be?
- **Determination:** which initial state agrees with what was measured?

The last three need the derivative $\Phi(t, t_0) = \partial \varphi / \partial x_0$. A field is written once over its number type, so that $\Phi$ comes from the same code by automatic differentiation.

## 2. About the Earth

### 2.1 The Forces

In the GCRF, about the Earth's centre, with their sizes as the checks find them:

| Force | Size | Model |
|---|---|---|
| the Earth's attraction | $\mu/r^2$ and its harmonics | EGM96, kept to degree 4 in the code and read to any degree from its file |
| beyond degree 4, at 420 km | $2 \times 10^{-4}$ m/s² | the file |
| the Moon, at geostationary height | $5 \times 10^{-6}$ m/s² | a point at DE440's place |
| the Sun, there | $2 \times 10^{-6}$ m/s² | the same |
| sunlight at 0.02 m²/kg, there | $9 \times 10^{-8}$ m/s² | a flat pressure, with a conical shadow |
| relativity | some $10^{-10}$ m/s² there | Schwarzschild's term |
| air | $\tfrac12 \rho B v^2$ | a table of shells in the height alone |

*Caveat.* The density of the air above 200 km varies severalfold with the Sun's activity and by day and night, and the table does not know it. A lifetime or a decay computed here is an order of magnitude. Tides of the solid Earth and the oceans, the Earth's reflected light and the change of the harmonics in time are left out: some metres in a day at low heights.

### 2.2 Orbits That Come Back

$J_2$ turns the node at $\dot\Omega = -\tfrac32 n J_2 (R/p)^2 \cos i$. An orbit is *sun-synchronous* when $\dot\Omega = 2\pi$ a tropical year. Its track *repeats* after $N$ revolutions in $D$ nodal days when $N P_\Omega(\omega_\oplus - \dot\Omega) = 2\pi D$, with $P_\Omega$ the nodal period. Two equations fix $a$ and $i$. For $N = 233$, $D = 16$ they give $a = 7077.72$ km and $i = 98.19°$; Landsat 8's published mean motion gives 7077.74 km.

### 2.3 Meeting Others

Two objects that pass quickly do so on straight lines, and only their errors in the plane normal to the relative velocity $w$ matter: the error along $w$ changes when they pass, not how near. With the joint covariance projected there as $C$, the miss $m$ and the sum of the radii $\rho$, the probability of collision is that of a normal point in a disc, $P = \int_{|x| \le \rho} \mathcal N(x; m, C)\,dx$.

**Remark.** $P \to 0$ as $C \to \infty$: a poor orbit makes a collision look unlikely. So the greatest $P$ over all scalings of $C$ is reported beside it.

**Proposition 1** (the least impulse). *Let an impulse $u$ given earlier move the miss by $Mu$, $M$ the $2 \times 3$ block of $\Phi$ projected on the plane, of rank 2. The least $u$ that brings the miss to $k$ deviations, $(m + Mu)^T C^{-1} (m + Mu) = k^2$, satisfies $u = \lambda M^T C^{-1}(m + Mu)$ for one number $\lambda$.*

*Proof.* The constraint's gradient in $u$, $2M^T C^{-1}(m + Mu)$, vanishes only where $m + Mu = 0$, since $M^T$ is injective; there the constraint fails for $k > 0$. So Lagrange's condition holds at the least. ∎

Given half a revolution and more before, the impulse found lies nearly along the velocity (0.993 of it in the checks' example), since a change of period accumulates.

### 2.4 Finding an Orbit

The state at an epoch is fitted to ranges, their rates and angles by least squares, with $\Phi$ from the same forces. Its covariance is $(H^T W H)^{-1}$. The checks repeat the fit on fresh noise: the true state lies within the covariance stated, and the residuals have the noise's size. *What that does not show* is an error of the forces themselves, which a real orbit has and its formal covariance does not know.

## 3. Between the Planets

A leg between two planets is a conic about the Sun, found by Lambert's problem from DE440's places. What is asked of a launcher is $C_3 = |v_\infty|^2$. From nothing but the published dates of flown missions:

| Mission | Computed | Flown |
|---|---|---|
| Mars 2020 | $C_3$ = 14.57 km²/s² | 14.5 |
| New Horizons | $C_3$ = 158.8 km²/s² | 157.75 |
| New Horizons at Jupiter | 2.33 million km | 2.305 |
| New Horizons at Pluto | 13.775 km/s | 13.78 |
| Voyager 2 at Jupiter | 694,800 km | 721,670 |
| Voyager 2 at Saturn | 156,800 km | 161,000 |
| Voyager 2 at Uranus | 107,230 km | 107,000 |

The differences, a few hundredths, are the patched conic's: the planet's pull acts for weeks and not at a point.

**Proposition 2** (the leg back to the same planet). *Let a planet be at $r_1$ at $t_1$ and at $r_1 + \delta$ at $t_2 = t_1 + T$, and let the spacecraft's orbit joining them make less than one whole turn, its period $P$ near $T$. Then, as $\delta \to 0$,*
$$ v_1 = -\frac{\delta}{P - T}\,\bigl(1 + O(P - T)\bigr), \qquad P > T. $$
*So the direction of departure is that of the gap $\delta$ reversed, and the size of $v_1$ then fixes $P - T$.*

*Proof.* The spacecraft returns to $r_1$ with velocity $v_1$ at $t_1 + P$. Going back from there by $P - T$, its place at $t_2$ is $r_1 - (P - T)v_1 + O((P - T)^2)$, which is $r_1 + \delta$. ∎

The gap has two parts, $\delta = d + V\tau$: the planet's motion at its velocity $V$ in the time $\tau$ by which $T$ differs from a whole number of its years, and the drift $d$ by which its place does not close in those years. For $|V\tau| \gg |d|$ the spacecraft can only leave along $V$. Every other direction of the resonant family, which in truth are all open to a flyby, is squeezed into the dates for which $|V\tau| \lesssim |d|$, some minutes in fifteen months, and only those in the plane of $d$ and $V$ are there.

**What this does to a benchmark.** ESA's Cassini problem (GTOP) asks for the cheapest tour Earth–Venus–Venus–Earth–Jupiter–Saturn. Its published best, 4.9307 km/s, has 449.386 days from Venus to Venus: two of its years. GTOP's planets move by mean elements referred to the equinox *of date*, whose motion adds a drift that no planet has. On such elements the search here finds 4.9307 km/s with the same 449.385874 days. There the drift $d$ in two years is 1,260 km. On DE440, at about the same date, it is 817 km and directed otherwise, and the best found is 5.304 km/s, by a search over the whole box that most restarts agree on (four of six in the checks). So the record belongs to its ephemeris. A tour with a resonant leg should be stated by its flyby (`deep_tour`), whose periapsis and plane name the orbit, and not by its dates.

## 4. Among the Earth, the Moon and the Sun

The restricted problem of three bodies has periodic orbits; the true system has none, since the Moon's distance changes by a tenth in a month and the Sun pulls. Its orbits are guesses: laid on the true Earth and Moon in their pulsating, turning frame, cut into nodes, and the gaps closed by Newton's method with the least change of all the nodes.

For the halo orbit that turns nine times in two synodic months, chosen for NASA's Gateway, the checks carry 36 turns, 236 days:

- the gaps close to 0.02 mm and a thousandth of a micrometre a second;
- its perilunes are 3,360 km from the Moon's centre in the mean, between 2,810 and 3,830 km;
- the periodic orbit's own state, flown alone in the same field, keeps near it for four turns and then leaves.

*Caveat.* The least change holds nothing but continuity. A planner who wants each perilune at one height, or no eclipse, adds those conditions as rows of the system. The field takes every body as a point, and the Moon's own harmonics, about $10^{-5}$ m/s² near perilune, are not in it.

### 4.1 Impulsive station-keeping

[`stationkeeping.hpp`](../cislunar/include/navigation/cislunar/stationkeeping.hpp) tracks a time-tagged path such as the output of `carry`. The reference can be nonperiodic. Write $x_k$ for the difference between the estimated state and reference $s_k$ just before the impulse $u_k$. Let $E$ insert a velocity vector into the last three state components. The linearized error equation on each arc is

$$x_{k+1} = A_k (x_k + E u_k) + d_k, \qquad
 A_k = D\varphi_k(s_k), \quad d_k=\varphi_k(s_k)-s_{k+1}.$$

The defect $d_k$ matters when adjacent reference states do not join exactly. Given positive position, velocity and impulse scales $a,b,c$, minimize the sum of $x_{k+1}^T Qx_{k+1} + u_k^TRu_k$ with $Q=\mathrm{diag}(a^{-2}I_3,b^{-2}I_3)$ and $R=c^{-2}I_3$. The penalty applies at each arrival. Use metres, m/s and m/s with `AmongBodies`, and matching canonical units in a rotating restricted problem.

Suppose the cost beyond arrival is $y^T P y + 2p^T y + C$, starting from zero at the end. Put $W=Q+P$, $G=A^TWA$, $h=Wd+p$, $H=R+E^TGE$. Since $H$ is positive definite, stationarity gives the unique impulse

$$u=-H^{-1}E^TA^T h - Kx, \qquad K=H^{-1}E^TG.$$

Substitution gives the preceding quadratic and linear terms $F^T W F + K^T R K$ and $F^T h$ with $F=A(I-EK)$. This is a finite-horizon linear quadratic regulator. The implementation uses Cholesky solves and the state transition from the same field used to propagate the path. For context see the [classical target-point method](https://ntrs.nasa.gov/citations/19900065978), [finite-horizon nonlinear tracking](https://arxiv.org/abs/2507.19928) and [Floquet-mode weighting](https://arxiv.org/abs/2606.14426). Nonlinear constrained optimization and phase-dependent weighting remain open.

```cpp
#include <navigation/cislunar/stationkeeping.hpp>
namespace nc = navigation::cislunar;

nc::State track(const nc::AmongBodies& field, const nc::Nodes& path, nc::State state) {
  const auto plan = nc::stationkeeping(field, path, {100, 0.002, 0.005});
  for (std::size_t i = 0; i < plan.corrections.size(); ++i) {
    const auto dv = plan.corrections[i].command(state);
    for (std::size_t j = 0; j < 3; ++j) state[3 + j] += dv[j];
    state = nc::dynamics::flow<6>(field, plan.times[i], state, plan.times[i+1], nc::PRECISION).x;
  }
  return state;
}
```

`tracking_covariance` takes independent initial component errors, fresh independent estimation errors of covariance $V$ and independent impulse errors of covariance $U$. It propagates the full state covariance

$$\Sigma_{k+1}=F\Sigma_k F^T+(F-A)V(F-A)^T + (AE)U(AE)^T.$$

A state estimator with memory generally couples estimation errors to the trajectory. Such a simulation needs their joint covariance. The calculation here excludes navigation latency, actuator constraints, unmodelled forces and linearization failure at large offsets. The [data-free tests](../cislunar/tests/check_stationkeeping.cpp) check both the optimum and the dispersion against closed forms and track an unstable Lyapunov orbit. The [DE440 test](../cislunar/tests/check_cislunar.cpp) flies four turns with ideal impulses and perfect state information. Its small residual measures numerical tracking within the shared model.

### 4.2 Powered interplanetary legs

[Finite-thrust legs](../interplanetary/low_thrust.md) now complement the patched conics of §3. Endpoints come from the ephemeris. A piecewise constant thrust vector drives a variable-mass spacecraft between them in a heliocentric point-mass field. A separate replay tests arrival. The comparison with modified equinoctial propagation uses the same physical assumptions.

## 5. References

- Battin, R. H. (1999). *An Introduction to the Mathematics and Methods of Astrodynamics*. AIAA.
- Foster, J. L. and Estes, H. S. (1992). *A Parametric Analysis of Orbital Debris Collision Probability and Maneuver Rate for Space Vehicles*. NASA JSC-25898.
- Izzo, D. (2010). Global optimization and space pruning for spacecraft trajectory design. In Conway (ed.), *Spacecraft Trajectory Optimization*. Cambridge.
- Lemoine, F. G. et al. (1998). *The Development of the Joint NASA GSFC and NIMA Geopotential Model EGM96*. NASA/TP-1998-206861.
- Montenbruck, O. and Gill, E. (2000). *Satellite Orbits*. Springer.
- Park, R. S. et al. (2021). The JPL planetary and lunar ephemerides DE440 and DE441. *Astron. J.* 161, 105.
- Strange, N. J. and Longuski, J. M. (2002). Graphical method for gravity-assist trajectory design. *J. Spacecr. Rockets* 39, 9.
- Vallado, D. A. (2013). *Fundamentals of Astrodynamics and Applications*, 4th ed. Microcosm.
- Vinkó, T. and Izzo, D. (2008). *Global Optimisation Heuristics and Test Problems for Preliminary Spacecraft Trajectory Design*. ESA ACT-TNT-MAD-GTOP01.
- Zimovan, E. M., Howell, K. C. and Davis, D. C. (2017). Near rectilinear halo orbits and their application in cis-lunar space. 3rd IAA Conference on Dynamics and Control of Space Systems.

## 6. Open Questions

1. The solid tides, the ocean's and a density of the air that knows the Sun's activity (NRLMSIS, JB2008), which a satellite's orbit to metres over days needs.
2. Multi-leg powered tours with encounters, variable thrust, power and eclipse constraints.
3. Constrained station-keeping with feedback from actual tracking and correlated errors.
4. Extend [coorbital diagnostics and numerical frequencies](../../astronomy/celestial_dynamics/) to the continuation of invariant tori in ephemeris dynamics.
