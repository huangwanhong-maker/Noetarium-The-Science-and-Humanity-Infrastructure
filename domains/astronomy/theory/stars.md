---
title: What Is Left of Stars
status: draft
implemented-by:
  - domains/astronomy/stars/
  - foundations/physis/thermodynamics/include/physis/thermodynamics/fermi.hpp
  - foundations/physis/thermodynamics/include/physis/thermodynamics/barotropes.hpp
  - foundations/physis/gravitation/include/physis/gravitation/lane_emden.hpp
  - foundations/physis/gravitation/include/physis/gravitation/equilibrium.hpp
references: [Chandrasekhar1931, Chandrasekhar1939, ShapiroTeukolsky1983, Lindblom1992, Read2009, Tolman1939, OppenheimerVolkoff1939]
---

# What Is Left of Stars

When a star has burnt what it can, what is left is held up not by heat but by the pressure that the exclusion principle gives to fermions packed close: electrons in a white dwarf, neutrons in a neutron star. Such matter is cold in the sense that matters, its pressure a function of its density alone. Its star is then the solution of an ordinary differential equation with no free function, and a family of such stars, one for each central density, has a heaviest member. This note states what the domain computes of them and how far it is to be trusted.

Masses are in units of the nominal solar mass $M_\odot = GM_\odot^{\rm N}/G = 1.98841 \times 10^{30}$ kg (IAU 2015 Resolution B3, CODATA 2018's $G$). The general laws (the degenerate gas, barotropes, equilibria) are physis's ([decision 0031](https://github.com/huangwanhong-maker/physis/blob/main/development/decisions/0031-cold-matter-and-stars-in-equilibrium.md)); what is here is the matter of particular stars.

## 1. White Dwarfs

The matter is ions at rest and a completely degenerate electron gas, $\mu_e$ atomic mass units of ions per electron: 2 for carbon-12, $55.934936/26 = 2.1513$ for iron-56 (AME2020). No Coulomb, lattice or thermal correction is made.

**Proposition 1 (Chandrasekhar's mass).** As the central Fermi parameter $x_c \to \infty$ the Newtonian white dwarf's mass tends to

$$M_{\rm Ch} = \frac{\sqrt{3\pi}}{2}\,\omega_3 \left(\frac{\hbar c}{G}\right)^{3/2} \frac{1}{(\mu_e m_u)^2}, \tag{1}$$

with $\omega_3 = 2.018236$ the Lane–Emden constant of index 3.

*Proof.* For $x \gg 1$ the electrons' pressure is $P = K_3 \rho^{4/3}$ with $K_3 = (\hbar c/4)(3\pi^2)^{1/3}/(\mu_e m_u)^{4/3}$ (Chandrasekhar 1939, ch. X). A polytrope of index 3 has mass $M = 4\pi\,(K_3/(\pi G))^{3/2}\,\omega_3$ whatever its central density (Chandrasekhar 1939, ch. IV). Substituting $K_3$ gives (1). ∎

With CODATA 2018 and $\mu_e = 2$, $M_{\rm Ch} = 1.4563\,M_\odot$. It scales as $\mu_e^{-2}$, so an iron white dwarf's is $1.2586\,M_\odot$.

**Proposition 2 (light white dwarfs).** As $x_c \to 0$, $M R^3$ tends to a constant, so $R \propto M^{-1/3}$: a lighter white dwarf is larger.

*Proof.* For $x \ll 1$ the gas is a polytrope of index 3/2. A polytrope of index $n$ has $R \propto \rho_c^{(1-n)/(2n)}$ and $M \propto \rho_c^{(3-n)/(2n)}$ (Chandrasekhar 1939, ch. IV), here $\rho_c^{-1/6}$ and $\rho_c^{1/2}$, so $MR^3$ does not depend on $\rho_c$. ∎

The check holds $MR^3$ to the $n = 3/2$ polytrope's at $x_c = 10^{-3}$ within $5 \times 10^{-7}$, the gas's departure being of order $x_c^2$.

**The relativistic maximum.** In general relativity the mass does not approach $M_{\rm Ch}$ but turns over: beyond a central density the star is unstable to collapse. For the ideal degenerate gas computed here:

| Composition | $\mu_e$ | $M_{\rm Ch}$ | heaviest, relativistic | $\rho_c$ (g cm⁻³) | $x_c$ |
|---|---|---|---|---|---|
| helium-4 | 2.00130 | 1.4544 | 1.4148 (0.97276 $M_{\rm Ch}$) | 2.31 × 10¹⁰ | 22.8 |
| carbon-12 | 2 | 1.4563 | 1.4166 (0.97275 $M_{\rm Ch}$) | 2.31 × 10¹⁰ | 22.8 |
| oxygen-16 | 1.99936 | 1.4572 | 1.4175 (0.97275 $M_{\rm Ch}$) | 2.31 × 10¹⁰ | 22.8 |
| iron-56 | 2.15134 | 1.2586 | 1.2259 (0.97399 $M_{\rm Ch}$) | 2.68 × 10¹⁰ | 23.4 |

These are reported, not held to a published value. Real white dwarfs are limited lower, by the capture of electrons onto nuclei (inverse β decay) and by Coulomb corrections, neither of which is in this matter (Shapiro and Teukolsky 1983, ch. 3 and 6).

*Remark.* At a given mass the relativistic white dwarf is smaller than the Newtonian, by $5 \times 10^{-4}$ at $0.6\,M_\odot$ and $1.8 \times 10^{-2}$ at $1.3\,M_\odot$. Relativity matters to white dwarfs only near their maximum.

## 2. Neutron Stars

The matter of a neutron star above nuclear density is not known. Read, Lackey, Owen and Friedman (2009) showed that almost every equation of state proposed for it is reproduced, to about a percent in the stars it makes, by a fixed crust and a core of three polytropes, $P = K_i \rho^{\Gamma_i}$. The core divides at $\rho_1 = 10^{14.7}$ and $\rho_2 = 10^{15}$ g cm⁻³ and is fixed by four numbers: $\log_{10} p_1$, the pressure at $\rho_1$, and $\Gamma_1, \Gamma_2, \Gamma_3$. The energy density is kept continuous across the pieces (physis's `PiecewisePolytrope`). Their Table III gives the four numbers for 34 equations of state, which the domain holds as printed.

*Caveat.* Table II, the crust, gives its constants "in cgs units for which the corresponding value of $p$ is in units of dyne/cm²". Its numbers are in fact $K/c^2$, so that $p/c^2 = K\rho^\Gamma$ in g cm⁻³, as the paper's footnote 1 says its equations are to be read. Read as stated, the crust's pressure at $2.4 \times 10^7$ g cm⁻³ would be $3.4 \times 10^3$ dyn cm⁻²; read as $K/c^2$ it is $3.1 \times 10^{24}$ dyn cm⁻², the degenerate electrons' pressure there, and the crust meets the cores between $2.2 \times 10^{13}$ and $2.0 \times 10^{14}$ g cm⁻³.

**What the published constants allow.** Table II gives $K$ to six figures, $\Gamma$ to five decimals and its dividing densities to six figures. So the relative jump of pressure at its boundaries can be as much as $10^{-5}(1 + |\ln\rho_i|) + 5 \times 10^{-6}|\Delta\Gamma|$, with $\rho_i$ in g cm⁻³: $1.8$, $2.8$ and $3.0 \times 10^{-4}$. The jumps are $1.5 \times 10^{-5}$, $-1.2 \times 10^{-4}$ and $-1.6 \times 10^{-5}$. Where the pressure falls, the enthalpy falls with it, and physis reads the short interval of enthalpy both pieces reach on the upper piece.

**The stars against Table III.** For each fit the domain finds its heaviest non-rotating star by the equations of Tolman (1939) and Oppenheimer and Volkoff (1939), and the star of $1.4\,M_\odot$. Four of its observables are compared with the values the table gives for the fit, $O_{\rm tab}(1 + \%/100)$:

| Observable | Fits | Largest difference | Held to |
|---|---|---|---|
| $M_{\max}$ | 34 | $7.2 \times 10^{-4}$ (PS) | $10^{-3}$ |
| $R_{1.4}$ | 33 | $9.1 \times 10^{-4}$ (GS2) | $10^{-3}$ |
| $z_{\max}$, the surface redshift of the heaviest star | 34 | $8.4 \times 10^{-3}$ (ALF4) | $10^{-2}$ |
| $v_{s,\max}$, the greatest speed of sound below its centre | 32 | $5.2 \times 10^{-3}$ (H3) | $10^{-2}$ |

The table's rounding allows $5 \times 10^{-4}$ in $M_{\max}$ and $1.5 \times 10^{-4}$ in $R_{1.4}$. The rest is taken to be the precision of the table's own calculation and of its constants, which the paper does not state. physis's equilibria are held to closed forms at $10^{-9}$.

**Proposition 3 (why the redshift and the sound speed agree less well).** Let $M(\rho_c)$ be smooth with a maximum at $\rho_c^*$, and let the maximum be placed at $\rho_c^* + \delta$. Then the error in $M_{\max}$ is $O(\delta^2)$, while that in any quantity $Q(\rho_c)$ with $Q'(\rho_c^*) \ne 0$ is $O(\delta)$.

*Proof.* Taylor's theorem: $M'(\rho_c^*) = 0$, so $M(\rho_c^* + \delta) - M(\rho_c^*) = \tfrac12 M''\delta^2 + O(\delta^3)$, while $Q(\rho_c^* + \delta) - Q(\rho_c^*) = Q'\delta + O(\delta^2)$. ∎

The radius at the maximum, and with it $z_{\max}$, and the central speed of sound move at first order. A calculation that places the maximum on a grid of central densities gets them to the grid's spacing. The differences found are of either sign, as such errors would be. The domain places the maximum by Brent's method to $10^{-9}$ in $\ln H_c$.

**Proposition 4 (the greatest speed of sound).** On a polytropic piece, $d\ln c_s^2/d\ln\rho = \Gamma - 1 - c_s^2/c^2$. So $c_s^2$ moves monotonically toward $\Gamma - 1$, and its greatest value over an interval of densities lies at an end of a piece.

*Proof.* On the piece, $(c_s/c)^2 = \Gamma K \rho^{\Gamma-1}/(c^2(1+H))$ (physis's `barotropes.hpp`, eq. 2) and $\rho\,dH/d\rho = \Gamma K\rho^{\Gamma-1}/c^2 = (1+H)c_s^2/c^2$. Differentiating the logarithm gives the equation, whose right side is positive below $\Gamma - 1$ and negative above. ∎

So $v_{s,\max}$ is found exactly from the ends of the pieces below the centre, with no scan. On a piece with $\Gamma < 1 + c_s^2/c^2$ the sound speed falls as the density rises. MS1's $\Gamma_3 = 1.325$ is such a piece: its sound speed is $0.999c$ just below $\rho_2$, $0.660c$ just above, and $0.656c$ at the heaviest star's centre, so its greatest value lies at $\rho_2$, not at the centre.

*Caveat.* Table III's $v_{s,\max}$ for the fits of GS1 and GS2 (0.698 and 0.687) are not reproduced. At the centres of these fits' heaviest stars, whose masses and redshifts agree with the table's, the speed of sound is 0.805 and 0.735. The table's values are those of central densities near $10^{15.41}$ and $10^{15.33}$ g cm⁻³, where the mass is 1–3% below its maximum. Each fit has one maximum of the mass between $10^{14.6}$ and $10^{15.8}$ g cm⁻³, and its greatest sound speed is at its centre. Both have soft middle pieces ($\Gamma_2 = 1.267$ and $1.571$), so that the mass is flat near its maximum. Whether the table evaluated these two below the tabulated equation of state's centre, or otherwise, the paper does not say; they are left out of the check.

**What the stars show.** Of the 34 fits, the heaviest stars range from $1.37\,M_\odot$ (GS1) to $2.75\,M_\odot$ (MS1). The stars of $1.4\,M_\odot$ have radii from 9.2 km (AP1) to 16.0 km (PS). Eight fits (AP1 to AP4, WFF1, WFF2, ENG and MPA1) have a speed of sound above $c$ somewhere below their heaviest star's centre; WFF1's reaches $1.28c$. Read et al. (§VI A) ask causality only below that centre, since what is above it makes no stable star, and allow the fits' own error: they bound $v_{s,\max}$ by 1.12, not 1.

## 3. What Is Not Done

- The moment of inertia, the maximum rotation and the tidal deformability, which Read et al. also tabulate and which gravitational waves from merging neutron stars measure.
- White dwarfs at finite temperature, with Coulomb corrections and inverse β decay, and their comparison with measured masses and radii (Sirius B, 40 Eridani B).
- Tabulated equations of state read directly, beside their fits.
- Radial stability shown by pulsation rather than by the turning point of the mass.

## 4. References

- Chandrasekhar, S. (1931), The maximum mass of ideal white dwarfs, *ApJ* 74, 81.
- Chandrasekhar, S. (1939), *An Introduction to the Study of Stellar Structure*, University of Chicago Press, ch. IV, X, XI.
- Lindblom, L. (1992), Determining the nuclear equation of state from neutron-star masses and radii, *ApJ* 398, 569.
- Oppenheimer, J. R. and Volkoff, G. M. (1939), On massive neutron cores, *Phys. Rev.* 55, 374.
- Read, J. S., Lackey, B. D., Owen, B. J. and Friedman, J. L. (2009), Constraints on a phenomenologically parametrized neutron-star equation of state, *Phys. Rev. D* 79, 124032; arXiv:0812.2163.
- Shapiro, S. L. and Teukolsky, S. A. (1983), *Black Holes, White Dwarfs and Neutron Stars*, Wiley, ch. 2, 3, 6.
- Tolman, R. C. (1939), Static solutions of Einstein's field equations for spheres of fluid, *Phys. Rev.* 55, 364.
- Wang, M., et al. (2021), The AME 2020 atomic mass evaluation (II), *Chinese Physics C* 45, 030003.
