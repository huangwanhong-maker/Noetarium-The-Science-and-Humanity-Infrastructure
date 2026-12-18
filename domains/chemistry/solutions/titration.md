# Buffer response, finite dilution and carbonate reservoirs

[The titration header](include/chemistry/solutions/titration.hpp) extends the closed-family [aqueous solver](README.md) in `chemistry::solutions`. It follows the charge balance through changes in pH, ionic strength, acid dissociation constants, inert salt and finite additions of strong acid or base. The carbonate boundary can conserve dissolved inorganic carbon or maintain a fixed neutral concentration through gas exchange.

## Choosing the boundary

In a **closed** sample, supply carbon as an ordinary `Acid{total,0,{pka1,pka2}}`. Its inventory dilutes with the other components. For **open** equilibrium, omit that family and supply a `CarbonateReservoir` in `Conditions`. The model maintains a constant molality of neutral $\mathrm{CO_2^*}$, which combines dissolved carbon dioxide and hydrated carbonic acid. Supply the corresponding apparent first dissociation constant and the second dissociation constant. If starting with a gas pressure, convert it separately with a Henry coefficient and a fugacity convention consistent with your medium. Do not also include the same carbon in a closed family.

The example uses schematic dilute-water constants near 25 °C. All analytical amounts and the titrant strength are molal, in mol per kg of solvent. One unit of `dose` means one kg of **stock solvent** per kg of **initial solvent**. This choice avoids a density or volume-additivity assumption. Solvent masses are treated as additive, and the solvent inventory is unchanged by proton exchange.

```cpp
#include <chemistry/solutions/titration.hpp>
#include <iostream>

int main() {
  using namespace chemistry::solutions;
  Mixture sample{{},{{.0024,+1},{.005,+1},{.005,-1}}};
  Conditions open{Model::davies,CarbonateReservoir{12e-6,6.35,10.33}};
  Titrant stock{.010,Reagent::acid};

  const auto start = buffer_response(sample,open);
  std::cout << start.solution.ph << ' ' << start.acid_capacity << '\n';
  const auto point = titrate(sample,stock,.10,open);
  std::cout << point.buffer.solution.ph << ' ' << point.dph_ddose << '\n';
  const auto end = endpoint(sample,stock,7.2,0.,.4,open);
  std::cout << end.dose << ' ' << end.buffer.solution.charge_residual << '\n';
}
```

The initial pH is about 8.59065 and the acid-side capacity is 0.005782 mol kg⁻¹ per pH unit. A dose of 0.10 gives pH 8.32615. The calculated crossing of pH 7.2 is near dose 0.228633. A specified pH crossing and a stoichiometric equivalence point can be different.

| Function | Returned quantities |
|---|---|
| `buffer_response(mixture,conditions)` | The existing `Solution` with pH, molal hydrogen and hydroxide, ionic strength, residual and closed-family populations. Optional `carbonate` holds open $\mathrm{CO_2^*,HCO_3^-,CO_3^{2-}}$ in that order. The response includes capacities and sensitivities. |
| `titrate(mixture,stock,dose,conditions)` | A `TitrationPoint` with the new `buffer`, `dose`, `dph_ddose`, `dstrength_ddose` and optional `dynamic_capacity`. Each call starts with the original sample. |
| `endpoint(mixture,stock,target,low,high,conditions)` | The titration point at a bracketed pH. Supply one continuous crossing within the dose interval. The method takes safeguarded Newton steps with the analytical derivative and periodic bisection. |

Conditions default to ideal activities and no gas reservoir. Titrants are fully dissociated monovalent equivalents with an inert spectator. A strong acid adds an anion and a strong base adds a cation. Water autoionization supplies both proton and hydroxide concentrations at equilibrium. A descending or ascending crossing is allowed. A root already at the lower bound is returned first. An unbracketed target or unattainable precision raises an exception. At a flat or nonmonotone part of a curve, inspect the slope and choose an interval on a single branch.

## Activity, charge and the carbon boundary

[IUPAC defines pH through hydrogen activity](https://goldbook.iupac.org/terms/view/P04524). Here $p=\mathrm{pH}$, $I=\frac12\sum_i m_i z_i^2$, $m_i$ is the numerical molality relative to 1 mol/kg and $z_i$ is charge. The ideal model has unit activity coefficients. The inherited Davies model gives $\log_{10}\gamma_z=z^2g(I)$ with

$$
g(I)=-0.509\left(\frac{\sqrt I}{1+\sqrt I}-0.3 I\right).
$$

In particular, $m_\mathrm{H}=10^{-p-g}$ and $m_\mathrm{OH}=10^{p-pK_w-g}$. Each closed acid family has normalized mass-action weights. The adjacent molality ratio from charge $z$ to $z-1$ has base-ten logarithm $p-pK_a+[z^2-(z-1)^2]g$. This is the charge-balance approach discussed by [Kalka](https://doi.org/10.3390/chemistry3020034) and in [work on activity-corrected acid mixtures](https://doi.org/10.1021/acsomega.9b00270).

At fixed neutral molality $m_0$, the two open species are

$$
m_1=m_0\,10^{p-pK_1-g},\qquad
m_2=m_0\,10^{2p-pK_1-pK_2-4g}.
$$

They contribute $-m_1-2m_2$ to net charge and $(m_1+4m_2)/2$ to calculated ionic strength. Only the closed families have conserved totals. The solver brackets a zero of net charge at fixed activity coefficients and, for Davies, brackets self-consistent ionic strength around this inner calculation. Closed systems use `speciate` directly. In dilute carbonate-only water with monovalent spectator ions, the excess of spectator cations over anions equals carbonate alkalinity $m_1+2m_2+m_\mathrm{OH}-m_\mathrm{H}$. This simplified identification depends on the specified species.

Use thermodynamic constants on the chosen scale and supply `Mixture::pkw` explicitly away from the default value 14. The 0.509 Davies coefficient assumes water near 25 °C. The solver enforces $I\le0.5$ mol/kg and the approximation can show [substantial errors much earlier](https://www.ars.usda.gov/arsuserfiles/20360500/pdf_pubs/P2287.pdf). An ideal calculation at another temperature can use matched constants. Neither model includes specific complexation, carbonate precipitation, a variable solvent activity or finite gas-transfer rates.

## Analytical buffer response

For net charge $Q$ and calculated ionic strength $S$, differentiate $Q=0$ and $S-I=0$. Define $M_2,M_3,M_4$ by adding each closed family's molality times its population-weighted $\operatorname{Var}(z),\operatorname{Cov}(z,z^2),\operatorname{Var}(z^2)$ respectively. Water ions and open reservoir species add their **raw** moments $m_i z_i^k$. Spectators do not redistribute. Pairwise sums avoid subtracting two nearly equal moments when one protonation state dominates.

For any perturbation $u$ let $q_u,s_u$ be direct derivatives of $Q,S$ with $p,I$ held fixed. With $L=\ln 10$ the full response is

$$
\begin{pmatrix}
L M_2 & Lg'(I)M_3\\
L M_3/2 & 1+Lg'(I)M_4/2
\end{pmatrix}
\begin{pmatrix}
dp/du\\ dI/du
\end{pmatrix}
=
\begin{pmatrix}
q_u\\ s_u
\end{pmatrix}.
$$

- `fixed_strength_capacity` is $L M_2$ at frozen activity coefficients. For a monoprotic acid of molality $C$ with dissociated fraction $f$, its contribution is $L C f(1-f)$. The water contribution is $L(m_\mathrm{H}+m_\mathrm{OH})$.
- `base_capacity` is $du/dp$ for added strong base with $(q_u,s_u)=(1,1/2)$ at fixed solvent mass. `acid_capacity` is $-du/dp$ for added strong acid with $(-1,1/2)$. In an ideal system both coincide with the fixed-strength response. In a nonideal system the accompanying spectator changes $I$ in both directions. These are one-sided reagent-specific capacities.
- `dph_dsalt` uses $(0,1)$ for an inert 1:1 salt. `dph_dpka` follows the input family and dissociation order. Each successive constant changes the log weights of all less-protonated forms. `dph_dlog_co2` uses a base-ten logarithm, with other constants fixed. These local derivatives can propagate small input uncertainties by $J\Sigma J^\mathsf{T}$ when a compatible covariance matrix is available.

The calculation rejects a singular or nonmonotone local response instead of reporting an infinite buffer capacity. The branch checks are local. They cannot establish uniqueness in a multicomponent nonideal model.

## Stock dilution

Let $x$ denote dose, $C$ stock molality and $z=+1$ for base or $-1$ for acid. The dilution factor is $d=1/(1+x)$. Original analytical molalities become $d$ times their initial values and the new spectator has molality $Cxd$. If $Q_c,S_c$ denote the current contributions from all closed solutes including the added spectator, then

$$
q_x=d(zC-Q_c),\qquad s_x=d(C/2-S_c).
$$

`dynamic_capacity` reports $d(zCx/(1+x))/dp=zCd^2/(dp/dx)$ in mol kg⁻¹ per pH unit. The definition uses the final mixed-solution molality, analogous to [dynamic buffer capacity with dilution](https://doi.org/10.1007/s10953-015-0342-0). The derivative of equivalents per **original** kg would instead be $zC/(dp/dx)$. An identical feed gives no change in pH, so the inverse slope is absent. A dilute acid stock added to a more acidic sample can raise pH and give a negative dynamic capacity. This is a dilution effect.

## Classical and current methods

| Need | Method and relevant limits |
|---|---|
| Equilibrium or local buffer design | Mass-action fractions, electroneutrality and implicit differentiation include overlapping dissociations and water near equivalence. A single Henderson–Hasselbalch ratio needs the actual activity ratio of the conjugate pair. |
| Infer alkalinity from measured curves | [USGS methods](https://or.water.usgs.gov/alk/methods.html) include inflection-point and Gran approaches. [Calkulate](https://calkulate.readthedocs.io/en/latest/) fits alkalinity from titration data with calibration. The forward model here assumes the titrant strength and composition are known. |
| Carbonate response | [PyCO2SYS](https://gmd.copernicus.org/articles/15/15/2022/) uses automatic differentiation to evaluate buffer factors across several carbonate conventions. Specify which quantity stays fixed before comparing derivatives. |
| Gas exchange and unmodelled weak acids | A [2025 comparison of open-cell and single-step measurements](https://doi.org/10.1002/lom3.70002) examines the consequences of organic alkalinity. Use closed and fixed-$\mathrm{CO_2^*}$ limits to investigate sensitivity to boundary conditions. Open laboratory cells can exchange gas on the measurement timescale. |
| High ionic strength or mineral reactions | [PHREEQC](https://water.usgs.gov/water-resources/software/PHREEQC/documentation/phreeqc3-html/phreeqc3.htm) supports richer species and phase balances. The [2026 HyPiT work](https://www.sciencedirect.com/science/article/pii/S088329272600051X) combines Pitzer interactions with a broader geochemical database. Such calculations need internally consistent species and interaction parameters. |

## Validation

[The C++ checks](tests/check_titration.cpp) run without data. They test the pure-water and monoprotic formulas, equally populated polyprotic states, trace-state derivatives, a diluted strong-acid quadratic, stoichiometric and reversed titrations and endpoint failure modes. A manufactured Davies case fixes pH and ionic strength, constructs the two missing spectator concentrations and checks whether both balances recover the prescribed state. One-sided additions to the existing closed solver and independent centred perturbations test the sensitivities.

For the optional external check, use PyCO2SYS 1.8.3.4 and NumPy in a separate Python environment. Run `python solutions/tests/fixtures/titration.py` from the chemistry directory. The [generator](tests/fixtures/titration.py) writes `titration/reference.txt` below `SCIENCE_CACHE` or repository `data/cache`. Run `check_chemistry_titration` with the same cache root. An absent comparison file skips that comparison only. Incomplete or invalid rows fail.

The [PyCO2SYS parameter convention](https://pyco2sys.readthedocs.io/en/latest/co2sys_nd/) uses total alkalinity with either total inorganic carbon or free aqueous carbon dioxide. We use zero salinity, the freshwater constants (option 8), free pH, eight doses and three temperatures from 10 to 35 °C. In this mathematical comparison the same numerical input scale and dissociation constants are used in the ideal equations. PyCO2SYS reports per kg of solution and this library uses per kg of solvent. A real non-dilute comparison needs an explicit mass-scale conversion.

For closed carbon the reference capacity is $-\ln(10)\,\mathrm{beta\_alk}$ from automatic differentiation. The open case uses a fourth-order pH difference of alkalinity at constant dissolved neutral carbon. A separate fourth-order dose difference checks the stock derivative. Across 48 states the local comparison gave maximum absolute discrepancies below $9\times10^{-15}$ pH units and $3.4\times10^{-16}$ in the four numerical species concentrations. Maximum relative differences were $5\times10^{-12}$ in capacity and $2.5\times10^{-9}$ in dose slope. These checks compare equations and conventions. They do not measure the accuracy of any chosen constants for a physical sample.
