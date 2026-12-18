# Surface protonation and nonlinear double layers

[interface.hpp](include/chemistry/solutions/interface.hpp) models a planar wall facing a semi-infinite electrolyte. It couples the [solution pH and species](titration.md) to a compact Stern layer, a diffuse Poisson–Boltzmann layer and any number of independent protonation site families. The surface is in equilibrium with a large reservoir. Adsorption does not deplete the supplied bulk.

## Example

Use C++20 and link `chemistry::solutions`. The site densities and intrinsic pKa values here describe a synthetic amphoteric surface plus acidic sites.

```cpp
#include <chemistry/solutions/interface.hpp>
#include <iostream>

int main() {
  using namespace chemistry::solutions;
  using namespace chemistry::solutions::surface;
  Mixture sample{{{.01,0,{6.9}}},{{.005,1},{.01,1},{.01,-1}}};
  const auto liquid = Electrolyte::from_solution(sample,{Model::davies});
  Surface wall{{{1.1e-6,1,{5.5,9.1}},{.4e-6,0,{7.7}}},-.0042,.65};
  const auto p = liquid.at_charge(wall);
  std::cout << liquid.ph() << ' ' << p.ph << ' ' << p.potential << '\n';
  const auto point = liquid.profile(p.diffuse_potential,liquid.debye_length());
  std::cout << point.potential << ' ' << p.differential_capacitance << '\n';
  const auto imposed = liquid.at_potential(wall,.025);
  std::cout << imposed.electronic_charge << '\n';
}
```

Here the reservoir pH is about 6.84677. With zero externally imposed electronic charge the reaction-plane potential is −8.91 mV and the local proton activity corresponds to pH 6.69612. The potential one Debye length beyond the compact layer is about −2.29 mV. The equilibrium electronic differential capacitance is 0.5682 F/m². Potential control at +25 mV requires about 0.01936 C/m² of electronic charge in this model.

### Inputs and conventions

- `Electrolyte::from_solution(mixture,conditions,medium)` solves closed or open equilibrium. `Electrolyte::from_titration(initial,stock,dose,conditions,medium)` also accounts for the new spectator and dilution. The state lists hydrogen and hydroxide first, followed by spectators, closed families in protonation order and then any open carbonate species. Neutral entries retain their bulk concentrations.
- `Electrolyte(ph,ions,medium)` accepts a prescribed proton activity and an explicit electroneutral screening composition. Use molalities for `Ion::amount`. Include hydrogen and hydroxide explicitly when they matter for screening. Holding this list fixed while varying pH is useful for partial derivatives in excess supporting salt.
- `Medium` specifies kelvin, relative permittivity and kg of solvent per m³ of **solution**. The latter converts the input molalities to mol/m³. Defaults are 298.15 K, 78.37 and 997. Supply solution equilibrium constants consistent with the temperature. [SI constants](../../../foundations/physis/units/include/physis/units/constants.hpp) set $F$ and $R$. The [CODATA 2022 vacuum permittivity](https://physics.nist.gov/cgi-bin/cuu/Value?ep0) sets $\epsilon=\epsilon_0\epsilon_r$.
- `Surface` takes site families, permanent charge density in C/m² and positive Stern capacitance per area in F/m². The default is infinite capacitance, giving zero compact voltage drop. A `Site` takes mol/m², the charge of the fully protonated site and successive intrinsic pKa values. Use constants free of the electrostatic shift already included below.
- All voltages are relative to unperturbed bulk. Distance increases into the liquid from the outer edge of the compact layer. The model assigns the reaction sites and any externally controlled electronic charge to the same potential plane. A separate reference-electrode offset would be needed to compare absolute electrode potentials.

## Diffuse profile for a mixture of valences

With $V_T=RT/F$, $y=V/V_T$, molar bulk concentrations $c_i$ and signed valences $z_i$, the mobile concentrations are $c_i(x)=c_i\exp[-z_i y(x)]$. The inverse screening length satisfies $\kappa^2=F\sum_i z_i^2 c_i/(\epsilon V_T)$. `debye_length()` returns $1/\kappa$ in metres. The bulk pH can incorporate Davies activity corrections. Within the diffuse layer each activity coefficient stays at its bulk value. This gives ideal Boltzmann partitioning around that reservoir and omits local changes in excess chemical potentials.

The first integral of Poisson's equation with zero field at infinity gives the generalized [Grahame relation](https://knowledge.electrochem.org/estir/hist/hist-66-Grahame.pdf). The supported charge at the wall side of a diffuse plane at potential $V_d$ is

$$
q(V_d)=\operatorname{sgn}(y_d)
\sqrt{2\epsilon RT\sum_i c_i\left(e^{-z_i y_d}-1+z_i y_d\right)}.
$$

The linear terms sum to zero by bulk neutrality. Including them in each exponential remainder avoids cancellation near zero. `diffuse(Vd)` returns this supported charge and $C_D=dq/dV_d$. The **liquid** carries the opposite integrated charge. The zero-voltage derivative is $\epsilon\kappa$.

`profile(Vd,x)` returns potential, outward electric field in V/m, volumetric charge in C/m³ and all local concentrations in mol/m³ in `ions()` order. Define $B(y)=q(V_Ty)/(\epsilon\kappa V_T y)$, with $B(0)=1$. The change $u=\ln\lvert y_d/y(x)\rvert$ removes the infinite-distance singularity. The solver inverts

$$
\kappa x=\int_0^u\frac{ds}{B(y_d e^{-s})}.
$$

Adaptive [Gauss–Kronrod quadrature](../../../foundations/calx/numerics/quadrature/include/calx/quadrature/gauss_kronrod.hpp) and a bracketed Newton update evaluate the profile. The far tail uses the Debye limit once every $\lvert z_i y\rvert$ is below $e^{-34}$. The implementation rejects unrepresentable Boltzmann factors. Numerical representability extends far beyond the model's chemical validity.

`excess(Vd)` integrates the concentration difference from bulk, in mol/m²,

$$
\Gamma_i=\frac{c_i}{\kappa}\int_0^{y_d}
          \frac{\exp(-z_i y)-1}{yB(y)}\,dy .
$$

The excess can be negative for depleted coions. Summing gives $F\sum_i z_i\Gamma_i=-q$. Bound surface populations are separate. The ideal pressure difference $RT\sum_i(c_i(x)-c_i)$ balances $\epsilon E^2/2$ throughout the diffuse region.

## Charge regulation and capacitances

[Ninham and Parsegian](https://doi.org/10.1016/0022-5193(71)90019-1) coupled ionization to electrostatic boundary conditions. [Yates, Levine and Healy](https://doi.org/10.1039/F19747001807) developed a site-binding account of oxide interfaces including ion pairing. This implementation treats proton exchange on independent sites. It omits surface ion pairs and lateral interactions.

At the reaction plane, $V_0=V_d+q/C_S$ and $p_s=p_{\rm bulk}+V_0/(V_T\ln 10)$. Positive potential suppresses local proton activity. For successive site forms $j$, the normalized fractions satisfy $f_{j+1}/f_j=10^{p_s-pK_{a,j+1}}$. A family of density $G$ contributes $FG\langle z\rangle$ to site charge and $FG\,\operatorname{Var}(z)/V_T$ to $C_{\rm site}=-d\sigma_{\rm site}/dV_0$ at fixed bulk conditions.

`at_charge(wall,electronic)` solves $q=\sigma_{\rm fixed}+\sigma_{\rm site}+q_e$ with $q_e$ prescribed, by default zero. `at_potential(wall,V0)` fixes $V_0$ and recovers $q_e$. The supported charge rises with $V_d$ while site charge falls with $V_0$, giving a monotone boundary equation. In particular, zero electronic charge need not imply zero total wall charge.

| Returned field | Derivative or meaning |
|---|---|
| `diffuse.capacitance` | $dq/dV_d$ for the total supported charge |
| `electrostatic_capacitance` | $C_{\rm el}=dq/dV_0=(C_D^{-1}+C_S^{-1})^{-1}$ |
| `sites.capacitance` | $C_{\rm site}$ from equilibrium proton fluctuations |
| `differential_capacitance` | $dq_e/dV_0=C_{\rm el}+C_{\rm site}$ at fixed reservoir chemical potentials |
| `dpotential_dph` | $-V_T\ln(10) C_{\rm site}/(C_{\rm el}+C_{\rm site})$ at fixed electronic charge **and fixed screening composition** |

The last relation is the site-buffer sensitivity discussed by [van Hal and coauthors](https://ris.utwente.nl/ws/files/6691721/Hal95novel.pdf). During a titration the salt composition changes too. Rebuild the electrolyte at each dose to include that effect. For a small potential perturbation with fully equilibrated sites, the electronic differential capacitance can inform a local constant-capacitance approximation in [voltammetry](../electrochemistry/voltammetry.md). If the sites cannot respond on the perturbation timescale, the electrostatic capacitance is the corresponding frozen-site value. This static model does not compute frequency dependence.

`tension_change(wall,initial,final)` integrates the Lippmann relation $\Delta\gamma=-\int q_e\,dV_0$ in J/m² at fixed reservoir chemical potentials. This is a change in interfacial free energy per area. It excludes independent changes in mechanical surface stress or bulk composition.

## Scope and current research

Mean-field screening assumes a continuum dielectric, point ions and a smooth plane. Inspect near-wall concentrations for unrealistic crowding. Multivalent ions can also have strong correlations, hydration and binding effects at moderate concentrations. A single planar solution cannot describe overlap of two diffuse layers. Absolute potentials, true site densities, device geometry and reaction rates require additional input.

* [A 2026 electronic-structure study of compact layers](https://doi.org/10.1021/acs.jpcc.5c08002) distinguishes formal and residual ion charges upon adsorption. A fixed Stern capacitance cannot resolve partial charge transfer or the microscopic origin of dielectric screening.
* [First-principles work on an electrified layered semiconductor](https://doi.org/10.1016/j.susc.2025.122870) shows potential-dependent changes in interfacial water organization and capacitance. Semiconducting electrodes can need additional electronic and space-charge terms.
* [A 2026 preprint combining spectroscopy and constant-potential simulations](https://arxiv.org/abs/2610.09705) examines charge asymmetry of interfacial water. The present diffuse model can show polarity asymmetry from unequal valences alone. Such asymmetry does not establish the molecular mechanism.

## Independent checks

[check_interface.cpp](tests/check_interface.cpp) always checks the analytical 1:1 potential profile, charge, capacitance, individual excesses and electrocapillary integral. A multivalent mixture checks charge neutrality, the pressure first integral, field gradients and Gauss's law. Tests also exercise both surface controls, pH response, surface mass action, a symmetric point of zero charge, aqueous and titration coupling and invalid inputs.

For a separate boundary-value solution, run `python solutions/tests/fixtures/interface.py` from the chemistry directory with SciPy and NumPy available. The [generator](tests/fixtures/interface.py) writes `interface/reference.txt` below `SCIENCE_CACHE` or repository `data/cache`. Run `check_chemistry_interface` with the same cache root. Missing data skip only these checks. Malformed rows fail.

The generator uses [SciPy collocation](https://docs.scipy.org/doc/scipy/reference/generated/scipy.integrate.solve_bvp.html) on the second-order equation over 36 Debye lengths with a decaying linear boundary condition at the remote end. It applies explicit amphoteric and monoprotic mass action at the wall, integrates excess concentrations in physical space and uses four perturbed electronic charges to estimate both capacitances. On nine mixed-valence cases with SciPy 1.18.1, local differences were below $2.4\times10^{-16}$ V at the planes, $1.4\times10^{-14}$ V across 54 profile samples, $4.5\times10^{-12}$ F/m² in the two capacitances and $1.6\times10^{-20}$ mol/m² in species excess. These comparisons test implementations of the same equations.
