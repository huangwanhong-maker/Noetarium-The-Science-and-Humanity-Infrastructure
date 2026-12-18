# Vibrational structure of an electronic absorption band

[`duschinsky.hpp`](include/molecular_science/spectra/duschinsky.hpp)
relates two sets of normal modes. [`vibronic.hpp`](include/molecular_science/spectra/vibronic.hpp)
evaluates their signed harmonic overlaps, resolved line energies and
population-weighted absorption strengths. It supports different frequencies,
mixing of modes, thermally excited initial states and the first derivative
of the electronic transition dipole. Use `molecular_science::spectra` with
C++20.

## Example

A synthetic two-mode band illustrates the distinction between a
Franck–Condon factor and the optical intensity. The first depends on the
two vibrational wavefunctions. The second also includes the transition
dipole, photon energy and initial population.

```cpp
#include <molecular_science/spectra/vibronic.hpp>
#include <array>
#include <cmath>
#include <iostream>

int main() {
  using namespace molecular_science::spectra;
  calx::linalg::Matrix j(2);
  j(0, 0) = j(1, 1) = std::cos(.47);
  j(1, 0) = std::sin(.47);
  j(0, 1) = -j(1, 0);
  const FranckCondon model({{540., 1220.}, {750., 980.}, j, {.018, -.013}});
  const TransitionDipole mu{{.3, -.12, .6}, {{.18, .03, .1}, {-.05, .2, .24}}};
  const auto band = model.absorption(16850., mu, {4, 8, 410.});
  const auto& line = band.transition(std::array{1u, 0u}, std::array{1u, 1u});
  std::cout << line.wavenumber_cm << ' ' << line.overlap << ' '
            << line.oscillator_strength << '\n';
  std::cout << band.initial_population << ' ' << band.captured_probability
            << ' ' << band.total_oscillator_strength() << '\n';
}
```

The hot combination line lies at 18,040 cm⁻¹. Its overlap is −0.121693
and its absorption strength is \(1.902\times10^{-5}\). The 675 pairs
retain 0.999917 of the initial population and 0.999854 of the full thermal
Franck–Condon weight. Their oscillator strengths sum to 0.0290036.

## Coordinates and reference energies

The convention is \(Q_f=JQ_i+K\) for **dimensional mass-weighted**
coordinates. Rows of \(J\) are final modes. Columns are initial modes.
Both frequency vectors use positive wavenumbers in cm⁻¹. The shift is in
\(\sqrt{\mathrm{Da}}\,\mathrm{nm}\) in the final basis. Both signs of
the determinant are admissible since individual eigenvectors have arbitrary
signs. Invert a transformation specified in the opposite direction with
\(J^{-1}=J^T,\ K_{\rm inverse}=-J^TK\).

To obtain a transform from [stationary molecular structures](../geometry/),
pass the two position arrays, their `geometry::Vibrations` and a single mass
vector to `duschinsky(x, vx, y, vy, masses)`. Coordinates are in nm, masses
in Da, displacements mass normalized as in `geometry::vibrations`. Supply
the same atom order on both surfaces. Check stationarity, mode convergence
and the electronic state assignment independently.

1. The adapter validates mass orthonormality and checks for translation
   and rotation in the mode vectors. It removes center-of-mass motion
   and uses `geometry::align` for a mass-weighted proper rotation.
2. It rotates the final modes with the geometry. The raw overlap is
   \(M_{ab}=\sum_k m_k u^f_{ak}\cdot u^i_{bk}\), and the shift is
   \(K_a=\sum_k m_k u^f_{ak}\cdot(r^i_k-r^f_k)\).
3. Rotation subspaces can differ at distinct geometries. The nearest
   orthogonal matrix \(J=M(M^TM)^{-1/2}\) is a common-space approximation.
   Inspect `smallest_cosine`, the smallest singular value before that
   correction. The default rejects values below 0.99. Also inspect
   `rmsd_nm` and `residual_displacement`, the mass-weighted norm left
   outside the selected final modes. A reduced set can omit substantial
   motion even when it overlaps the other reduced set well.

The adapter supports nonlinear polyatomics and the axial stretch of a
diatomic. Linear polyatomics require an explicitly chosen bending frame
and a direct transform. Near a degeneracy the basis inside the degenerate
space can rotate. Summed intensities of the corresponding subspace are
often more meaningful than a single assignment.

`absorption(origin_cm, dipole, options)` takes the **0–0 energy**, including
the difference of zero-point energies. For a difference of electronic
minima, add `zero_point_shift_cm()` once. For a vertical excitation at the
initial equilibrium use `origin_from_vertical_cm`. Its harmonic relaxation
subtraction is \(\sum_k\tilde\nu^f_k d_k^2/2\), with \(d\) defined below.
`from_root(root, options)` accepts a [response](../response/response.md)
`Root` with a vertical energy in hartree and electric dipole in e bohr.
It assumes a constant transition dipole and recomputes line oscillator
strengths. The response root alone cannot supply excited-state equilibrium
coordinates or a Hessian. Treat any omitted modes consistently in the
origin and relaxation.

## Signed overlaps and intensities

For \(Q\) in the stated units let \(x=S_iQ_i\), \(y=S_fQ_f=Ax+d\).
`oscillator_scale` supplies each diagonal factor
\(S=\sqrt{4\pi^2 c\tilde\nu\,m_{\rm u}\,10^{-18}/h}\) with \(c\) in cm/s
and the dalton \(m_{\rm u}\) in kg. Then \(A=S_fJS_i^{-1}\), \(d=S_fK\).
The two ground-state wavefunctions multiply to a Gaussian. Define

\[
 C=I+A^TA,\quad x_*=-C^{-1}A^Td,\quad y_*=Ax_*+d,\quad
 D=\begin{pmatrix}I\\A\end{pmatrix}.
\]

The normalized Hermite generating function for signed overlaps is

\[
 \sum_u F_u\,\frac{z^u}{\sqrt{u!}}
 = F_0\exp\left(b^Tz+\tfrac12 z^T H z\right),
\quad b=\sqrt{2}\binom{x_*}{y_*},\quad H=2DC^{-1}D^T-I,
\]
\[
 F_0=\sqrt{2^N|\det A|/\det C}\,
       e^{-(\|x_*\|^2+\|y_*\|^2)/2}.
\]

Here \(u\) concatenates initial and final occupations. Calx Cholesky
solves give the Gaussian center and kernel. The calculation checks
\(H^2=I\) and obtains \(F_0\) in log space. Differentiation gives the
recurrence
\[
 \sqrt{u_a+1}F_{u+e_a} =
 b_aF_u + \sum_j H_{aj}\sqrt{u_j} F_{u-e_j}.
\]
Lowering one or two occupations always accesses an earlier table entry.
Franck–Condon factors are \(F_u^2\). The signed amplitudes matter when
different dipole terms interfere.

`TransitionDipole::value` is the real vector at the initial equilibrium,
in e bohr. Leave `derivatives` empty for the Condon approximation. With
one vector per dimensionless initial coordinate, the model becomes
\(\boldsymbol\mu(x)=\boldsymbol\mu_0+Gx\). The dipole matrix elements
follow from multiplying the same generating function by
\(\boldsymbol\mu_0+G(x_*+\sqrt{2}C^{-1}D^Tz)\). These linear
Herzberg–Teller terms can give intensity to otherwise forbidden bands.
Use consistent mode signs and electronic phases for both the values
and derivatives.

For positive transition energy \(E\) in hartree the dimensionless
oscillator strength stored on a line is
\((2/3)p_i E\|\boldsymbol\mu_{fi}\|^2\). Nonpositive energies retain
their overlap and dipole but receive zero absorption. `gaussian(grid, sigma_cm)`
broadens each positive line with a unit-area Gaussian of the specified
standard deviation. A finite window or coarse sampling can lose area.

### Strongly displaced single mode

For one mode with exactly equal frequencies, the program switches to
the [associated Laguerre form of the displaced oscillator](https://pmc.ncbi.nlm.nih.gov/articles/PMC6156675/).
This avoids a loss of closure seen in the general recurrence at high
simultaneous occupations. Let \(s=J_{11}\in\{-1,1\}\),
\(\alpha=d/\sqrt2\), \(S=\alpha^2\), and index the initial and final
quanta by \(i,j\). The first row and column follow the signed Poisson
amplitudes \(F_{0j}=e^{-S/2}\alpha^j/\sqrt{j!}\) and
\(F_{i0}=e^{-S/2}(-s\alpha)^i/\sqrt{i!}\).
Along each fixed occupation difference the normalized recurrence is

\[
 \sqrt{ij}F_{ij}=s(i+j-1-S)F_{i-1,j-1}
 -\sqrt{(i-1)(j-1)}F_{i-2,j-2}.
\]

For example, take one 850 cm⁻¹ mode on each surface, \(J=1\), shift
`std::sqrt(40.) / oscillator_scale(850.)` and options `{128, 256, 300.}`.
The Huang–Rhys factor is 20. The signed overlap from 128 to 181 quanta
is −0.01170800165. Negating the shift and reversing the transition gives
the same signed value. These high-occupation tests compare against
80-digit `mpmath.laguerre` evaluations. They exercise the overlap table
independently of the tiny thermal population of such initial states.

### One mode with unequal frequencies

Even a one-ulp difference in the two frequencies selects this case.
When both bases include excited states, the general raising recurrence
can accumulate large cancellation errors. The row sum can still be below
one when individual amplitudes have the wrong sign. Instead the code
integrates the full table using [Gauss–Hermite quadrature](https://dlmf.nist.gov/3.5).

Write \(y=ax+d\), \(c=1/\sqrt{1+a^2}\), \(s=ac\). Substitution of
\(x=c(\sqrt{2}z-sd)\) gives \(y=\sqrt{2}sz+c^2d\). The product of
the two Gaussian envelopes becomes a constant times \(e^{-z^2}\).
For maximum occupations \(I,J\), the remaining polynomial has degree
at most \(I+J\). A rule of order \(M=\lfloor(I+J)/2\rfloor+1\) therefore
integrates every requested overlap exactly in exact arithmetic.

The nodes are [Jacobi matrix eigenvalues](https://doi.org/10.1090/S0025-5718-69-99647-1)
with off-diagonal entries \(\sqrt{k/2}\). One Newton refinement uses
normalized Hermite functions \(g_n(x)=e^{-x^2/2}H_n(x)/\sqrt{2^n n!}\).
Their common normalization cancels in the scaled formula

\[
 F_{ij}=\sqrt{2c|s|}\sum_{k=1}^{M}
 \frac{g_i(x_k)g_j(y_k)}{M\,g_{M-1}(z_k)^2}.
\]

This evaluates the product using bounded functions without multiplying
tiny quadrature weights by large exponentials. It preserves the sign of
a reflected mode. If either occupation cutoff is zero, the original
one-sided recurrence suffices.

For an initial 1000 cm⁻¹ oscillator with shift
`std::sqrt(40.) / oscillator_scale(1000.)`, increasing the final frequency
by one floating-point increment gives \(F_{110,73}=0.0792764315957925\).
A final frequency of 850 cm⁻¹ gives \(F_{110,72}=-0.0203271629963270\).
The tests compare these values and occupations through 256 with the
generating-function recurrence evaluated in 90-digit decimal arithmetic.
They also test reciprocal transforms, reflected axes and a dipole matrix
element against the oscillator raising and lowering identity.

## Truncation and computational limits

- Initial and final cutoffs count total quanta separately. At positive
  temperature in K, Boltzmann populations use the full harmonic partition
  function. At zero temperature only the initial vacuum is populated.
  No omitted weight is redistributed.
- Inspect `initial_population` and `captured_probability` against one.
  The latter sums \(p_iF_{fi}^2\) over all retained pairs. Also compare
  `captured_dipole_square` with `exact_dipole_square`, the thermal sum
  \(\|\mu_0\|^2+\frac12\sum_k\|G_k\|^2\coth(hc\tilde\nu^i_k/2k_BT)\).
  These closure checks include all energy signs. Refine both cutoffs
  until the spectral region and observables of interest are stable.
- With \(N\) modes and total cutoff \(q\), one basis has
  \(\binom{N+q}{q}\) states. All initial–final pairs are stored.
  The default budget is 250,000 pairs, with hard limits of one million
  pairs, two million occupation entries per basis, 96 modes and 256
  quanta per basis. Preflight rejects larger requests. Tiny amplitudes
  can underflow and cancellation can degrade weak lines. The one-mode
  treatments above do not extend to general mode mixing. At high simultaneous
  multimode occupations check important individual amplitudes independently.
  Integrated sum rules alone cannot certify them.
- The model assumes two harmonic surfaces and an isolated transition.
  Strong anharmonicity, large-amplitude motion, unresolved state mixing,
  nonadiabatic dynamics, rotational structure and environmental broadening
  need other treatments.

## Numerical and literature checks

Run `check_molecular_science_vibronic` using the [domain build](../README.md).
The [tests](tests/check_vibronic.cpp) cover a displaced oscillator’s Poisson
progression, frequency-change parity, thermal closure, reversing the
transform, changing mode signs, and a rotated and translated triatomic
spring network with numerical Hessians. An H₂ STO-3G TDHF root tests the
oscillator-strength sum for a synthetic equal-frequency displacement.

For the example, SciPy 1.15.3 `roots_hermite` at orders 56 and 96 supplied
an independent tensor quadrature in \(x\). The integrand uses normalized
`eval_hermite` functions at \(x\) and \(Ax+d\) with the residual weight
\(\sqrt{|\det A|}\exp[(\|x\|^2-\|Ax+d\|^2)/2]/\pi\) for two modes.
The checks include signed overlaps, all three dipole components and the
thermal oscillator sum.

A second benchmark uses the two active modes of water photoionization
from [Wang et al. (2020), Table II and Appendix A](https://doi.org/10.1103/PhysRevX.10.021060).
The angle column is labeled in degrees. Using the printed number
−0.16598 **in radians** reproduces the displacements in their Table III
and the [ezSpectrum calculations accompanying supplementary Fig. 7](https://arxiv.org/pdf/1908.03598#page=26).
The shift uses their Eq. A3 and the [CODATA electron mass](https://physics.nist.gov/cgi-bin/cuu/Value?me%7Csearch_for=mass+of+electron).
This comparison tests harmonic overlap factors only. It makes no prediction
of the photoelectron cross section.

| Final stretch, bend | Calculated factor | Published classical calculation |
|---|---:|---:|
| 0, 0 | 0.00007915 | 0.0000792 |
| 0, 8 | 0.041907 | 0.0419 |
| 1, 8 | 0.059219 | 0.0592 |
| 1, 15 | 0.004421 | 0.00442 |

[Sharp and Rosenstock (1964)](https://doi.org/10.1063/1.1725748)
developed the multidimensional harmonic approach.
[Doktorov, Malkin and Man’ko (1977)](https://www.sciencedirect.com/science/article/pii/0022285277902697)
connected vibronic transitions to oscillator transformations.
[Santoro et al. (2008)](https://pubmed.ncbi.nlm.nih.gov/18554017/)
address finite-temperature Duschinsky and Herzberg–Teller calculations.
Recent directions include [wavepacket calculations of fluorescence (2025)](https://doi.org/10.1021/acs.jctc.5c01097),
[photonic approximations for vibronic spectra (2026)](https://www.nature.com/articles/s41534-026-01250-x)
and [absorption–emission asymmetry from amplitude interference (2026)](https://doi.org/10.1021/acs.jpca.6c04260).
