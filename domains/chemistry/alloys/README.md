# Binary alloy equilibria

`chemistry::alloys` is a header-only C++20 library for macroscopic binary systems at fixed pressure. It answers three related questions.

* Which phases and compositions minimize Gibbs energy at a specified temperature and overall composition?
* Where does a homogeneous solution become unstable to another phase, and what heat is absorbed at a three-phase transition?
* How do the equilibrium phase fractions and heat capacity change with temperature or model parameters?

The [tin–bismuth example](examples/tin_bismuth.cpp) connects a small inverse problem to independent calorimetry measurements. The [liquid activity library](../phases/liquids.md) covers additional solution models and liquid–liquid coexistence. Here, each solution has a restricted polynomial excess Gibbs energy so its convex branches can be enumerated.

## Worked example

All compositions are **mole fractions of component B**, here Bi. Fractions of phases are also on a mole-of-atoms basis. Use kelvin, J/mol of atoms, and J/(mol K) for entropy and heat capacity. `mole_fraction` accepts a mass fraction between zero and one and molar masses in the same units. Include every phase on a common reference basis.

```cpp
#include <chemistry/alloys/assessment.hpp>
#include <chemistry/alloys/sensitivity.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace chemistry::alloys;
  auto x = [](Real mass) { return mole_fraction(mass, 118.710L, 208.98038L); };
  EutecticData point{411.95L, x(.2101L), x(.5697L), x(.9989L)};
  Term solid{0, 0, 3*R};
  auto fit = calibrate(point, fusion(505.078L, 7168), fusion(544.552L, 11114),
                       solid, solid);
  auto& phases = fit.phases;
  auto event = invariant(phases, 0, 1, 2, {380, 460}, {-5000, 10000});
  auto edge = boundary(phases, 1, .2L, {410, 530});
  auto state = equilibrium(Section(phases, 430), .2L);
  auto rate = response(state).value();

  // Raise liquid L0 by 100 J/mol per unit of the perturbation.
  Model direction{Solution{}, Solution{{}, {}, {{100}}}, Solution{}};
  auto shift = temperature_shift(edge, direction).value();
  auto latent = enthalpy_range(equilibrium(Section(phases, event.temperature), .4L));
  auto half = from_enthalpy(phases, .4L, std::midpoint(latent.low, latent.high),
                            {340, 580});
  std::cout << std::fixed << std::setprecision(5)
            << event.temperature << ' ' << event.transition_heat << '\n'
            << edge.temperature << ' ' << shift << '\n'
            << state.extremes.at(0).average.heat_capacity << ' ' << rate.heat_capacity << '\n'
            << half.state.temperature << ' ' << half.selected.portions.size() << '\n';
}
```

The four lines give the following results.

| Quantity | Result |
| --- | ---: |
| Invariant temperature and heat to melt the eutectic mixture | 411.95000 K, 8395.16118 J/mol |
| Liquidus at `x = 0.2` and local shift per unit perturbation | 462.17523 K, +0.48314 K |
| Frozen and equilibrium heat capacities at `x = 0.2` and 430 K | 24.94339, 99.29166 J/(mol K) |
| Temperature and phase count halfway through the latent interval at `x = 0.4` | 411.95000 K, 3 |

The common solid and liquid heat capacity of $3R$ is illustrative. It cancels out of phase equilibria and transformation enthalpies. The larger equilibrium heat capacity includes the energy needed to redistribute matter as temperature changes. The local shift holds all other coefficients fixed. A new calibration can change several coefficients together.

## Phase descriptions and stability

[`gibbs.hpp`](include/chemistry/alloys/gibbs.hpp) uses a `Term{h, s, cp}` for each endmember and interaction. At $T_0=298.15$ K the first two entries specify enthalpy and entropy. Assume constant $c_p$ over the range of interest and use

$$
H=h+c_p(T-T_0),\qquad S=s+c_p\log(T/T_0),\qquad G=H-TS.
$$

`fusion(Tm, heat, delta_cp)` constructs the **liquid minus solid** term with zero Gibbs difference and the specified heat of fusion at `Tm`. A `Compound{x, value}` represents a pure or stoichiometric phase. A `Solution{a, b, interaction}` uses the [Redlich–Kister expansion](https://doi.org/10.1021/ie50458a036). For $q=x(1-x)$ and $y=1-2x$,

$$
g=(1-x)G_A+xG_B+RT[(1-x)\log(1-x)+x\log x]+q\sum_{j=0}^6 L_j(T)y^j .
$$

Omit trailing zero coefficients. Swapping components reverses the signs of odd terms. `evaluate` supplies energy, enthalpy, entropy and heat capacity. A solution interior also gives the composition derivatives and physical chemical potentials $\mu_A=g-xg_x$, $\mu_B=g+(1-x)g_x$. Pure limits use $0\log 0=0$. No finite derivative pair is assigned to those limits or to isolated compounds.

[`support.hpp`](include/chemistry/alloys/support.hpp) separates **local stability** from **global coexistence**. `spinodals` finds distinct interior roots of

$$
qg_{xx}=RT+q\sum_j L_j\left[j(j-1)y^{j-2}-(j+1)(j+2)y^j\right].
$$

The first term in brackets is zero for $j<2$. This polynomial has degree at most eight. Recursively finding derivative roots partitions the domain into monotone intervals and also exposes a repeated root at criticality. $g_{xx}<0$ indicates instability to small composition fluctuations. A solution with positive curvature may still be metastable.

Construct a `Section(model, T)` once for many feeds. `support(mu)` minimizes $g-\mu x$ over every phase and convex branch, solving $g_x=\mu$ in log odds. Here $\mu=\mu_B-\mu_A$ is a **difference** and the intercept is $\mu_A$. `support(mu, i)` restricts that search to phase index `i`. `candidates(i, mu)` includes stationary candidates that lose the global comparison. A miscibility gap can contribute two contacts with the same phase index. Read a mixture's phase identity, composition and fraction from `portion.contact.phase`, `portion.contact.x` and `portion.fraction`.

[`equilibrium.hpp`](include/chemistry/alloys/equilibrium.hpp) tests each possible homogeneous tangent and otherwise brackets the slope at which the minimizing compositions span the feed. Their monotone ordering with slope follows from comparing the two minimum inequalities. Each singleton or lever-rule pair spanning the feed is an extreme feasible mixture. At a three-phase invariant the overall composition can admit a continuum of mixtures. `extremes` preserves the alternatives, and `gap` reports each mixture's Gibbs energy minus the supporting line at the feed. At an exposed compound vertex several slopes can support the same state. At the ends of the available composition range the solver returns no slope.

## Transitions and energy balance

[`transitions.hpp`](include/chemistry/alloys/transitions.hpp) supplies bracketed searches. Index phases by their positions in `Model`. Each temperature range is in K, each slope range in J/mol.

| Call | Calculation and conditions |
| --- | --- |
| `coexistence(section, left, right, slopes)` | Match minimum intercepts of two distinct phases. Require unique ordered contacts and check every phase for undercutting. |
| `boundary(model, parent, x, temperatures)` | Compare the tangent of the homogeneous parent solution to the lowest competing intercept. Covers solution solidus and liquidus. The optional derivative `dT_dx` is withheld at a cusp. |
| `invariant(model, left, middle, right, temperatures, slopes)` | Nest the outer pair solve inside a temperature solve for the middle phase. Require exactly three contacts ordered by composition. `transition_heat` is middle enthalpy minus the lever-weighted outer enthalpy. |
| `enthalpy_range(state)` and `at_enthalpy(state, H)` | Bound latent heat with the extreme mixtures, then interpolate two extrema to satisfy energy and mass balance. Additional degeneracy can allow other solutions. |
| `from_enthalpy(model, x, H, temperatures)` | Invert a nondecreasing equilibrium enthalpy at fixed feed. Returns temperature, selected mixture and signed energy residual. A flat sensible-heat curve can make temperature nonunique. |

For a unique tie with contacts $a,b$, differentiating the common tangent gives

$$
\dot\mu=(S_a-S_b)/(x_b-x_a),\quad
\dot x_i=(\dot\mu+S_{x,i})/g_{xx,i},\quad
\dot f_b=-\sum_i f_i\dot x_i/(x_b-x_a).
$$

Fixed compounds have $\dot x_i=0$. `response` uses these derivatives at constant pressure and feed. The resulting $C_p^{eq}=\sum_i f_i(C_{p,i}+Tg_{xx,i}\dot x_i^2)$ includes the positive relaxation contribution from each mobile composition. The plain `average.heat_capacity` remains the frozen value. A latent interval requires an energy balance instead of a derivative.

[`sensitivity.hpp`](include/chemistry/alloys/sensitivity.hpp) takes a `Model` of **coefficient derivatives** with the same phase ordering and fixed compound compositions. Use zero terms for unaffected phases. Configurational entropy is independent of those coefficients. For a local perturbation $u_i=\partial g_i/\partial\theta$ at fixed $T,x_i$, `sensitivity` returns derivatives of equilibrium $G,H,S$, slope, compositions and fractions. On a tie, replace $\dot\mu$ by $(u_b-u_a)/(x_b-x_a)$ and $S_{x,i}$ by $-u_{x,i}$ above. The envelope derivative of $G$ is $\sum_i f_i u_i$. `temperature_shift` differentiates either a solution boundary or a three-phase invariant. At an invariant the shift is $T$ times the difference between the middle and lever-weighted outer $u$ values divided by the transition heat. These are local derivatives with fixed participating phases. To assess large changes or switches of phase, solve the modified model again.

### Limits

* Supply 1 to 64 phases, 0 to 7 interactions per solution, and positive temperatures. The model assumes homogeneous substitutional solutions or fixed compounds at bulk equilibrium. It omits sublattice order, strain, surfaces, finite-rate transport, nucleation barriers and pressure dependence.
* Use finite, isolated, sign-changing brackets. For an invariant, the ordered outer pair must be resolvable throughout the temperature search. The algorithms do not count roots or discover all events. Multiple crossings, tangent contacts and topology changes need separate analysis.
* Use energy references of comparable scale. Numerical ties use the larger of $10^{-9}$ J/mol and $512\epsilon$ times the energy or slope scale, where $\epsilon$ is `long double` machine epsilon. The mixture gap must close within four such tolerances. This is a floating-point diagnostic. Unresolved critical roots can merge and an arbitrarily close competing phase can be indistinguishable.
* Interior feeds within $512\epsilon$ of a pure limit are rejected. A stationary composition beyond the log-odds cutoff at roughly $8\epsilon$ from either limit is returned as a flagged pure approximation (`trace_limit`). Avoid inferring trace solubilities from that result. Optional derivatives can be absent at branch changes, criticality or unresolved contacts.
* Check that the assumed heat capacities and reference states are physically appropriate over the entire enthalpy bracket. Signed differences and excess coefficients are allowed. The library cannot infer a valid temperature range or guarantee monotonicity from them. Invalid data, failed brackets, unresolved branches and failed mass or energy closure raise exceptions.

## Tin–bismuth assessment and observations

### What sets the coefficients

The [NIST Bi–Sn system](https://www.metallurgy.nist.gov/phase/solder/bisn.html) reports the *calculated* invariant of the [1996 Lee, Oh and Shim assessment](https://doi.org/10.1007/BF02666734) at 138.8 °C. The Bi **mass** percentages for the Sn-rich solid, liquid and Bi-rich solid are 21.01, 56.97 and 99.89. The [IUPAC calibration report, Table 1](https://list.iupac.org/publications/pac/2006/pdf/7807x1455.pdf#page=12) gives molar masses 118.710 and 208.98038 g/mol, melting points 505.078 and 544.552 K and fusion enthalpies 7168 and 11114 J/mol for Sn and Bi. The corresponding Bi mole fractions are approximately 0.13126, 0.42925 and 0.99807.

[`calibrate`](include/chemistry/alloys/assessment.hpp) fits a small surrogate from this single invariant. Denote the contacts $a,z,b$ in increasing order of Bi content. Model both terminal solids as ideal solutions with a constant enthalpy penalty for the other element in that crystal structure. Subtract the common pure solid reference. At the invariant, $\mu_A=RT\log(1-a)$ and $\mu_B=RT\log b$. The penalties follow from the other two solid chemical potentials. For each liquid component subtract its fusion Gibbs energy and ideal term from the required chemical potential. The remaining two values obey

$$
\mu_A^{ex}=z^2[L_0+(3-4z)L_1],\qquad
\mu_B^{ex}=(1-z)^2[L_0+(1-4z)L_1].
$$

Taking both $L_j$ as temperature-independent enthalpies closes the four equations. The fit checks global support, positive curvature, ordered contacts and positive heat on melting. At the nominal invariant this gives 6948.42 J/mol for Bi in the Sn structure, 20917.40 J/mol for Sn in the Bi structure, $L_0=589.91$ and $L_1=35.98$ J/mol. The invariant does not identify more general temperature dependence. These coefficients belong to this reduced model. They are distinct from the original database parameters.

### Independent prediction and a sensitivity case

[Božinović et al. (2021)](https://doi.org/10.2298/HEMIND210119021B) report seven nominal mole fractions in Table 1 and heating measurements by differential scanning calorimetry in Table 6. The first peak onset represents a eutectic reaction. The second peak temperature is their operational liquidus estimate at 5 °C/min. These temperatures were excluded from the calibration. Sample 3 has no reported liquidus, so there are six liquidus comparisons. The mass percentages for sample 7 sum to 100.03%. All comparisons use the reported mole fractions.

[Belyakov and Gourlay (2017)](https://trc.nist.gov/ThermoML/10.1016/j.tca.2017.05.009.html) discuss discrepancies among measurements of Bi solubility in tin. As a sensitivity exercise, replace the Sn-rich contact alone by $a=0.065$, the **calculated** value discussed in the 2021 study. Refit both liquid coefficients and the solid penalties. This alternative uses information from the comparison paper and is exploratory.

| Model | Liquidus MAE, K | Liquidus RMSE, K | Predicted invariant onsets out of 7 | Onset MAE on supported samples, K |
| --- | ---: | ---: | ---: | ---: |
| Ideal liquid and two pure solids | 9.651 | 12.227 | 7 | 19.543 |
| Nominal assessed contacts | 5.614 | 8.290 | 6 | 0.738 |
| Lower terminal solubility | 6.540 | 9.648 | 7 | 0.890 |

At $x=0.1$, the nominal model predicts **no eutectic melting interval** despite the observed first peak. This feed is outside its outer contacts. Reducing the assumed solubility recovers the missing onset and worsens the liquidus error. The nominal model also underpredicts the liquidus by about 14 K at each of $x=0.5$ and $0.6$. Onset errors have different denominators. The near agreement of an onset temperature largely follows from specifying the invariant temperature in the fit. A heating peak can depend on rate, sample history and instrument response. Six liquidus values give a small external comparison and cannot establish general predictive accuracy. No caloric validation is inferred from the model-derived heat capacities in the paper's Table 7.

## Reproduce the checks

From the repository root with the foundation submodules present, run the following. All CTest checks are offline. The example is an explicit build target.

```sh
work="$PWD/build/earth-next/chem-thermal"
mkdir -p "$work/tmp" "$work/pycache" "$work/cache"
export TMPDIR="$work/tmp" PYTHONPYCACHEPREFIX="$work/pycache" XDG_CACHE_HOME="$work/cache"
cmake -S domains/chemistry -B "$work/release" -DCMAKE_BUILD_TYPE=Release
cmake --build "$work/release" -j2
cmake --build "$work/release" --target example_chemistry_alloys
ctest --test-dir "$work/release" --output-on-failure -R '^check_chemistry_alloys'
example="$work/release/example_chemistry_alloys"
"$example"
```

The [independent calculation](tests/reference.py) uses NumPy and SciPy. [`grid.cpp`](tests/grid.cpp) produces 256 states from eight temperatures, sixteen feeds and two synthetic models. The first model has three miscibility gaps at some temperatures. The second adds another solution and a fixed compound. Python samples the Gibbs surfaces, selects Qhull lower edges and refines contact compositions using a nonlinear system with complex-step derivatives. It estimates equilibrium heat capacities by differencing the resulting enthalpies over $T\pm0.0002$ K. This approach can miss features narrower than its mesh. On this grid, both implementations selected the same phases. Maximum differences were below $10^{-8}$ J/mol in Gibbs energy and enthalpy and $10^{-5}$ J/(mol K) in equilibrium heat capacity.

The same script solves the Sn–Bi fit as a four-variable linear system and computes the ideal-solid grand potentials through log partition functions. It checks liquidus, invariant and latent intervals across 40 interior feeds for all three models. The largest temperature difference was below $10^{-8}$ K. Measurements are a separate check of model error.

```sh
src=domains/chemistry/alloys
c++ -std=c++20 -O2 -I"$src/include" -Ifoundations/physis/units/include \
  "$src/tests/grid.cpp" -o "$work/grid"
python "$src/tests/reference.py" "$work/grid" "$example"
python "$src/tests/observations.py" "$example" "$work/snbi.pdf" --download
```

[`observations.py`](tests/observations.py) needs NumPy and Poppler `pdftotext`. The last command fetches the [publisher PDF](https://www.ache-pub.org.rs/index.php/HemInd/en/article/download/755/1840/8434) only if missing. Omit `--download` to require a local copy. The SHA-256 check runs before table extraction. The verified digest is `cf41563c316cc119f08fbfffd53995c1c8fd941785de49614d8fc52bcaefa3d6`. Checked with NumPy 2.1.3, SciPy 1.15.3 and Poppler 25.03.0. The example's `--table` mode reads interior Bi mole fractions from standard input. It prints each feed followed by three triples of liquidus K, invariant K and latent interval width J/mol, in the order of the table above.

## Further methods

* The [set-based framework for Gibbs energy minimization](https://doi.org/10.1016/j.calphad.2014.09.005) addresses larger phase sets and systems with sublattices. [Sundman, Lu and Ohtani](https://doi.org/10.1016/j.commatsci.2015.01.029) describe equilibrium algorithms in OpenCalphad. Explicit branch enumeration here relies on one independent composition and the finite polynomial curvature equation.
* [Sensitivity estimation for calculated phase equilibria](https://doi.org/10.1557/s43578-020-00073-6) develops likelihood derivatives for multiphase measurements. [Differentiable phase-stability metrics](https://www.sciencedirect.com/science/article/abs/pii/S0364591624000476) place equilibrium derivatives in a broader optimization setting. A directional derivative here is conditional on a model. Statistical uncertainty would also require an error model and parameter covariance.
* [X. Zhang et al. (2025)](https://doi.org/10.1016/j.calphad.2025.102810) combine several kinds of observations in a multi-objective fit. [W. Zhang et al. (2026 preprint)](https://arxiv.org/abs/2608.00516) study automatic differentiation for larger assessments. Both directions become relevant when enough independent observations are available to constrain a richer parameterization than this single-invariant fit.
