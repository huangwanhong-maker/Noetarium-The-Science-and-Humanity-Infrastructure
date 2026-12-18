# Nonideal liquids and phase separation

A homogeneous liquid can satisfy every material balance and still lower its Gibbs energy by separating. For a binary mixture the two equilibrium compositions lie on a common tangent to the molar free energy. The tangent must support the **entire** curve from below. Checking only that two points have the same chemical potentials can select a metastable pair.

Use `chemistry::phases`. These models use liquid mole fractions and a pure-liquid standard state. For a cubic equation of state with vapor fugacities see the [Peng–Robinson flash](README.md). For charged species on a solvent-mass basis see [aqueous speciation](../solutions/speciation.md).

## First calculation

```cpp
#include <chemistry/phases/miscibility.hpp>
#include <iostream>

int main() {
  using namespace chemistry::phases::liquid;
  const Margules model{{1.2,390},{1.2,390}};
  Diagram diagram(model,300.);
  const double feed = .4;
  auto properties = evaluate(model,300.,{feed,1-feed});
  std::cout << "Excess enthalpy " << properties.enthalpy << " J/mol\n";
  if (auto split = diagram.separate(feed)) {
    const auto& pair = split->tie;
    std::cout << pair.lean.x << " and " << pair.rich.x << '\n';
    std::cout << "Rich fraction " << split->rich_fraction << '\n';
    std::cout << "Gibbs change " << split->delta_gibbs << " J/mol\n";
    auto d = diagram.temperature_response(feed).value();
    std::cout << "Rich fraction derivative " << d.rich_fraction_per_K << " / K\n";
  }
}
```

Both limiting log activity coefficients are $1.2+390/T$. At 300 K their value is 2.5. The coexisting mole fractions of component zero are 0.14479 and 0.85521. A feed between those limits separates. As temperature rises the gap narrows, closing when $1.2+390/T=2$. These parameters are synthetic.

## Activity and calorimetry

[`activity.hpp`](include/chemistry/phases/activity.hpp) accepts nonnegative mole amounts with positive total. `evaluate(model,T,amounts)` normalizes a copy to one mole before evaluating the derivatives. Temperatures are absolute in kelvin and `Law{a,b,c,d}` means $a+b/T+c\log(T/1\,\mathrm K)+dT$. All logarithms are natural. Convert coefficients to this convention explicitly, including signs, energy factors and the order of the two species.

| Model | Convention and use |
|---|---|
| `Margules` | Binary $g^E/(RT)=x_0x_1(A_0x_1+A_1x_0)$. Two limiting log activity coefficients become a symmetric regular solution when equal. |
| [`Nrtl<N>`](https://doi.org/10.1002/aic.690140124) | Non-random two-liquid model with `tau[j][i]`, `alpha[j][i]`, $G_{ji}=\exp(-\alpha_{ji}\tau_{ji})$ and zero diagonal τ. Use paired α values for the usual symmetric convention. |
| [`Wilson<N>`](https://doi.org/10.1021/ja01056a002) | `log_lambda[i][j]` includes the liquid-volume ratio. The diagonal is zero. Useful for completely miscible mixtures. Do not use the standard Wilson model to infer a liquid miscibility gap. |
| [`Uniquac<N>`](https://doi.org/10.1002/aic.690210115) | Combinatorial and residual terms with positive molecular volumes `r`, surface areas `q` and coordination number 10 by default. `log_tau[j][i]` specifies the interaction logarithm with zero diagonal. |

The NRTL contribution for component $i$ is $x_i\sum_j x_jG_{ji}\tau_{ji}/\sum_j x_jG_{ji}$. Wilson uses $-x_i\log\sum_j x_j\Lambda_{ij}$. The UNIQUAC residual uses $-q_i x_i\log\sum_j \theta_j\tau_{ji}$ with $\theta_j=q_j x_j/\sum_k q_k x_k$. These index conventions matter even for binary parameters.

Let $F=G^E/(RT)$ for the **extensive** Gibbs energy. Differentiate it in independent amounts and temperature with [Calx jets](../../../foundations/calx/numerics/differentiation/). At one mole the results include

$$
\log\gamma_i=F_{n_i},\quad
H^E=-RT^2 F_T,\quad
\bar H_i^E=-RT^2 F_{n_i T},\quad
C_p^E=-RT(2 F_T+T F_{TT}).
$$

`gibbs`, `enthalpy`, `partial_enthalpy`, `entropy` and `heat_capacity` are molar **excess** quantities in J/mol or J/(mol K). `reduced_mixing` adds $\sum x_i\log x_i$ to `reduced_excess`. The composition matrix `derivatives` contains $\partial\log\gamma_i/\partial n_j$ at a one-mole total. The Hessian is symmetric and each column has mole-fraction-weighted sum zero. These identities, infinite dilution and pure-liquid limits provide independent checks on a parameter implementation. Cost grows with the number of components because the jets carry dense second derivatives.

`bubble(state,saturation)` returns the bubble pressure in Pa and the normalized vapor composition for pure vapor pressures in Pa. It applies $P y_i=x_i\gamma_i P_i^{sat}$, assuming an ideal vapor and negligible pressure correction in the liquid. The state may be a hypothetical homogeneous liquid. `Diagram::azeotropes` finds sign changes of $\log(\gamma_0 P_0^{sat}/\gamma_1 P_1^{sat})$ and flags roots inside a miscibility gap. Only isolated interior crossings are sought. A heterogeneous azeotrope requires explicit vapor–liquid–liquid equilibrium.

## Stable coexistence

[`miscibility.hpp`](include/chemistry/phases/miscibility.hpp) uses $x=x_0$ and $g=g_\mathrm{mix}/(RT)$. A spinodal is a change of sign of $g''$. On each convex branch, minimize $g(x)-s x$ by solving $g'(x)=s$ in logit coordinates or selecting a branch endpoint. For two ordered branches the difference of their minimum values decreases with $s$ at rate $x_\mathrm{left}-x_\mathrm{right}$. Bisecting or interpolating inside the bracket gives a common tangent. Reject a pair if any other convex branch falls below its tangent. The [tests](tests/check_miscibility.cpp) include two separate gaps and a fourth-order model where a locally stable central well lies above the supporting line.

`Diagram(model,T,intervals)` uses a cosine-spaced composition scan with 512 intervals by default and refines sign changes using Brent's method. `spinodals()` gives the local stability boundaries and `ties()` the globally supporting pairs among the resolved branches. For each pair `mismatch` reports the larger absolute log-activity discrepancy. `separate(z)` returns an empty optional for a homogeneous feed or an exact endpoint. Inside a gap it gives the rich-phase mole fraction $f=(z-l)/(r-l)$ and the Gibbs change per mole of feed, relative to the homogeneous liquid.

Repeat at finer resolution. A narrow unsampled interval can be missed. A critical tangency with no change of curvature sign produces no resolved spinodal. Nearly pure endpoints, vanishing curvature, nearly coincident branches and three-phase degeneracy can defeat finite precision. The solver rejects unresolved support, overlapping ties and large activity mismatches. A finite scan is evidence for stability at the tested resolution.

### Response to heating

At fixed feed and pressure, `temperature_response` differentiates a resolved two-phase solution. It is empty off the open tie interval. Writing a dot for a temperature derivative, the derivative of the common slope and those of the endpoints are

$$
\dot s=\frac{g_T(r)-g_T(l)}{r-l},\qquad
\dot x=\frac{\dot s-g_{xT}(x)}{g_{xx}(x)},\quad x\in\{l,r\}.
$$

Here $g_T=-H^E/(RT^2)$ and $g_{xT}=-(\bar H_0^E-\bar H_1^E)/(RT^2)$. The lever derivative is $-[(1-f)\dot l+f\dot r]/(r-l)$. The returned change in heat capacity includes movement of both compositions and their phase fractions. Pure-component reference terms cancel at fixed total composition. Do not continue the local response through the disappearance of a phase or over a critical point.

## Calibration against phase measurements

[`regression.hpp`](include/chemistry/phases/regression.hpp) fits two binary NRTL interactions $\tau_{ij}=a_{ij}+b_{ij}/T$ at a fixed positive symmetric nonrandomness parameter α. Each `Observation{T,lean,rich,weight}` contains two measured mole fractions of component zero and optionally two positive weights. For each component the residual is the difference in **log activity** between those two compositions. The default weight is one. Inverse variances supplied here must refer to log-activity differences, not directly to the measured mole fractions.

`calibrate(rows,alpha)` uses a damped least-squares fit with an analytic Jacobian from the mixed derivatives in amounts and interactions. The initial vector defaults to `{1,0,3,0}`, representing the two τ values at the harmonic mean temperature interleaved with their $b/(1000\,\mathrm K)$ coefficients. Use different starting points to test for multiple optima. A rank check rejects unresolved temperature laws. The returned diagnostics include each pair of residuals, curvatures at the measured compositions and the stable pairs computed independently from the fitted potential. Inspect all three. A small local least-squares residual alone cannot establish global stability.

### Water and 2-methyltetrahydrofuran

[Glass and colleagues](https://doi.org/10.1016/j.fluid.2016.11.004) discuss how an activity fit can give an unstable phase. The [NIST ThermoML record](https://trc.nist.gov/ThermoML/10.1016/j.fluid.2016.11.004.html) contains mole fractions of 2-methyltetrahydrofuran obtained by several methods. We pair observations at matching temperature and pressure. We fit the six Raman and infrared spectroscopy pairs at 293.15–343.15 K and reserve all six chromatography pairs for comparison. This is a separate regression with a reduced temperature law and a fixed α. It does not reproduce the authors' full regression.

With $\alpha=0.30$, the fitted parameters are $a_{01}=0.198969$, $b_{01}=278.480$ K, $a_{10}=8.58599$, $b_{10}=-1632.00$ K with the solvent as component zero. The root mean square log-activity mismatch is 0.01951. The single stable tie at each queried temperature remains below the Gibbs curve on a separate grid of 10,001 compositions. The following are mean absolute errors in **mole fraction** at the two endpoints. Each row repeats the fit with its own fixed α.

| α | Spectroscopy, lean | Spectroscopy, rich | Chromatography, lean | Chromatography, rich |
|---:|---:|---:|---:|---:|
| 0.15 | 0.000588 | 0.004566 | 0.003992 | 0.027587 |
| 0.20 | 0.000606 | 0.004740 | 0.004026 | 0.025561 |
| 0.30 | 0.000621 | 0.004944 | 0.004048 | 0.023171 |

The two measurement techniques and temperature ranges differ. Three held-out temperatures exceed the fitted range, reaching 423.15 K. Pressure also changes and is absent from the liquid model. The comparison cannot isolate extrapolation error, instrument differences and pressure effects. The measurements come from the same study. The liquid stability check does not test stability against vapor.

## Reproduce the checks

```sh
out=build/liquid-mixtures
cmake -S domains/chemistry -B "$out" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out" --target check_chemistry_activity check_chemistry_miscibility
ctest --test-dir "$out" -R '^check_chemistry_(activity|miscibility)$' -V
python domains/chemistry/phases/tests/activity_reference.py "$out/check_chemistry_activity"
python domains/chemistry/phases/tests/thermoml.py "$out/check_chemistry_miscibility" \
    --download --cache "$out" --output "$out/branches.csv"
```

The C++ checks require no downloaded data. The [optional property comparison](tests/activity_reference.py) uses NumPy and [thermo 0.6.1](https://thermo.readthedocs.io/activity_coefficients.html) for 216 ternary states. It compares energies, heat capacities, activity coefficients, partial enthalpies and their composition checks. The [measurement comparison](tests/thermoml.py) uses NumPy and SciPy to refit the parameters with explicit binary formulas and solve the activity equations independently. It checks the archived record identifier and keeps raw measurements and derived tables under the build directory. Use `--alpha .15` or `--alpha .2` for the other two rows.

## Research directions

[Liquid–liquid equilibrium calculations](https://doi.org/10.1007/s40828-026-00227-9) compare the common tangent and isoactivity approaches. [Thermodynamically consistent learning of excess Gibbs energy](https://doi.org/10.1038/s41467-026-71430-y) and [differentiable phase equilibria](https://doi.org/10.1021/acs.jcim.6c00728) motivate two distinct validation problems. First, check that predicted excess properties derive from the same potential and obey pure-component limits. Then test the actual phase compositions and phase count on mixtures withheld as whole systems. A derivative on one phase branch is insufficient evidence about the topology of the diagram.
