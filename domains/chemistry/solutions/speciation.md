# Coupled aqueous speciation and mineral equilibria

Two waters can both be undersaturated with a mineral and still precipitate it when mixed. A dissolved ion can also participate in several complexes and minerals at once. Computing one salt at a time can spend the same calcium twice. The [C++20 solver](include/chemistry/solutions/speciation.hpp) balances the combined inventories and tests which pure phases can coexist. Link `chemistry::solutions`.

Use the [acid-family model](README.md) for independent protonation ladders, [titration](titration.md) for a gas-buffered carbon system or a strong titrant, and this model for a **closed** set of non-water components. Use one thermodynamic convention throughout. All aqueous amounts and solid inventories are in moles per kilogram of solvent. Activities are dimensionless on the 1 mol/kg standard state. A solution volume, solution mass and solvent mass are different denominators.

## First calculation

The following synthetic water contains calcium, inorganic carbon and sulfate. A deliberately small reaction list lets us reproduce it in two independent solvers. The constants approximate selected entries in the [PHREEQC database](https://github.com/phreeqc-dev/phreeqc/blob/master/database/phreeqc.dat) with fixed values chosen for the example. They omit the database’s temperature functions, water activity correction and other species. Obtain a validated set for a specific water body.

```cpp
#include <chemistry/solutions/speciation.hpp>
#include <array>
#include <iostream>

int main() {
  using namespace chemistry::solutions::speciation;
  using chemistry::solutions::Model;
  Problem water{
    {{"Ca+2",2,.04},{"CO3-2",-2,.01},{"SO4-2",-2,.035}},
    {{"HCO3-", {0,1,0},1,-1,10.33},
     {"H2CO3", {0,1,0},2, 0,16.68},
     {"CaCO3", {1,1,0},0, 0,3.224},
     {"CaHCO3+",{1,1,0},1,1,10.91},
     {"CaSO4", {1,0,1},0, 0,2.25}},
    {{"Calcite",  {1,1,0},0,-8.48},
     {"Anhydrite",{1,0,1},0,-4.36},
     {"Aragonite",{1,1,0},0,-8.336}}
  };
  const Settings options{Model::davies};
  const auto state = equilibrate(water,options);
  std::cout << "pH " << state.ph << " and I " << state.strength << " mol/kg\n";
  std::cout << "Free calcium " << state.at("Ca+2").molality
            << " of " << state.dissolved[0] << " dissolved mol/kg\n";
  for (const auto& phase : state.minerals)
    std::cout << phase.name << ' ' << phase.amount << " mol/kg, SI "
              << phase.saturation_index << '\n';

  const auto response = sensitivity(water,std::array{.001,0.,.001},options);
  std::cout << "Local pH change per unit of the specified perturbation "
            << response.ph << '\n';
}
```

The predicted pH is 6.45464 and ionic strength is 0.0648602 mol/kg. Calcite and anhydrite coexist at saturation. Aragonite has the same component formula as calcite but a greater dissolution constant, so it remains absent with a saturation index of −0.144. Compare the free calcium molality to total dissolved calcium. Neutral aqueous pairs carry mass even though they make no direct contribution to ionic strength. The perturbation adds calcium and sulfate in the exact proportions of anhydrite. While that phase remains present it takes up the added inventory, leaving a pH derivative effectively equal to zero.

## Defining chemical reactions

| Input | Meaning |
|---|---|
| `Component{name,charge,dissolved}` | A reference aqueous species and the **analytical total** initially dissolved in all forms of this component |
| `Complex{name,formula,protons,charge,log_beta}` | Formation from the component species and a signed number of protons |
| `Mineral{name,formula,protons,log_k,initial,equilibrate}` | Dissolution to the components and signed protons, with an optional initial amount and equilibrium flag |
| `Problem::pkw` | Negative base-ten logarithm of the ionic product of water, default 14 |

Every formula is a vector of nonnegative integer counts, in component order. Supply at least one nonzero count. All named aqueous and mineral species must be distinct. `H+` and `OH-` are built in. Choose independent components whose conserved units are meaningful for the application. Names are labels. The code checks charge and the declared component counts, but it cannot infer elemental composition, solvent coefficients or missing reactions from a name.

For a complex $j$, use formation constants. With component charges $z_i$, counts $\nu_{ji}$ and proton count $h_j$,

$$
 z_j=\sum_i\nu_{ji} z_i+h_j,\qquad
 \log_{10}a_j=\log_{10}\beta_j+\sum_i\nu_{ji}\log_{10}a_i+h_j\log_{10}a_{\mathrm H^+}.
$$

A negative proton count puts protons on the product side of formation. For example, treating bicarbonate as the basis for carbon, carbonate has $h=-1$ and $\log_{10}\beta=-10.33$ in the example. With carbonate as the basis, bicarbonate has $h=1$ and $\log_{10}\beta=10.33$. Activities use $a_j=\gamma_j m_j/(1\ \mathrm{mol/kg})$ and $\mathrm{pH}=-\log_{10}a_{\mathrm H^+}$. The solvent activity is fixed at one. Hydrogen exchange with water supplies the pH degree of freedom. Use electroneutrality with all actual counterions represented.

For a pure mineral $r$ use the dissolution reaction, with the signed proton count on the product side. The products must have zero net charge. Its ion activity product and saturation index are

$$
 Q_r=a_{\mathrm H^+}^{h_r}\prod_i a_i^{\nu_{ri}},\qquad
 SI_r=\log_{10}Q_r-\log_{10}K_r.
$$

Changing from carbonate to bicarbonate as the reference changes the calcite reaction to $\mathrm{CaCO_3(s)+H^+\rightleftharpoons Ca^{2+}+HCO_3^-}$. Enter $h=-1$ and $\log_{10}K=-8.48+10.33$. Transform the entire reaction set together. The [USGS PHASES documentation](https://water.usgs.gov/water-resources/software/PHREEQC/documentation/phreeqc3-html/phreeqc3-36.htm) gives the dissolution convention.

At temperature $T$ in kelvin, `phase.precipitation_gibbs_j_mol(T)` returns $-RT\ln(10)\,SI_r$, the molar reaction Gibbs energy for precipitation. Positive supersaturation gives a negative precipitation energy. Predicting a rate also requires kinetic data. The temperature scales this conversion only. Supply constants already evaluated for that temperature.

## Inventory and phase selection

A component’s conserved amount per kilogram of solvent is its initial dissolved total plus its amount in the supplied solids. For each component, and for each equilibrium mineral, require

$$
 T_i=\sum_j\nu_{ji}m_j+\sum_r\nu_{ri}n_r,\qquad
 \sum_j z_jm_j=0,\qquad
 n_r\geq0,\quad SI_r\leq0,\quad n_r SI_r=0.
$$

The aqueous sums include free components, complexes and both water ions. $n_r$ is the final solid inventory. With an initial solid of zero the phase can still precipitate. With limited initial stock, complete dissolution may leave the water undersaturated. `change` is final minus initial amount, so a negative value means dissolution. Set `equilibrate=false` with zero stock to report a mineral index without forcing equilibrium. This supports comparisons of potential supersaturation and equilibrium removal. See [USGS equilibrium phases](https://water.usgs.gov/water-resources/software/PHREEQC/documentation/phreeqc3-html/phreeqc3-13.htm) for the broader range of phase constraints in PHREEQC.

Output `inventory`, `dissolved` and `residual` use component order. Residual is final aqueous plus final solid minus initial inventory. `aqueous` lists the free components, then complexes, H⁺ and OH⁻. A zero-inventory component excludes every species requiring it. Excluded aqueous species have zero molality and log activity $-\infty$. An impossible mineral has $SI=-\infty$ and zero amount. Interpret its complementarity through absence rather than multiplying zero by infinity numerically.

## Mixing and the two crossings

`mix(a,b,f)` takes the fraction $f$ of **solvent mass** contributed by B. It mixes analytical inventories and any entrained pure phases linearly before re-equilibrating. The end members must have identical ordered components, reactions, constants, phase settings and water product. For filtered feeds use their dissolved totals after filtration and zero solid stocks. Check conservation of both components and solvent before applying this convention.

```cpp
#include <chemistry/solutions/speciation.hpp>
#include <iostream>

int main() {
  using namespace chemistry::solutions::speciation;
  Problem a{{{"Ca",2,.02},{"Cl",-1,.04},{"Na",1,0},{"SO4",-2,0}},
            {},{{"Anhydrite",{1,0,0,1},0,-4.36}}};
  Problem b = a;
  b.components = {{"Ca",2,0},{"Cl",-1,0},{"Na",1,.04},{"SO4",-2,.02}};
  const auto lower = saturation_crossing(a,b,0,0,.5);
  const auto upper = saturation_crossing(a,b,0,.5,1);
  std::cout << lower.fraction_b << ' ' << upper.fraction_b << '\n';
  std::cout << equilibrate(mix(a,b,.5)).minerals[0].amount << " mol/kg\n";
}
```

In this analytical limit, activities equal molalities numerically and aqueous pairs are omitted. The pre-precipitation activity product is $0.02^2 f(1-f)$. Both end members lack one of the components. Crossing $K=10^{-4.36}$ twice creates an interior precipitation region. At the midpoint the predicted amount is $0.01-\sqrt K$ mol/kg. With the same reaction list and Davies activities, the midpoint stays undersaturated. This sensitivity illustrates the effect of the activity model. Quantitative scale forecasts also need measured conditions, relevant complexes and kinetics.

`saturation_crossing` temporarily holds the named phase out of equilibrium, requires zero initial stock of that phase, and bisects one sign bracket. Other equilibrium phases remain active candidates. The result includes the mixing fraction, final bracket and monitored solution. Scan a range first and separately bracket each sign change. Tangencies and coincident saturation plateaus require separate interpretation. A narrow bracket bounds uncertainty in fraction for the numerical model only.

## The numerical method

Classical ion-association methods use a small set of basis concentrations or activities. [MOOSE’s equilibrium formulation](https://mooseframework.inl.gov/releases/moose/2024-11-11/modules/geochemistry/theory/equilibrium.html) describes eliminating secondary species through mass action. This solver eliminates them too, then uses an activity transformation that makes the fixed-coefficient system a convex minimization under linear mineral constraints.

Let $x_H=\ln a_{\mathrm H^+}$ and $x_i=\ln a_i-z_i x_H$ for the components. Stack component counts and the species charge into $v_j=(\nu_j,z_j)$. At fixed ionic strength, numerical aqueous molalities satisfy

$$
 m_j=\exp(\ln\beta_j+v_j^T x-\ln\gamma_j).
$$

Use $\beta=1$ for a free component and H⁺, and $\beta=10^{-pK_w}$ for OH⁻. Mineral rows $v_r=(\nu_r,0)$ have zero final entry because their dissolution reactions are neutral. Define

$$
 \Phi(x)=\sum_j m_j-(T,0)^T x,\qquad
 v_r^T x\leq\ln K_r,\qquad
 H=\nabla^2\Phi=\sum_j m_j v_jv_j^T.
$$

The gradient contains the dissolved component imbalances and net charge. Nonnegative Lagrange multipliers of the mineral constraints supply exactly the missing solid amounts. For positive inventories the free solutes and water ions span the variables. The Hessian is positive definite in exact arithmetic on those variables. Absent components are held inactive. This convexity statement applies at **fixed** activity coefficients.

For active mineral columns $V$ the iteration solves

$$
 \begin{pmatrix}H & V\\ V^T & 0\end{pmatrix}
 \begin{pmatrix}d\\n\end{pmatrix}
 =
 \begin{pmatrix}-\nabla\Phi\\\ln K-V^T x\end{pmatrix}.
$$

A diagonally scaled, pivoted dense solve gives the activity step $d$ and the multiplier estimate $n$. A feasible step stops at the first new mineral boundary. Backtracking tests decrease of the Lagrangian at the current multipliers. The Newton equation gives its directional derivative as $-d^T H d$, which avoids cancellation among nearly balanced terms. Near stationarity a negative multiplier releases its phase. Repeated constraints can make the mineral split nonunique. The solver rejects exact duplicate or scaled-equivalent dissolution constraints for accessible equilibrium phases. More general dependent reactions or nearly singular systems can still exhaust iterations or lose numerical rank. Inspect the inventories and phase indices.

`Settings::activity` selects ideal coefficients by default or the [existing Davies convention](README.md). For Davies, the outer solve recomputes the equilibrium with updated coefficients and reuses the previous activities and active phases. It seeks

$$
 I=\tfrac12\sum_j z_j^2m_j,\qquad
 \log_{10}\gamma_j=-0.509 z_j^2\left(\frac{\sqrt I}{1+\sqrt I}-0.3I\right).
$$

The fixed-point proposal must stay within a running bracket, with bisection as fallback. Ionic strength includes water ions and every charged complex. The Davies limit here is 0.5 mol/kg, and its coefficient is for dilute aqueous solutions near 25 °C. Reliability may deteriorate well below that limit, especially for multivalent ions. Specific interaction models, Pitzer coefficients and variable water activity require additional thermodynamic data. See [USGS solution-species conventions](https://water.usgs.gov/water-resources/software/PHREEQC/documentation/phreeqc3-html/phreeqc3-50.htm).

The default tolerance is $10^{-10}$ for relative inventory and ionic strength errors, absolute net charge scaled by total absolute ionic charge, and the active log saturation residual in natural logarithms. A step criterion also checks activity changes until residuals reach the roundoff floor. The limits are 160 Newton steps per fixed-strength solve and 100 coefficient iterations. Numerical failure, infeasible phase constraints or exceeding the Davies domain raises an exception. Inputs with extreme constants, vanishing trace species, dependent reactions or poorly conditioned balances can exceed double precision. Species whose computed molality underflows may retain a finite log activity.

### Local sensitivities and recent methods

`sensitivity(problem,delta,settings)` differentiates along $T+\epsilon\,\delta$ while holding initial solids, reaction constants and the phase assemblage fixed. Its output is the derivative at $\epsilon=0$ of pH, strength, all aqueous molalities and mineral amounts. The same bordered linear system gains the ionic-strength equation. Each species contributes

$$
 dm_j=m_j\left(v_j^T dx-\frac{d\ln\gamma_j}{dI}\,dI\right).
$$

The additional row enforces $dI=\tfrac12\sum z_j^2\,dm_j$. A phase can appear or disappear under a finite perturbation. The function rejects directions that perturb a zero component and equilibria at a detected phase switch. For uncertainty spanning such a boundary, recompute the equilibrium on both sides. Near a poorly conditioned phase boundary, compare analytic derivatives with finite changes.

The active-set method makes the predicted assemblage explicit. [Recent work on precipitation formulations](https://www.sciencedirect.com/science/article/abs/pii/S0098300426000907) instead encodes the paired inequalities with Fischer–Burmeister or piecewise equations. This can simplify changing mineral assemblages in a larger coupled solver. [Reaktoro’s on-demand learning approach](https://reaktoro.org/tutorials/machine-learning/index.html) uses prior equilibrium calculations for predictions and returns to a conventional solve when a prediction fails its checks. [A 2026 study of reactive transport](https://link.springer.com/article/10.1007/s10596-026-10457-y) also investigates reuse of earlier equilibrium data. This library supplies local derivatives and residuals for studying those ideas. It does not fit a surrogate or advance transport, reaction kinetics, redox, a gas phase or a changing solvent mass.

## Independent validation

Run the offline checks from the repository root.

```sh
cmake -S domains/chemistry -B build/chemistry -DCHEMISTRY_CHECKS=ON
cmake --build build/chemistry --target check_chemistry_speciation
ctest --test-dir build/chemistry -R check_chemistry_speciation -V
```

[The C++ tests](tests/check_speciation.cpp) include analytical salt and ion-pair limits, agreement with the existing acid-family solver, changed primary species, depletion of initial stock, competing polymorphs, two crossing points, sampled component inventories, finite-difference derivatives and invalid inputs. The optional [reference generator](tests/fixtures/speciation.py) uses `phreeqc==1.1.1`, NumPy and SciPy. It contains a small explicit reaction set and reads no external data.

| Reference | Comparison in the test case |
|---|---|
| [USGS IPhreeqc](https://www.usgs.gov/software/phreeqc-version-3) 3.8.6, fixed constants and near-ideal coefficients | After equilibration pH differs by $2.62\times10^{-9}$ or less, and the eight non-water aqueous molalities by at most $3.43\times10^{-11}$ mol/kg |
| Same comparison, phase inventories | Calcite and anhydrite differ by less than $1.1\times10^{-10}$ mol per original kg of solvent. Aragonite remains absent |
| SciPy bounded nonlinear least squares with Davies coefficients | Maximum relative difference among ten aqueous molalities is below $2\times10^{-12}$ with solver tolerance $10^{-12}$ |

The PHREEQC fixture sets a very large ion-size parameter and zero linear correction to approximate ideal solutes in its extended Debye–Hückel convention. The parameter is a numerical limiting device. PHREEQC also tracks solvent activity and mass, introducing a small expected discrepancy. For Davies the Python calculation solves simultaneously for every log molality, two positive mineral amounts and ionic strength. It assumes the reported two-phase assemblage, then verifies the inactive polymorph. The C++ solver must select the phases on its own. These comparisons check computation under the stated reaction list. They provide no calibration against natural-water observations.
