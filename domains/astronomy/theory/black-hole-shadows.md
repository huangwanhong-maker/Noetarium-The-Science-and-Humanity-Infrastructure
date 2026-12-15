---
title: The Shadows of Black Holes
status: draft
implemented-by:
  - domains/astronomy/black_holes/
  - foundations/physis/gravitation/include/physis/gravitation/kerr.hpp
references: [Bardeen1973, BardeenPressTeukolsky1972, Teo2003, EHT2019a, EHT2019f, EHT2022a, GRAVITY2019]
---

# The Shadows of Black Holes

A black hole in front of a bright background is seen as a dark disc, its shadow. Light that passes close enough is captured, and the edge of the dark region is made of light that has wound almost indefinitely near the unstable photon orbits before escaping. The shadow's size depends on the hole's mass in proportion and on its spin and the direction it is seen from only a little. So an image of the light about a hole weighs it, if the distance is known.

The general results are physis's ([decision 0032](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0032-orbits-and-light-about-a-kerr-black-hole.md)); what is here are the holes. Lengths in units of $M = GM/c^2$; $\theta_g = GM/(c^2 D)$ is that length seen at distance $D$.

## 1. The Shadow's Size

**Proposition 1 (bounds on the shadow).** A hole that does not spin casts a circular shadow of diameter $2\sqrt{27}\,M = 10.392\,M$. An extreme hole ($a \to M$) seen from its axis casts a circle of diameter $4(1+\sqrt2)\,M = 9.657\,M$.

*Proof.* For $a = 0$ every photon orbit is at $r = 3M$, with $\xi^2 + \eta = 27M^2$, and the edge $\alpha^2 + \beta^2 = \xi^2 + \eta + a^2\cos^2\theta_o$ is the circle of radius $\sqrt{27}M$. On the axis only the orbit with $\xi = 0$ reaches the observer, and the shadow is a circle of radius $(\eta + a^2)^{1/2}$ there. At $a = M$, $\xi = 0$ where $(r - M)(r^2 - 2Mr - M^2) = 0$, at $r = (1+\sqrt2)M$, and there $\eta + a^2 = 4(3 + 2\sqrt2)M^2$, whose root is $2(1+\sqrt2)M$. ∎

On a grid of spins from 0 to 0.9999 and inclinations from 1° to 90°, the mean diameter $2(A/\pi)^{1/2}$ lies between these two values. So the mass and the distance fix the shadow's size to within 7%, whatever the spin. Spin flattens the shadow on the side whose photons turn with the hole and shifts it the other way. Seen from the equator, its height stays $2\sqrt{27}M$ (physis's `kerr.hpp`).

| $a/M$ | seen at 17° | seen at 90° | width at 90° | centroid shift at 90° |
|---|---|---|---|---|
| 0 | 10.392 | 10.392 | 10.392 | 0 |
| 0.5 | 10.247 | 10.315 | 10.234 | 1.016 |
| 0.9 | 9.849 | 10.067 | 9.677 | 1.933 |
| 0.99 | 9.690 | 9.911 | 9.235 | 2.221 |

(mean diameters and widths in $M$.)

## 2. The Two Images

What the Event Horizon Telescope measures is a ring of light, the emission of hot gas about the shadow, not the shadow itself. How much larger the ring is depends on where the gas emits. The collaboration calibrates that on simulated images, which this domain does not reproduce.

| | M87* | Sgr A* |
|---|---|---|
| ring diameter (68%) | 42 ± 3 μas | 51.8 ± 2.3 μas |
| mass | (6.5 ± 0.2 ± 0.7) × 10⁹ $M_\odot$ | ~4 × 10⁶ $M_\odot$ |
| distance | 16.8 (+0.8, −0.7) Mpc | 8178 ± 13 ± 22 pc |
| $\theta_g$ | 3.82 μas (the paper: 3.8 ± 0.4) | 4.83 μas |
| Kerr shadow, every spin | 36.9 to 39.7 μas | 46.6 to 50.2 μas |
| ring / greatest shadow | 1.058 | 1.032 |

Sources: EHT 2019, ApJ 875, L1 and L6, for M87*; EHT 2022, ApJL 930, L12, for Sgr A*'s ring and mass; GRAVITY Collaboration 2019, A&A 625, L10, for its distance.

In both, the shadow of the stated mass and distance lies inside the ring, and the largest one, without spin, lies within the ring's 68% interval. The rings are larger than every Kerr shadow by a few percent, as emission about a shadow would be. Read the other way, as if the ring were the shadow of a hole without spin, M87*'s mass would be $6.88 \times 10^9\,M_\odot$, within the paper's systematic interval. For M87* this is consistency, not a measurement: the mass Paper VI states was itself inferred from the ring.

## 3. What Is Not Done

- Images: light from a thin disc or hot gas traced to the observer, which would give the ring and not only the shadow, and the calibration of ring to $\theta_g$.
- The shape of the ring (its asymmetry, which tells the spin's direction) set against the images.
- Distances and masses with their full errors carried into the comparison.

## 4. References

- Bardeen, J. M. (1973), Timelike and null geodesics in the Kerr metric, in C. DeWitt and B. S. DeWitt (eds.), *Black Holes (Les Houches 1972)*, Gordon and Breach, 215.
- Bardeen, J. M., Press, W. H. and Teukolsky, S. A. (1972), Rotating black holes, *ApJ* 178, 347.
- Event Horizon Telescope Collaboration (2019), First M87 Event Horizon Telescope results. I. The shadow of the supermassive black hole, *ApJ* 875, L1; VI. The shadow and mass of the central black hole, *ApJ* 875, L6.
- Event Horizon Telescope Collaboration (2022), First Sagittarius A* Event Horizon Telescope results. I. The shadow of the supermassive black hole in the center of the Milky Way, *ApJL* 930, L12.
- GRAVITY Collaboration (2019), A geometric distance measurement to the Galactic Center black hole with 0.3% uncertainty, *A&A* 625, L10.
- Teo, E. (2003), Spherical photon orbits around a Kerr black hole, *Gen. Rel. Grav.* 35, 1909.
