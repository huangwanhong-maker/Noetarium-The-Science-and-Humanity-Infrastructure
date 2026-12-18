# Restricted Kohn–Sham molecules in the local density approximation

`molecular_science::dft` provides [a molecular Kohn–Sham solver](include/molecular_science/dft/kohn_sham.hpp) for positive even electron counts with doubly occupied spatial orbitals. It uses the [electronic module](../electronic/README.md) for nuclei, Gaussian integrals, the closed-shell iteration, density and atomic populations. The C++ calculation needs no external quantum chemistry software.

```cpp
#include <molecular_science/dft/kohn_sham.hpp>

void water() {
  using namespace molecular_science;
  const auto mol = electronic::sto3g({{8,{0,0,0}}, {1,{0,1.43,1.10}}, {1,{0,-1.43,1.10}}});
  const auto ks = dft::rks(mol);
  const auto refined = dft::rks(mol,{76,30,60},dft::Correlation::pw92_modified,{},ks.density);
  const auto density = electronic::electron_density(mol,refined,{0.33,-0.51,0.72});
}
```

Use bohr, hartree and electron number per bohr³. `energy` includes nuclear repulsion. `hartree_energy` and `xc_energy` are the classical electron repulsion and exchange–correlation contributions. `grid_electrons` is the numerical integral of the spin-summed density. Compare it with `mol.electrons` and refine the grid to check the desired observable. The density, orbital energies, coefficients, Mulliken charges, dipole in e bohr and convergence diagnostics follow the electronic module's conventions.

## Functional and equations

Use the [restricted Kohn–Sham equations](https://pyscf.org/user/dft.html) with a local functional Eₓ꜀ = ∫ ρ εₓ꜀(ρ) d³r. `lda(rho,choice)` returns the energy per electron and vₓ꜀ = d(ρ εₓ꜀)/dρ. The exchange energy per particle is −¾(3ρ/π)¹ᐟ³. Choose the correlation model with the third argument of `rks`.

| Correlation | Libxc identifier for the complete functional | Convention |
|---|---|---|
| `pw92_modified` | `LDA_X,LDA_C_PW_MOD` | Default, [Perdew–Wang](https://doi.org/10.1103/PhysRevB.45.13244) with leading coefficient 0.0310907 |
| `pz81` | `LDA_X,LDA_C_PZ` | [Perdew–Zunger](https://doi.org/10.1103/PhysRevB.23.5048) uniform-gas parametrization, piecewise at rₛ = 1 |
| `none` | `LDA_X,` | Local exchange alone |

The spin-summed density matrix D gives the density ρ(r) = χ(r)ᵀDχ(r). The Hartree matrix J[D] uses analytic electron repulsion integrals. The numerical matrix Vₓ꜀ integrates vₓ꜀ χᵢ χⱼ on the same points and with the same weights as Eₓ꜀. The effective operator is h + J[D] + Vₓ꜀. The total is Eₙᵤ꜀ + Tr[Dh] + Tr[DJ]/2 + Eₓ꜀. The sum of occupied orbital energies double-counts classical repulsion and includes the potential in place of the exchange–correlation energy.

## Grids and accuracy

`MolecularGrid` partitions space into [Becke cells](https://doi.org/10.1063/1.454033) with equal radii and three iterations of the cubic switch. Each atom has a Gauss–Legendre radial grid mapped by r = a(1+x)/(1−x), a Gauss–Legendre rule in cos θ and equally spaced azimuths. The default scale a is one bohr. Values of the basis functions are cached. `grid.integrate(D)` returns Eₓ꜀, the integrated electron count and the matrix derivative for that geometry and basis. Storage grows with the product of grid points and basis functions, in addition to the four-index integral storage.

The [checks](tests/check_dft.cpp) compare against [PySCF's numerical solver and Libxc](https://pyscf.org/contributor/dft_developer.html) using a different radial rule and Lebedev angular quadrature. The default PW92 variant gives the following absolute total energy errors for the water geometry above.

| Radial × polar × azimuth per atom | Absolute error, hartree |
|---|---:|
| 20 × 8 × 16 | 2.65 × 10⁻⁴ |
| 56 × 20 × 40, default | 1.56 × 10⁻⁶ |
| 76 × 30 × 60 | 1.47 × 10⁻⁷ |

The [reference generator](tests/fixtures/make_fixtures.py) uses PySCF 2.15.1, Libxc 7.1.2 and STO-3G. It uses PySCF grid level 7 with equal-radius partitioning and no pruning. Grid choices matter for dissimilar atoms. For example, the level-7 preset including the default size adjustment and pruning differed by 1.42 × 10⁻⁵ hartree for HeH⁺ from a refined equal-radius calculation. The unpruned equal-radius reference differs from our 120 × 40 × 80 result by less than 3 × 10⁻¹² hartree. To regenerate the tables run `python tests/fixtures/make_fixtures.py` from this directory in an environment with `pyscf==2.15.1`.

There are 30 pointwise comparisons with Libxc across three functionals, plus eight molecular calculations covering He, H₂, HeH⁺, LiH, H₂O and CO. The tests check energies, potentials, dipoles, highest occupied orbital energies, electron count, orientation sensitivity and the matrix derivative by finite differences. Numerical agreement establishes consistency for a chosen basis and functional. Local functionals can have self-interaction and dissociation errors. The model excludes gradients of the density, hybrids, spin polarization, periodic cells, forces and geometry relaxation.
