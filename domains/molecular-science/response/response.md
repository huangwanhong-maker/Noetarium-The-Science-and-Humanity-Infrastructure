# Electronic excitation energies, absorption and dispersion

`<molecular_science/response/linear.hpp>` implements small-molecule
linear response about a canonical restricted Hartree–Fock (RHF) state.
Link `molecular_science::response`. Real spatial orbitals, fixed nuclei,
nonrelativistic electrons and atomic units are assumed throughout.

```cpp
#include <molecular_science/response/linear.hpp>
#include <iostream>

int main() {
  using namespace molecular_science;
  const auto mol = electronic::sto3g({{1,{}},{1,{1.4,0,0}}});
  const response::Kernel kernel(mol,electronic::rhf(mol));
  const auto lines = kernel.solve();
  const auto& first = lines.roots.front();
  std::cout << first.energy << ' ' << first.oscillator_strength << '\n';
  std::cout << lines.isotropic().real() << ' '
            << response::dispersion_c6(lines,lines) << '\n';
}
```

The hydrogen separation is 1.4 bohr. In STO-3G there is just one singlet
transition. Its time-dependent Hartree–Fock (TDHF) energy is approximately
0.929922 hartree with length-gauge oscillator strength 0.885479. These are
finite-basis model values. The minimal basis misses most polarization and
diffuse excitations.

## Choosing a calculation

* `Kernel(mol,hf,Spin::singlet,frozen)` generates spin-adapted blocks for a
  closed shell. `frozen` defaults to zero and excludes the lowest occupied
  orbitals from the excitation space, preserving their mean field.
  `Spin::triplet` gives the common energy of the three spin components.
  Electric dipole strengths from the singlet reference vanish in that block.
* `Kernel(mo,spin,frozen)` accepts an `electronic::OrbitalBasis` to reuse the
  integral transform for several spin and frozen-core choices. Its columns
  must satisfy $C^T S C=I$. The response code rebuilds the occupied mean
  field and checks that its off-diagonal entries are below $10^{-7}$ hartree,
  its energies are in order and the occupied–virtual gap is resolved. The
  RHF overload uses the supplied coefficients and occupations. Energies
  in the blocks always come from the recomputed operator.
* `solve(Method::cis)` is configuration interaction singles, equivalent here
  to the Tamm–Dancoff approximation (TDA). `solve()` selects `Method::tdhf`,
  the coupled random-phase equations including exchange. Both return all
  positive modes after stability checks. See the
  [PySCF linear-response guide](https://pyscf.org/user/tddft.html) for
  conventions and links to the foundational methods.

## Equations and stability

Let $i,j$ be unfrozen occupied orbitals and $a,b$ virtual orbitals. In
chemists' notation, with $s=2$ for singlets and $s=0$ for triplets,

$$
A_{ia,jb}=\delta_{ij}\delta_{ab}(\epsilon_a-\epsilon_i)
+s(ia|jb)-(ij|ab),\qquad B_{ia,jb}=s(ia|jb)-(ib|ja).
$$

`a()` and `b()` expose these blocks. `stability()` reports the lowest
eigenvalues of $A$, $M=A-B$ and $P=A+B$ in the requested spin sector.
CIS uses $A$ alone and $Y=0$. For TDHF positive definiteness of both $M$
and $P$ permits a real symmetric reduction. If $u$ is a unit eigenvector
of $M^{1/2} P M^{1/2}$ with eigenvalue $\omega^2$, the solution is

$$
X+Y=M^{1/2}u/\sqrt{\omega},\qquad
X-Y=P(X+Y)/\omega,\qquad X^TX-Y^TY=1 .
$$

The solver checks both original coupled equations and the metric norm.
A curvature at or below the requested floor (default $10^{-9}$ hartree)
raises a domain error. This matters for stretched hydrogen, where the
triplet channel becomes unstable. A singlet result alone cannot certify
the stability of the reference against spin breaking. Test both sectors.

## Interpreting the output

| Quantity | Meaning |
|---|---|
| `roots[j].energy` | Vertical excitation energy $\omega_j$ in hartree |
| `x` and `y` | Excitation and de-excitation amplitudes, virtual index fastest |
| `relative_residual` | Norm of the two coupled residuals divided by frequency times the combined amplitude norm |
| `dipole` | Electronic transition dipole $-\sqrt{2}\sum_{ia}(X+Y)_{ia}\langle i\mid\mathbf r\mid a\rangle$ for singlets, in e bohr |
| `oscillator_strength` | $f_j=(2/3)\omega_j \lVert\mathbf d_j\rVert^2$ |
| `natural_pairs(j)` | Occupied and virtual singular vectors of $X$, with weights normalized by its squared Frobenius norm |

Following [Martin's natural transition orbitals](https://doi.org/10.1063/1.1558471),
the singular pairs compactly display the particle–hole content. This
interface uses the excitation block alone and drops weights below the
$10^{-13}$ relative numerical cutoff. It keeps the full $X+Y$ for
electromagnetic response. State signs and vectors inside degenerate
subspaces are conventional. Compare summed strengths for degenerate roots.

`polarizability(z)` returns a complex Cartesian tensor in bohr³,

$$
\alpha_{kl}(z)=\sum_j
\frac{2\omega_j d_{jk}d_{jl}}{(\omega_j-z)(\omega_j+z)} .
$$

Use $z=0$ for the clamped-nuclei static tensor, $z=\omega+i\gamma$ with
$\gamma>0$ for a broadened spectrum, or $z=iu$ on the imaginary axis.
The damping width is phenomenological. An exactly undamped bright pole
raises a domain error. `isotropic(z)` averages the three diagonal entries.
For two singlet spectra the nonretarded
[Casimir–Polder integral](https://doi.org/10.1103/PhysRev.73.360)
can be evaluated analytically,

$$
C_6=\frac{3}{\pi}\int_0^\infty \bar\alpha_A(iu)\bar\alpha_B(iu)\,du
=\frac32\sum_{j,k}\frac{f^A_j f^B_k}
{\omega^A_j\omega^B_k(\omega^A_j+\omega^B_k)} .
$$

`dispersion_c6(a,b)` returns this coefficient in hartree bohr⁶. The
isotropic large-distance potential contribution is $-C_6/R^6$.
Exchange repulsion, retardation, many-body screening and short-distance
damping are outside this formula.

## Verification and limits

`tests/check_response.cpp` independently contracts the two-orbital
integrals, tests symplectic orthogonality, spectral moments, rotations,
translation and the unstable triplet. Reoptimized RHF dipoles under
electric fields check all nine static tensor entries in distorted water.
The maximum discrepancy was below $10^{-8}$ atomic units. A transformed
imaginary-axis quadrature checks the analytic dispersion coefficient.
In finite bases the oscillator-strength sum depends on the transition
space. The test compares with the exact moment of the assembled blocks.

For an optional cross-check, `python tests/fixtures/reference.py` with
PySCF 2.15.1 generates `data/cache/response/reference.txt`. Set `SCIENCE_CACHE` to override the cache root
for generation and tests. Tests skip this comparison if absent and reject malformed rows. The independent
[PySCF TD solvers](https://pyscf.org/_modules/pyscf/tdscf/rhf.html)
produce 16 spectra from H₂, HeH⁺ and distorted H₂O with and without a
frozen oxygen core. Every singlet and triplet energy agreed within
$10^{-9}$ hartree and every oscillator strength within $10^{-9}$ in this
comparison. Predictive accuracy also depends on the basis and electronic model.

The shared integral transform costs $O(n^5)$ work and $O(n^4)$ storage.
It defaults to at most 40 spatial orbitals. The dense response solve is
cubic in the particle–hole dimension. The supplied basis code supports
Cartesian s and p functions. Ordinary singles methods cannot generally
describe double excitations, strong static correlation or continua.

## Current methods

Frequency-domain TDDFT modifies the response kernels with functional
derivatives. The TDA error can vary with the spectral region, as shown in
[a 2025 study of transition-metal spectra](https://arxiv.org/abs/2507.00314).
A [2026 real-time TDA preprint](https://arxiv.org/abs/2601.16949)
instead propagates amplitudes for time-dependent perturbations.
Beyond mean field, a [2026 second-order Bethe–Salpeter benchmark
preprint](https://arxiv.org/abs/2610.41920) explores vertex corrections,
screening and triplet instabilities. Those kernels, real-time propagation,
relativistic couplings and excited-state forces are outside the present
RHF response implementation. For explicit multielectron excitations
in small active spaces see [determinant CI](../multireference/multireference.md).
