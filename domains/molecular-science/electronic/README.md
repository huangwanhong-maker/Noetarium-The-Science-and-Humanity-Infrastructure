# Molecular electronic structure

The C++20 target `molecular_science::electronic` computes orbital energies, densities, charges, dipoles and fixed-nucleus molecular energies. All calculations run locally with Calx. [PySCF](https://pyscf.org/quickstart) is used to regenerate the numerical checks.

## A bond stretch

```cpp
#include <molecular_science/electronic/hartree_fock.hpp>

void hydrogen(double separation_nm) {
  using namespace molecular_science::electronic;
  const auto molecule = sto3g({{1,{0,0,0}}, nucleus_nm(1,{separation_nm,0,0})});
  const auto hf = rhf(molecule);
  const double total = hf.energy;
  const double corrected = total + mp2(molecule,hf);
  const double singlet = two_electron_ci(molecule);
  const double midpoint = electron_density(molecule,hf,{0.5*separation_nm/bohr_nm,0,0});
}
```

Use bohr for nuclear coordinates, bohr⁻² for Gaussian exponents, hartree for energies and electrons per bohr³ for density. `nucleus_nm` converts a coordinate triple from nanometres. The optional second argument of `sto3g` is total molecular charge in units of e, positive for cations. All total energies include nuclear repulsion. `mp2` returns only the correlation correction.

| H₂ distance, bohr | RHF | RHF + MP2 | Full singlet CI |
|---:|---:|---:|---:|
| 1.4 | −1.116714 | −1.129872 | −1.137276 |
| 4.0 | −0.761082 | −0.862710 | −0.943778 |
| 8.0 | −0.610039 | −1.026434 | −0.933166 |

All three columns use the same STO-3G basis. At large separation, a single doubly occupied bonding orbital includes unwanted ionic configurations. The decreasing occupied–virtual gap makes second-order perturbation theory unreliable. At 8 bohr the corrected energy lies below the exact singlet result for this basis. A larger orbital basis would change all three energies.

## Integrals

[The integral engine](include/molecular_science/electronic/integrals.hpp) uses normalized contracted Cartesian s, pₓ, pᵧ and p_z orbitals. The built-in STO-3G table for H through Ne follows the rounded [EMSL data distributed by PySCF](https://github.com/pyscf/pyscf/blob/v2.15.1/pyscf/gto/basis/sto-3g.dat) and [Hehre, Stewart and Pople's fits](https://www.basissetexchange.org/family_notes/sto/). Within each atom, the order is 1s, then 2s and the three 2p orbitals where present. To use other exponents and coefficients, pass a list of `Gaussian{atom_index, orbital, {{exponent, coefficient}, ...}}` to `build_integrals(atoms,basis,charge)`. Each coefficient multiplies a normalized primitive. The whole contraction is normalized again. The tests demonstrate a split-valence 6-31G hydrogen basis.

The [McMurchie–Davidson expansion](https://doi.org/10.1016/0021-9991(78)90092-X) reduces products to Hermite Gaussians. Position integrals use their first moments. The kinetic operator raises powers by up to two. Nuclear attraction and electron repulsion require the Boys integrals Fₙ(T) = ∫₀¹ u²ⁿ exp(−Tu²) du for n ≤ 4. Below T = 8, the code sums the positive expansion of F₄ and recurs down. Elsewhere it uses the error function for F₀ and recurs up. `eri(i,j,k,l)` is the chemists' integral (ij|kl), with i and j on the same electron. Eightfold symmetry reduces storage to one lower triangle of the pair matrix.

## Self-consistency and correlation

[The closed-shell solver](include/molecular_science/electronic/hartree_fock.hpp) implements the [Roothaan equations](https://pyscf.org/user/scf.html) for a positive even number of electrons. With spin-summed density D = 2 Cocc Coccᵀ and core Hamiltonian h, it uses F = h + J[D] − K[D]/2 and E = Eₙᵤ꜀ + Tr[D(h+F)]/2. The initial density uses neutral-atom occupations and spherical p shells for the minimal basis pattern. Other patterns use the core Hamiltonian. An optional initial density can start a nearby calculation with matching basis order.

- Canonical orthogonalization rejects an overlap eigenvalue at or below 10⁻⁹ of the largest by default. [Pulay extrapolation](https://doi.org/10.1002/jcc.540030413) minimizes the orthogonalized FDS − SDF residual over up to eight iterates. Set `ScfOptions::diis_history` to zero for ordinary iteration.
- Defaults require an energy change ≤ 10⁻¹¹ hartree and a maximum density element change ≤ 10⁻⁹ using the physical operator. An exhausted iteration budget throws. Convergence does not guarantee a stable ground state. Initial occupations matter, especially in high symmetry.
- Molecular orbitals are columns of `coefficients` in increasing energy order. `charges` are Mulliken net atomic charges. The total dipole in e bohr is Σ Zᴀ Rᴀ − Tr[D r]. Translating a charged system by t shifts its dipole by Qt. The density and moments are RHF properties, even when a separate MP2 correction is requested.
- [Restricted MP2](https://pyscf.org/user/mp.html) transforms the occupied–virtual integrals one index at a time. It sums (ia|jb)[2(ia|jb) − (ib|ja)] divided by εᵢ + εⱼ − εₐ − εᵦ. Pass a third argument to freeze the lowest occupied spatial orbitals. Always supply the matching RHF solution for this geometry. A gap below the numerical cutoff is rejected. Even a positive gap can be too small for a useful expansion.
- For two electrons, [full configuration interaction](https://pyscf.org/user/ci.html) diagonalizes the Hamiltonian on every symmetric spatial pair of orthonormal orbitals. It finds the lowest singlet within the chosen basis without an SCF start.

These are dense small-molecule methods. Four-index storage grows as N⁴, the MP2 transformation as N⁵ in work, and two-electron CI diagonalization as N⁶. The model omits open-shell, relativistic, vibrational and thermal effects. There are no higher angular momenta, screening, gradients or orbital stability analysis.

## Hückel graph model

[Hückel theory](https://materias.df.uba.ar/e3a2018c2/files/2018/10/Tema-10.-Huckel.pdf) is available separately through [huckel.hpp](include/molecular_science/electronic/huckel.hpp). Pass a graph containing only the conjugated sites and a π electron count to `huckel(graph,electrons,alpha,beta)`. Every vertex carries one equivalent orbital and every bond gives one coupling, independent of the Kekulé assignment. The Hamiltonian is αI + βA with defaults 0 and −1. Degenerate levels share the available occupation equally. Diagonal density elements are populations, off-diagonal elements are π bond orders. The model assumes the caller has selected a suitable conjugated system. It does not infer conjugation, spin or heteroatom parameters.

## Independent checks

[The checks](tests/check_electronic.cpp) include analytic primitive integrals, orbital orthonormality, density idempotence, generalized eigenpair residuals, atom reordering, translation, orientation and charged dipoles. The [reference generator](tests/fixtures/make_fixtures.py) records fixed test geometries in bohr for 15 cases spanning all tabulated elements. It uses PySCF 2.15.1, its own integral engine, SCF starts, MP2 and singlet FCI. The rotated CO test compares every distinct entry of all six one-particle matrices and 1,540 distinct electron repulsion integrals.

On the reference run the largest absolute discrepancies were 6.9 × 10⁻¹³ hartree for RHF, 2.4 × 10⁻¹¹ for MP2 corrections and 3.1 × 10⁻¹⁴ for CI. These measure agreement for a specified Hamiltonian and basis. They do not estimate the error against experiment.

To reproduce the data, install `pyscf==2.15.1` in a Python environment and run `python tests/fixtures/make_fixtures.py` from this directory. The C++ test reads the checked-in tables offline.
