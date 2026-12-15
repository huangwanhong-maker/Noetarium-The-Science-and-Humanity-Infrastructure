# 0251. Astrophysics Begun: What Is Left of Stars, the Shadows of Black Holes, and the Grey Surface of a Star

- **Status:** Proposed, awaiting the user's review (2026-12-15).
- **Date:** 2026-12-15
- **Decided by:** after the search for transiting planets ([ADR 0249](0249-planets-crossing-their-stars.md)), the user asked what else astronomy could do, "and what about astrophysics". Claude proposed three steps, each small enough for this machine and each checkable against closed forms and published numbers:
  1. the stars that degenerate matter holds up;
  2. the shadows of black holes, set against the two the Event Horizon Telescope imaged;
  3. the grey atmosphere and the darkening of a star's limb, which the transits presume.

  The user answered "So, proceed in an good order." The choices recorded in §2 are Claude's.
- **Relates to:**
  - [ADR 0026](0026-domains-as-libraries.md): the domain; astrophysics is the astronomy domain's, as the README's §4.5 has it, so no domain is founded;
  - [ADR 0249](0249-planets-crossing-their-stars.md): the transits, whose limb law the third step examines;
  - physis's decisions [0031](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0031-cold-matter-and-stars-in-equilibrium.md), [0032](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0032-orbits-and-light-about-a-kerr-black-hole.md) and [0033](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0033-the-grey-atmosphere-and-the-h-function.md), all proposed: they hold the general laws.

## 1. Context

The astronomy domain knew where the bodies of the Solar System are and, since ADR 0249, how the light of a star dips when a planet crosses it. It knew nothing of what stars are. physis had the Kerr metric and geodesics, but no equation of state, no star in equilibrium and no radiative transfer: `thermodynamics` and `radiation` were planned and empty, and `gravitation` held only plans.

Each of the three steps has exact results to hold the code to, and a published measurement to set it against. None needs data beyond a few printed tables, so each runs in seconds on this machine.

## 2. Decision

### 2.1 Foundations first

Every law that names no star went to physis first.

| physis | Its decision | Content |
|---|---|---|
| `thermodynamics` (begun) | 0031 | the completely degenerate Fermi gas at any degree of relativity; cold barotropes in the enthalpy H, so that dP = ρc² dH (polytropes, piecewise polytropes, degenerate and incompressible matter), with their speed of sound |
| `gravitation` (begun) | 0031 | the Lane–Emden equation; spherical stars of any cold barotrope, Newtonian or by Tolman, Oppenheimer and Volkoff, integrated in H (Lindblom 1992); the heaviest star and the star of a given mass |
| `gravitation` | 0032 | circular orbits about a Kerr hole, the photon, marginally bound and innermost stable orbits and a thin disc's efficiency; spherical photon orbits; the shadow on a distant observer's sky at any inclination, its area by quadrature |
| `radiation` (begun) | 0033 | Chandrasekhar's H-function at any albedo; σ from the SI's constants; Milne's problem, the grey atmosphere solved exactly; Eddington's approximation and the quadratic limb law fitted to the exact one |

### 2.2 The domain's module `stars`

| Header | Content |
|---|---|
| `white_dwarfs.hpp` | white dwarfs of the degenerate electron gas with a declared composition (μ_e), Newtonian and relativistic; Chandrasekhar's mass; the heaviest relativistic star; the star of a given mass |
| `neutron_stars.hpp` | the SLy crust and the 34 fits of Read et al. (2009) as piecewise polytropes; each fit's heaviest star, its radius at 1.4 M_☉, redshift and greatest speed of sound |
| `atmospheres.hpp` | the Sun's nominal effective temperature (IAU 2015 B3); the grey surface temperature; `GreyLimb`, the grey limb as a law that the transits' `light_lost` takes |

### 2.3 The domain's module `black_holes`

`shadows.hpp`: the angular gravitational radius θ_g = GM/(c²D), the shadow's diameter for any spin and inclination and its range over them, and the two imaged holes with their published rings, masses and distances: M87* (EHT 2019, Papers I and VI) and Sgr A* (EHT 2022, Paper I, with GRAVITY 2019's distance).

### 2.4 The theory notes

The theory notes are [`theory/stars.md`](../../domains/astronomy/theory/stars.md), [`theory/black-hole-shadows.md`](../../domains/astronomy/theory/black-hole-shadows.md) and [`theory/grey-atmospheres.md`](../../domains/astronomy/theory/grey-atmospheres.md). Each states its results as propositions with proofs, and says how far the models are to be trusted.

## 3. Alternatives Considered

- **A domain of astrophysics.** Rejected: the README's §4.5 places astrophysics within astronomy. Its modules stand beside the ephemerides and transits, and may be extracted if they grow.
- **Stellar evolution or main-sequence structure first.** Rejected for now: these need opacities, nuclear rates and convection, each a large body of tabulated physics. Compact stars need only an equation of state, and their checks are exact.
- **Images of the light about a hole, by ray tracing with emission.** Deferred. The shadow is fixed by the metric alone and bounds the ring; an image depends on a model of the hot gas, which is a choice of its own.
- **Limb darkening from a model atmosphere at each frequency.** Deferred. That needs opacities. The grey atmosphere is exact, and sets the scale against which a band's law is a departure.

## 4. Consequences

### 4.1 Checks

- **physis:**
  - decision 0031: 94 checks in four programs;
  - decision 0032: 26 checks;
  - decision 0033: 41 checks in two programs;
  - the whole of physis: 111 of 111 programs pass.
- **The astronomy domain:**
  - `stars`: 38 checks in three programs;
  - `black_holes`: 11 checks.

### 4.2 What the models show

- **White dwarfs.**
  - Chandrasekhar's mass is 1.4563 M_☉ for μ_e = 2.
  - General relativity stops the family at 0.97275 of it, at a central density of 2.31 × 10¹⁰ g/cm³ (`theory/stars.md` §1).
- **Neutron stars.**
  - The 34 fits reproduce Read et al.'s Table III: the heaviest masses within 7.2 × 10⁻⁴, the radii at 1.4 M_☉ within 9.1 × 10⁻⁴.
  - The heaviest stars range from 1.37 M_☉ (GS1) to 2.75 M_☉ (MS1).
  - The radii at 1.4 M_☉ range from 9.2 km (AP1) to 16.0 km (PS).
  - Eight fits let sound travel faster than light within their heaviest stars, WFF1 at 1.28 c.
- **Black holes.**
  - The shadow's mean diameter lies between 4(1 + √2) M and 2√27 M for every spin and inclination. Seen from the equator its height is 2√27 M at every spin (physis's decision 0032).
  - Each imaged ring is larger than every Kerr shadow of its stated mass and distance: 1.058 times the largest for M87* and 1.032 for Sgr A*. The largest shadow lies within each ring's 68% interval.
  - Read as the shadow itself, M87*'s ring would give 6.88 × 10⁹ M_☉, within the paper's (6.5 ± 0.2 statistical ± 0.7 systematic) × 10⁹.
- **The grey surface.**
  - The surface stands at 0.8112 T_eff, so the grey Sun's is at 4682 K.
  - The limb falls to 0.3439 of the centre.
  - The best quadratic law is nearly Eddington's linear 3/5. It reproduces a transit across a grey star within 12 ppm for a planet of a tenth of the star's radius.
  - The Sun-like law in Kepler's band differs from the grey by 438 ppm, a band being no grey sum.

### 4.3 Found while building

- **Table II's crust.** Its constants are rounded, so its pressures jump at the joins by up to 1.2 × 10⁻⁴. The bound for each join is derived from the printed digits.
- **Continuity at the core joins.** Energy density is continuous there only through the pressure: H jumps where P does.
- **The redshift and the speed of sound.** They agree less well with the table than the masses do. They move at first order with where the maximum is placed, while the mass moves at second (`theory/stars.md`, Proposition 3).
- **GS1 and GS2.** Table III's greatest sound speeds for these two fits (0.698 and 0.687) are not reproduced: 0.805 and 0.735 at the centres of stars whose masses and redshifts do agree. This is left open.
- **The shadow's edge.** It was first sampled clockwise, which the shoelace check found.
- **Hopf's function.** The form of q(τ) remembered first had the wrong constant. It was corrected and verified independently before any code was written (physis's decision 0033).

### 4.4 Numbering

ADR 0250 was taken by another session's draft while this was written, so this record is 0251.

## 5. Not Built

- Images with emission about a hole: a thin disc or hot gas, ray-traced.
- Rotating neutron stars, tidal deformability, and finite temperature.
- Main-sequence stars, stellar evolution and opacities.
- Non-grey atmospheres and limb darkening in a band.
- Gravitational waves and cosmology.
- A place for any of it in a work.

## 6. Open for the User

1. Whether astrophysics stays as modules of astronomy (`stars`, `black_holes`), and their names.
2. What comes next. Claude's order:
   - limb darkening in a band, on opacities, which would replace the transits' presumed Sun-like law with a computed one;
   - images of the light about a hole, toward the EHT's rings;
   - main-sequence structure (the Eddington standard model, then opacities);
   - cosmology's distances.
3. Whether the Celestial Atlas should show any of this: white dwarfs and neutron stars on a mass–radius plane, a shadow beside its ring, a limb.
4. GS1 and GS2's sound speeds (§4.3): whether to write to the authors or leave it as a caveat.
