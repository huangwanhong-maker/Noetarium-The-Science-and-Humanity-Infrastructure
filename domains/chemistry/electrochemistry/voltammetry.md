# Kinetic voltammetry and small-signal impedance

[voltammetry.hpp](include/chemistry/electrochemistry/voltammetry.hpp) models a flat working electrode and one dissolved couple $\mathrm O+n e^-\rightleftharpoons\mathrm R$. It couples concentration-dependent Butler–Volmer kinetics, separate diffusion fields, uncompensated resistance and a constant double-layer capacitance. A single stateful calculation can combine steps, plateaus, cyclic scans or sinusoidal inputs. The initial concentrations are uniform. All quantities use SI. Positive current denotes **oxidation**.

```cpp
#include <chemistry/electrochemistry/voltammetry.hpp>
#include <algorithm>
#include <iostream>

int main() {
  using namespace chemistry::electrochemistry;
  RedoxCouple c{.diffusion_reduced=8e-10, .rate=1e-4,
                .resistance=0.001, .capacitance=0.2};
  KineticScan scan(c,6e-4,1200,0.25);
  for (int i = 1; i <= 4000; ++i) {
    const double v = 0.25-0.00025*std::min(i,4000-i);
    const auto p = scan.step(v,0.0025); // potential at the end of this step
    std::cout << p.time << ',' << p.applied << ',' << p.local << ','
              << p.current << ',' << p.faradaic << ',' << p.charge << '\n';
  }
  c.bulk_reduced = 0.5; // independent equilibrium experiment
  const auto z = impedance(c,10.,6e-4); // 10 rad/s, ohm m^2
  std::cout << z.real() << ',' << z.imag() << '\n';
}
```

Link `chemistry::electrochemistry`. No external solver or runtime data are required.

## Inputs and outputs

| Parameter | Meaning | Units |
|---|---|---|
| `formal_potential` | Formal potential on the applied potential scale | V |
| `diffusion_oxidized`, `diffusion_reduced` | Positive diffusion coefficients | m²/s |
| `bulk_oxidized`, `bulk_reduced` | Initial concentrations and fixed reservoir concentrations when present | mol/m³ |
| `rate` | Standard heterogeneous rate constant $k^0$, zero suppresses charge transfer | m/s |
| `alpha` | Anodic coefficient in (0,1), cathodic coefficient $1-\alpha$ | dimensionless |
| `temperature`, `electrons` | Temperature and positive electron count per reaction | K, count |
| `resistance`, `capacitance` | Uncompensated series resistance and interfacial differential capacitance per area | Ω m², F/m² |

For a geometric area $A$, enter $R_s=R_{\rm measured} A$ and $C=C_{\rm measured}/A$. Multiply current density by $A$ for total current. At least two cells are needed. `KineticScan(c,depth,cells,initial_local_voltage,boundary)` takes a thickness in metres and initial **local** interfacial potential in volts. This potential sets the reference for capacitive charge. Any initial disequilibrium evolves on the first step. `FarBoundary::reservoir` (default) fixes both concentrations at the outer face. `FarBoundary::blocking` seals that face, leaving a finite inventory.

`step(applied,dt)` advances by a positive interval in seconds. It returns `CurrentSample` with end time `time`, potentials `applied` and `local` in V, `current`, `faradaic` and `capacitive` in A/m², and `surface_oxidized` and `surface_reduced` in mol/m³. `charge`, `faradaic_charge` and `capacitive_charge` are cumulative in C/m². `amount_oxidized` and `amount_reduced` integrate the cell inventories in mol/m². `supplied_oxidized` and `supplied_reduced` measure net inflow from the reservoir, also in mol/m². `oxidized()` and `reduced()` expose cell averages ordered away from the electrode. Copy these views before advancing if a profile must be retained.

## Coupled boundary equations

Let $E$ be the interfacial potential, $E_a$ the applied potential, $z=(E-E^0)/V_T$, and $V_T=RT/(nF)$. The [concentration form of Butler–Volmer kinetics](https://doi.org/10.1007/978-3-319-30292-8) gives the molar flux $q$ in mol m⁻² s⁻¹,

$$
k_a=k^0 e^{\alpha z},\qquad k_c=k^0 e^{-(1-\alpha)z},
\qquad q=k_a R_s^\ast-k_c O_s^\ast .
$$

Here $O_s^\ast,R_s^\ast$ denote surface concentrations. The equilibrium ratio is $O_s^\ast/R_s^\ast=e^z$. Positive $q$ injects O into the first volume and removes exactly as much R. The two layers obey $\partial_t c_i=D_i\partial_{xx}c_i$. Backward Euler finite volumes use face fluxes given by Fick's law and the half-cell distances at both boundaries. Eliminating from the outer boundary produces affine surface responses

$$
O_s^\ast=O_f+B_O q,\qquad R_s^\ast=R_f-B_R q,\qquad
q(E)=\frac{k_a R_f-k_c O_f}{1+k_a B_R+k_c B_O}.
$$

$O_f,R_f$ are the unforced surface values of this step. Each positive $B_i$ includes the implicit response of the first cell plus $\Delta x/(2D_i)$. Dividing by the largest exponential avoids overflow near the transport limits. Nonnegative formulas for the depleted surface and first cell avoid subtracting nearly equal concentrations.

The complete circuit obeys

$$
j_F=nFq,\qquad j_C=C\frac{E-E_{\rm previous}}{\Delta t},\qquad
j=j_F+j_C,\qquad E_a=E+R_s j.
$$

The current increases monotonically with $E$. The voltage without charge transfer and a single evaluation of the faradaic drop there bracket the root. Bisection resolves it before either layer is updated. A failed numerical solve leaves the previous state available. Each step takes linear work and storage in the number of cells with no matrix rebuild inside the scalar iteration.

Over any elapsed time the material and charge balances are

$$
\Delta N_O=N_{O,\rm in}+Q_F/(nF),\quad
\Delta N_R=N_{R,\rm in}-Q_F/(nF),\quad
Q=Q_F+C(E-E_{\rm initial}).
$$

The two supplies can differ when the diffusivities differ. Only faradaic current converts the redox species.

## Independent frequency-domain solution

`impedance(c,angular_frequency,depth,boundary)` returns area-specific impedance in Ω m² for the $e^{i\omega t}$ convention. Use $\omega=2\pi f>0$ rad/s. This is a fresh linear response at the bulk Nernst equilibrium. With finite charge transfer it requires both bulk concentrations to be positive. A positive capacitance and zero rate describe a pure RC circuit. The default depth is infinite.

Linearizing the kinetic law and solving the two harmonic diffusion equations gives

$$
Z_F=\frac{V_T}{nF}\left[
\frac{1}{k^0 O_b^\alpha R_b^{1-\alpha}}
+\frac{W_O}{O_b}+\frac{W_R}{R_b}\right],\qquad
Z=R_s+\left(i\omega C+Z_F^{-1}\right)^{-1}.
$$

For a semi-infinite domain $W_i=1/\sqrt{i\omega D_i}$. For a layer of depth $L$ multiply $W_i$ by $\tanh(L\sqrt{i\omega/D_i})$ at a reservoir or $\coth(L\sqrt{i\omega/D_i})$ at a blocking boundary. These choices yield different low-frequency limits, finite diffusion resistance or finite inventory charging. See the [electrochemical impedance tutorial](https://doi.org/10.1021/acsmeasuresciau.2c00070) for the assumptions behind these finite-length responses.

## Independent validation

[The test program](tests/check_voltammetry.cpp) compares against the following results.

* A fixed-potential step with no series resistance or double layer on the half-line has an analytic response. Laplace transformation of each diffusion field gives $\widehat{\Delta O_s}= \hat q/\sqrt{D_O s}$ and $\widehat{\Delta R_s}=-\hat q/\sqrt{D_R s}$. Substitution gives $q(t)=(k_a R_b-k_c O_b)\exp(\lambda^2 t)\operatorname{erfc}(\lambda\sqrt t)$, where $\lambda=k_a/\sqrt{D_R}+k_c/\sqrt{D_O}$. In the supplied unequal-diffusivity test, both directions agree within 0.024% after 1 s with 1000 cells and steps. The faster reduction limit also recovers the Cottrell current.
* A [Nicholson–Shain scan](https://doi.org/10.1021/ac60210a007) at 0.1 V/s approaches the [Randles–Ševčík](https://goldbook.iupac.org/terms/view/09143) reversible peak coefficient 0.4463, measured as 0.44626. For slow transfer at $10^{-7}$ m/s with cathodic coefficient 0.5 the computed coefficient is 0.35040 against $0.4958\sqrt{0.5}$. The normalization is $nF O_b\sqrt{D_O v/V_T}$. Tests also check peak potentials and the intermediate kinetic regime.
* Variable timesteps with resistance, charging and unequal diffusivities close both species balances within $3\times10^{-17}$ mol/m² in a GCC run. The reservoir develops linear steady profiles. The closed film reaches a uniform Nernst distribution. A pure RC step converges to the exponential transient at first order.
* The nonlinear time simulation driven by a 10 µV sinusoid agrees in complex first harmonic with the analytic continuum impedance within 0.26% at 10 and 1000 rad/s, for both outer boundaries with 100 cells and 1000 samples per cycle. Refining the time grid improves all four comparisons.

## Scope and current research

Time stepping is first order and diffusive. Refine both the timestep and cell width. Resolve the charging time, waveform and diffusion distances of **both** species. To approximate a half-line, move the outer face several times farther than $\sqrt{D_{\max} t_{\max}}$ and check depth convergence. For a staircase hold, take multiple substeps if the within-step current matters. The first capacitive current for an instantaneous potential jump with zero resistance scales as $1/\Delta t$.

The model assumes excess supporting electrolyte, constant properties, a planar homogeneous electrode and a single effective transfer step. It omits migration, convection, activity gradients, adsorption, coupled chemical reactions, porous geometry and voltage-dependent capacitance. [2025 finite-diffusion staircase work](https://doi.org/10.1016/j.electacta.2025.146157) distinguishes sampled current from integrated charge. [Thin-film models](https://doi.org/10.1016/j.electacta.2025.145666) treat permeability beyond the two outer limits here. [2026 hybrid-electrode simulations](https://www.sciencedirect.com/science/article/abs/pii/S0013468626008364) add film chemistry and parameter calibration across electrochemical experiments. Those extensions require additional material parameters. Synthetic checks here validate the stated equations and numerical limits.
