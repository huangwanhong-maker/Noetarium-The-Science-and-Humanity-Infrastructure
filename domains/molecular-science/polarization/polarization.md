# Molecular induction and electric response

`molecular_science::polarization` models a finite cluster of charged sites in
vacuum. A uniform external field and the permanent charges induce dipoles.
Mutual polarization lets every induced dipole change its neighbors' local
fields, so the interaction energy generally depends on more than pairs.
Link `molecular_science::polarization`. The following example is in nm.

```cpp
#include <molecular_science/polarization/induced.hpp>
#include <iostream>

int main() {
  using namespace molecular_science::polarization;
  InducedDipoles model({{0.5,0.0013}, {-0.5,0.0013}});
  const Positions x{{0,0,0},{0.21,0,0}};
  const auto r = model.solve(x);
  std::cout << r.state.energy << ' ' << r.induction << ' '
            << r.dipole.x << ' ' << r.polarizability(0,0) << '\n';
}
```

`model(x)` returns a `geometry::Evaluation` compatible with the geometry and
dynamics modules. `solve` additionally resolves the following quantities.

| Input or output | Meaning and units |
|---|---|
| `Site{charge,polarizability,thole}` | Charge in elementary charges e, isotropic polarizability volume in nm³, dimensionless positive damping coefficient (default 0.39) |
| `Options.external` | Uniform field in e/nm², before multiplication by the mechanics Coulomb constant |
| `state` | kJ/mol energy, kJ/mol/nm forces, scalar virial $\sum_i x_i\cdot f_i$ in kJ/mol |
| `permanent` and `induction` | Separate permanent and optimized induction energies in kJ/mol |
| `induced` and `dipole` | Individual induced moments and total moment including the charges, in e nm |
| `polarizability` | Molecular response $\partial p_i/\partial E_j$ in nm³ at fixed geometry |
| `minimum_eigenvalue` and `condition` | Lowest eigenvalue and spectral condition number of the dimensionless curvature matrix |
| `relative_residual` | Euclidean norm of the linear solve residual divided by the right hand side norm, absolute for a zero right hand side |

Set `Options.include_charge_pairs=false` if another potential already counts the
permanent charge pairs. This leaves the fields from these charges and the
external field energy intact. For a charged cluster, the dipole and the
external energy depend on the chosen origin. The total external force is
the net charge times the field times the Coulomb constant.

## Model and derivatives

[Thole's finite charge distributions](https://doi.org/10.1016/0301-0104(81)85176-2)
motivate replacing the singular point dipole interaction. This implementation
uses the [Tinker exponential damping convention](https://tinkerdoc.readthedocs.io/en/latest/text/forcefield/polarize.html)
with the smaller of the two damping parameters. For separation
$R=x_i-x_j$, $r=|R|$, set

$$
t=\min(a_i,a_j)r^3/\sqrt{\alpha_i\alpha_j},\qquad
g=(1-e^{-t})/r^3,\qquad h=3[1-(1+t)e^{-t}]/r^5 .
$$

The charge field at $i$ from $j$ is $q_j gR$. The dipole tensor
$T_{ij}=hRR^T-gI$ has zero self blocks. Tiny $t$ uses a series to prevent
cancellation in $h$. With `damping=false` or a zero polarizability on either
site, $g=1/r^3$ and $h=3/r^5$. The permanent charge pair potential is
always unscreened. Coincident sites are invalid.

Let $E$ be the combined external and permanent field, $D$ the diagonal blocks
$\sqrt{\alpha_i}I$, $A=I-DTD$, and $C$ the Coulomb constant
$138.93545764438198$ kJ nm mol⁻¹ e⁻². Induced dipoles $\mu=Du$ minimize

$$
U_{\mathrm{ind}}(u)/C=\tfrac12 u^T A u-u^T D E .
$$

The solution obeys $Au=DE$ and has energy $-C\mu^TE/2$. Setting
`Options.coupling=Coupling::direct` drops $T$ in the curvature and keeps the
same damped permanent field. For either choice the analytic forces follow
by differentiating the full quadratic expression at fixed $u$, since the
first variation in $u$ vanishes. Differentiating only the simplified energy
at fixed induced moments would omit terms. Three more solves against unit
external fields give the polarizability tensor.

A dense symmetric eigensolve tests stability and Cholesky solves the four
systems. A minimum eigenvalue at or below `stability_floor` (default
$10^{-9}$) raises a domain error even in zero field. This avoids returning a
stationary saddle at a polarization catastrophe. The residual must be below
$10^{-8}$. The work scales cubically in the site count, with quadratic
storage. This is intended for small systems and reference comparisons.

## Verification and scope

`tests/check_polarization.cpp` compares the exact ion–induced dipole
$-Cq^2\alpha/(2r^4)$ potential, the two equal-site longitudinal and transverse
responses $2\alpha/(1-2\alpha/r^3)$ and $2\alpha/(1+\alpha/r^3)$ without
damping, the damped short-distance limit, and the onset of instability.
Independent perturbations of positions, scale and field check forces,
virial, total dipole and susceptibility. Torque and total force include the
uniform field.

`data/cache/polarization/amoeba.txt` contains six small calculations from the
[OpenMM AMOEBA Reference platform](https://docs.openmm.org/latest/userguide/library/08_amoeba_plugin.html).
Generate this optional local cache with `python tests/fixtures/reference.py` in an environment with
`openmm==8.6.1`. Tests read the text cache, skip the external comparison if absent and fail for malformed data. The analytic and differential checks always run. The two-, three- and
four-site geometries use no cutoff, zero permanent higher moments, no
covalent maps, separate direct and mutual runs and a mutual target epsilon
of $10^{-11}$. The site damping factor supplied to OpenMM is
$\alpha^{1/6}$. The measured maximum differences were
$2.23\times10^{-10}$ kJ/mol in total energy, $2.30\times10^{-9}$ kJ/mol/nm
in site force norm and $2.66\times10^{-13}$ e nm in induced dipole norm.
These verify a shared model. The illustrative parameters carry no chemical
fit or experimental accuracy claim.

## Where this model fits

* Full AMOEBA employs higher permanent multipoles and distinct polarization
  groups and scaling rules. [AMOEBA+](https://doi.org/10.1021/acs.jctc.9b00261)
  also treats charge penetration and charge transfer. The implementation here
  has no bonded exclusions, atom typing, periodic sums, repulsion, dispersion
  or charge transfer. Use compatible additional terms before interpreting
  equilibrium structures or trajectories.
* Large systems can exploit iterative induced-dipole solvers or
  [extrapolated perturbation theory](https://doi.org/10.1063/1.4928530).
  A scalable implementation would need convergence and force checks under
  its own truncation and boundary conditions.
* [Learned dipoles for field-driven dynamics (2025)](https://www.nature.com/articles/s41524-025-01751-x)
  address field response in liquids and solids, including polarization
  branches under periodicity. A [2026 preprint on polarizable atomic
  multipoles](https://arxiv.org/abs/2605.05746) learns environment-dependent
  moments with nonlocal response. Neither trained models nor feedback from
  a quantum electronic density enter this fixed-parameter calculation.
