# Open-shell electronic structure

The C++20 target `molecular_science::open_shell` provides real collinear unrestricted Hartree–Fock (UHF), unrestricted second-order Møller–Plesset correlation (UMP2), analytic UHF nuclear gradients and an isolated-molecule potential for [geometry](../geometry/). It uses [electronic](../electronic/) integrals and the same STO-3G data for H through Ne. The lower-level API also works with custom normalized contractions of Cartesian s and p orbitals. All electronic calculations use atomic units.

```cpp
#include <molecular_science/open_shell/surface.hpp>
#include <numbers>

int main() {
  namespace el = molecular_science::electronic;
  namespace os = molecular_science::open_shell;
  namespace geo = molecular_science::geometry;
  const auto mol = el::sto3g({{1,{}},{1,{4,0,0}}}); // distance in bohr
  const auto rhf = el::rhf(mol);
  const auto path = os::frontier_rotation(mol,rhf);
  os::Options options;
  options.mixing_angle = std::numbers::pi/4;
  const auto hf = os::uhf(mol,0,options);
  const double e = hf.energy+os::ump2(mol,hf);
  const auto grad = os::gradient(mol,hf); // UHF dE/dR in hartree/bohr
  const os::Surface hydroxyl({8,1},1);    // neutral doublet
  const geo::Positions x{{0,0,0},{0,0,0.0974}}; // nm
  const auto result = hydroxyl(x);        // kJ/mol and kJ/(mol nm)
  return !(path.curvature() < 0 && e < rhf.energy && grad.size() == result.forces.size());
}
```

## Electrons, spin and convergence

`electronic::sto3g(atoms, charge)` takes a **signed integer charge**, positive for a cation. `uhf(mol, spin, options)` takes the signed difference $N_\alpha-N_\beta=2M_s$. The electron count and spin determine both occupations, which must be integral, nonnegative and fit in the basis. A doublet usually uses spin 1 and a triplet spin 2. Spin 0 fixes $M_s=0$ and allows mixtures of several total spins.

Separate [Pople–Nesbet equations](https://doi.org/10.1063/1.1740120) use the same Coulomb field and separate exchange fields. With $P=P_\alpha+P_\beta$ and $P_\sigma=C_{\sigma,o} C_{\sigma,o}^T$,

$$
F_\sigma=h+J[P]-K[P_\sigma],\qquad
E=E_\mathrm{nn}+\tfrac12\sum_\sigma \operatorname{Tr}[P_\sigma (h+F_\sigma)].
$$

Each iteration occupies the lowest orbitals in each channel. The default guess uses the shared atomic density estimate when available. The first four iterations retain 20% of the old density, followed by [Pulay DIIS](https://doi.org/10.1002/jcc.540030413) with one common extrapolation for both spin channels. The default stop requires an absolute energy change at most $10^{-12}$ hartree and maximum elementwise density change at most $10^{-10}$ against diagonalization of the physical Focks. The returned `residual` measures the largest element of the final $F_\sigma P_\sigma S-S P_\sigma F_\sigma$ in an orthonormal basis. `iterations`, `energy_change` and `density_change` record the stopping diagnostics. An exhausted iteration budget (default 150), invalid overlap or nonfinite update throws.

Each `SpinChannel` exposes `occupied`, `orbital_energies`, `coefficients` (columns), `density` and `fock`. To continue from the previous geometry supply `SpinDensity{previous.alpha.density, previous.beta.density}` as the fourth argument of `uhf` with matching basis order. This guess supersedes the angle. Occupations are recomputed, so root switches remain possible. Always pass the original integrals with the corresponding converged result to postprocessing functions.

`spin_squared` and `spin_contamination` are [determinant expectation values](https://pyscf.org/pyscf_api_docs/pyscf.scf.html#pyscf.scf.uhf.spin_square) relative to the lowest spin allowed by $M_s$,

$$
\langle S^2\rangle-|M_s|(|M_s|+1)
=\min(N_\alpha,N_\beta)-\left\|C_{\alpha,o}^T S C_{\beta,o}\right\|_F^2.
$$

Roundoff can give a tiny negative excess. `charges` and `spin_populations` give basis-dependent Mulliken net charges and signed electron differences per atom. `spin_density(mol,hf,point)` samples the difference in real space in electrons per bohr³. `dipole` includes the nuclear contribution in e bohr about the supplied origin, which matters for ions.

## Hydrogen dissociation and correlation

For spin zero, a nonzero `Options::mixing_angle` starts with a converged RHF determinant and replaces the highest occupied orbital by $\cos\theta\,h\pm\sin\theta\,l$ with opposite signs for each spin and $l$ the lowest virtual orbital. The sign of a localized population depends on the arbitrary orbital phases. `frontier_rotation(mol,rhf)` evaluates the **unrelaxed** energy at three rotations to recover the exact quadratic in $\sin^2\theta$ along this path. Its `curvature()` is the second derivative at zero, and `minimum_angle()` minimizes that quadratic on the allowed interval. A negative value of the curvature proves a spin instability. Positive curvature only tests one direction. A full orbital stability analysis would examine all allowed occupied–virtual variations. See the [H₂ SCF tutorial](https://www.chem.fsu.edu/~deprince/tutorials/jupyter_notebooks/hartree_fock/hartree_fock.html).

For STO-3G H₂ the curvature crosses zero near **2.179695 bohr**. At 4 bohr both branches converge. Their different energies illustrate why a small residual alone cannot identify the lowest state.

| System | UHF total (hartree) | $\langle S^2\rangle$ | UMP2 correction (hartree) |
|---|---:|---:|---:|
| H₂ at 4 bohr, symmetric | −0.76108225 | 0 | −0.10162735 |
| H₂ at 4 bohr, localized | −0.93584233 | 0.963992 | −0.00004660 |
| OH, doublet | −74.36303872 | 0.753339 | −0.01593807 |
| O₂, triplet | −147.63395533 | 2.003411 | −0.09644241 |
| H₂O⁺, doublet | −74.64272777 | 0.754972 | −0.02848710 |

At 9 bohr the localized branch approaches twice the isolated H energy with $\langle S^2\rangle$ approaching 1. For a spin-pure two-electron singlet comparison use `electronic::two_electron_ci(mol)`.

`ump2(mol,hf,frozen)` returns the [canonical UMP2 correction](https://doi.org/10.1002/qua.560090204) only. `ump2_components` separates `alpha_alpha`, `beta_beta` and `alpha_beta`. Equal-spin terms use squared antisymmetrized integrals over unordered occupied and virtual pairs. Opposite-spin terms use squared direct integrals once per αβ pair. Each term divides by $\epsilon_i+\epsilon_j-\epsilon_a-\epsilon_b$. The optional `frozen` count excludes that many lowest occupied orbitals per spin. An excitation denominator above or equal to $-10^{-10}$ hartree throws. This numerical check cannot guarantee physical accuracy for small gaps, degenerate states or stretched bonds. UMP2 energies have no variational bound, and the spin diagnostics describe only the UHF reference. [Spin expectation values in correlated theories require additional care](https://pubmed.ncbi.nlm.nih.gov/33832254/).

## Forces and geometry

The [analytic gradient](include/molecular_science/open_shell/gradient.hpp) contracts nuclear derivatives of the one- and two-electron integrals with the spin densities. Differentiating a primitive replaces one Cartesian power $i$ by $2a\,g_{i+1}-i\,g_{i-1}$ for exponent $a$, keeping the original normalization. The [Hermite Coulomb recurrence](https://doi.org/10.1016/0021-9991(78)90092-X) extends through order five for differentiated p quartets. Translation invariance gives the nuclear attraction operator derivative. The [moving-basis term](https://doi.org/10.1080/00268976900100941) is $-\operatorname{Tr}(W S')$ with $W=\sum_\sigma C_{\sigma,o}\epsilon_{\sigma,o}C_{\sigma,o}^T$. The nuclear repulsion derivative is included.

`Surface(elements, spin, charge=0, use_mp2=false, options={})` accepts coordinates in **nm**. `solve(x)` returns UHF diagnostics. `hartree(x)` returns total energy in hartree and `energy(x)` in kJ/mol. `operator()(x)` returns `geometry::Evaluation` with total energy, negative gradient and scalar virial. The energy and force methods include UMP2 when enabled. UHF forces are analytic. UMP2 forces use fourth-order centered differences of re-converged total energies at ±h and ±2h, initialized independently from the central spin densities. `Options::step_nm` defaults to 0.00005 nm. `Options::frozen` applies to the UMP2 surface. Failures propagate. Check displacement convergence and state continuity near crossings.

## Verification and further work

[The checks](tests/check_open_shell.cpp) read [18 explicit PySCF reference cases](tests/fixtures/uhf.txt), including non-axis-aligned O₂, methyl, a distorted water cation and seven H₂ separations. The [generator](tests/fixtures/make_fixtures.py) uses PySCF 2.15.1, NumPy and SciPy. Run `python tests/fixtures/make_fixtures.py` here to regenerate them. C++ tests need only the stored data. The PySCF H₂ guess starts from separate atomic orbitals. Independent numerical differentiation of the restricted determinant locates the critical separation. Tests compare absolute energies, both [MP2 components](https://pyscf.org/user/mp.html), spin expectation, populations, dipoles and [analytic gradients](https://pyscf.org/pyscf_api_docs/pyscf.grad.html), including UMP2 response gradients for O₂ and H₂. In a GCC run, maximum absolute errors were below $6\times10^{-13}$ hartree in UHF energy, $2.1\times10^{-11}$ hartree/bohr in UHF gradients and $4\times10^{-10}$ hartree/bohr in UMP2 forces. Tests also check orbital stationarity, spin inversion, charge and spin sums, rigid motions, the closed-shell MP2 limit, two-electron full CI bounds, and failure cases.

The dense integrals scale as $O(n^4)$ in storage and canonical UMP2 as $O(n^5)$ in time. STO-3G and the collinear single determinant limit quantitative predictions. Recent [spin-projected constrained UHF work](https://arxiv.org/abs/2412.16458) uses nonorthogonal configuration interaction to recover spin symmetry. A [2025 comparison of symmetry breaking and correlation](https://doi.org/10.1063/5.0253224) examines dissociation against multiconfigurational references. For reactive force data, [2026 unrestricted coupled-cluster calculations](https://pubmed.ncbi.nlm.nih.gov/42444185/) extend the treatment to correlated energies and gradients for training potentials. Spin projection, ROHF, noncollinear spinors, unrestricted density functionals, correlated analytic response and coupled cluster remain outside this module.
