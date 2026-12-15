---
title: The Grey Surface of a Star and Its Limb
status: draft
implemented-by:
  - domains/astronomy/stars/include/astronomy/stars/atmospheres.hpp
  - foundations/physis/radiation/include/physis/radiation/h_function.hpp
  - foundations/physis/radiation/include/physis/radiation/milne.hpp
references: [Hopf1934, Chandrasekhar1960, ClaretBloemen2011, IAU2015B3]
---

# The Grey Surface of a Star and Its Limb

The light of a star comes from a layer thin beside its radius, the atmosphere, whose structure is fixed by the flux the star carries outward. This note sets out the one model of that layer that is solved exactly, the grey atmosphere. It covers what the model says of a star's surface temperature and of the darkening of its limb, and what follows for the transits of planets, whose depth and shape the limb sets.

The general results are physis's ([decision 0033](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0033-the-grey-atmosphere-and-the-h-function.md)); what is here are stars and the transits across them.

## 1. The Model

**Definition 1 (effective temperature).** A star of luminosity L and radius R has the effective temperature T_eff given by L = 4πR²σT_eff⁴: the temperature of a black body that would let out the same flux, σT_eff⁴, through each unit of surface. For the Sun the IAU fixes the nominal value 5772 K (IAU 2015 Resolution B3).

**Definition 2 (grey atmosphere).** A plane-parallel layer, semi-infinite, has these properties:
- its opacity is the same at every frequency (grey);
- every point emits as a black body at its own temperature (local thermodynamic equilibrium);
- it absorbs at each depth what it emits (radiative equilibrium), so that the flux σT_eff⁴ is the same at every optical depth τ.

Depth is measured as optical depth τ, inward from the surface; direction as μ = cos θ from the outward normal.

**Theorem (Milne's problem; Hopf 1934, Chandrasekhar 1960).** The grey atmosphere's temperature is
$$T^4(\tau) = \tfrac34\,T_{\rm eff}^4\,\bigl(\tau + q(\tau)\bigr),$$
with Hopf's function q bounded and rising from q(0) = 1/√3 to Hopf's constant q(∞) = 0.7104460896. The intensity leaving its surface is
$$I(0,\mu) = \frac{\sqrt3}{4\pi}\,\sigma T_{\rm eff}^4\,H(\mu),$$
with H Chandrasekhar's H-function of conservative isotropic scattering.

physis computes H from its explicit integral, and q from an integral over H. Its checks hold that form of q to the two things it must satisfy: q(0) = 1/√3, and the emergent intensity of the temperatures above, which must equal the theorem's at every μ. They hold within 10⁻¹⁴. The source of that form of q was not checked; the computation is what stands behind it.

*Remark (Eddington's approximation).* Taking the second moment of the intensity as a third of the mean intensity, as it is deep inside, puts q = 2/3 at every depth. It is the approximation of the textbooks, and what follows measures it against the exact solution.

## 2. The Temperature

| τ | q(τ) | T/T_eff, exact | T/T_eff, Eddington |
|---|---|---|---|
| 0 | 0.577350 = 1/√3 | 0.81119 | 0.84090 |
| 0.1 | 0.627919 | 0.85958 | 0.87080 |
| 0.5 | 0.680294 | 0.96998 | 0.96717 |
| 1 | 0.698539 | 1.06239 | 1.05737 |
| 2 | 0.707917 | 1.19378 | 1.18921 |
| ∞ | 0.710446 | — | — |

**Proposition 1.** The exact surface is cooler than Eddington's, T(0) = (√3/4)^{1/4} T_eff = 0.8112 T_eff against 2^{−1/4} T_eff = 0.8409 T_eff. The exact atmosphere is hotter than Eddington's deeper than τ = 0.3305, where q = 2/3.

*Proof.* T⁴ is increasing in q at fixed τ, q rises through 2/3 once (q is increasing, from 0.5774 to 0.7104), and the crossing is found by bisection on physis's q. ∎

For the Sun, the grey surface stands at 0.8112 × 5772 K = 4682.2 K (`grey_surface_temperature`, a check).

## 3. The Limb

Toward the limb one looks obliquely into the layer, so that the light comes from shallower and cooler depths: the disc darkens, as I(0, μ)/I(0, 1) = H(μ)/H(1).

| μ | exact, H(μ)/H(1) | its quadratic law | Eddington, (2 + 3μ)/5 | Kepler's band, Sun-like (0.40, 0.26) |
|---|---|---|---|---|
| 0 (the limb) | 0.343901 | 0.366113 | 0.4 | 0.34 |
| 0.1 | 0.428966 | 0.432580 | 0.46 | 0.4294 |
| 0.5 | 0.692197 | 0.691606 | 0.7 | 0.735 |
| 1 (the centre) | 1 | 1 | 1 | 1 |

The quadratic law 1 − u₁(1 − μ) − u₂(1 − μ)² that fits the exact limb by least squares over the disc's area is u₁ = 0.59969, u₂ = 0.03420 (physis's `grey_quadratic_limb_law`, in closed form in the moments of H). It is almost Eddington's linear law with u = 3/5. It misses most at the limb itself, where H(μ) − 1 = O(μ ln μ) falls more steeply than any polynomial: 0.366 against 0.344. Its root mean square departure over the disc is 1.1 × 10⁻³.

**Proposition 2.** The grey disc's total light, as a multiple of its central intensity, is ∫₀¹ I 2πr dr = 2π ∫₀¹ (H(μ)/H(1)) μ dμ = 4π/(√3 H(1)) = 2.49507. A small planet of radius k (in stellar radii) at the disc's centre therefore takes k² π/2.49507 = 1.2591 k² of the light: 26% more than its share of the area.

*Proof.* r dr = −μ dμ on the disc, and α₁ = ∫₀¹ Hμ dμ = 2/√3 in conservative scattering. ∎

## 4. A Transit Across a Grey Star

`GreyLimb` gives the exact limb to the transits' `light_lost`, which integrates any law. The light curves of a planet crossing the centre of a grey star were compared with those of the laws that stand in for it, as the greatest difference in the fraction of light over the whole transit:

| k | depth at the centre | its quadratic law | Eddington's | Sun-like in Kepler's band |
|---|---|---|---|---|
| 0.01 | 1.2591 × 10⁻⁴ | 0.36 ppm | 3.0 ppm | 4.5 ppm |
| 0.1 | 1.2572 × 10⁻² | 12 ppm | 105 ppm | 438 ppm |
| 0.3 | 1.1174 × 10⁻¹ | 45 ppm | 787 ppm | 3452 ppm |

The checks hold the first column of differences (`check_astronomy_stars_atmospheres`). Two things follow:
- A quadratic law reproduces a grey star's transit to about a thousandth of the depth: the form of the law is not where a transit's model fails.
- The Sun-like law, a band's coefficients from a model atmosphere at each frequency, is a different limb, brighter at mid-disc. The grey limb is the light summed over frequency, and a band is not that sum.

## 5. Caveats

- **Grey.** A real star's opacity depends strongly on frequency (in the Sun's visible light, through the negative hydrogen ion), so its limb in a band follows that band's opacity, not the grey law. The grey model describes the light summed over frequency, and that only roughly.
- **Plane-parallel.** Near the limb of a giant star the layer's curvature matters; the model ignores it.
- **Local thermodynamic equilibrium and no convection.** The Sun's surface layers are convective beneath the photosphere, which the model ignores.
- **Sources.** The attribution of the integral for q(∞) to Placzek, and the origin of the form of q(τ) used, were not checked against their sources (physis's decision 0033); the computation holds both.

## 6. References

- Chandrasekhar, S. (1960). *Radiative Transfer*. Dover.
- Claret, A. and Bloemen, S. (2011). Gravity and limb-darkening coefficients for the Kepler, CoRoT, Spitzer, uvby, UBVRIJHK, and Sloan photometric systems. *A&A* 529, A75.
- Hopf, E. (1934). *Mathematical Problems of Radiative Equilibrium*. Cambridge Tracts in Mathematics and Mathematical Physics 31.
- IAU (2015). Resolution B3 on recommended nominal conversion constants for selected solar and planetary properties.
