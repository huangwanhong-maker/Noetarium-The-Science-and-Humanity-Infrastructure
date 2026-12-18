# Atmospheric moisture from vertical profiles

How much water vapor passes a coastline? Can a moving array of soundings distinguish moisture convergence from a weather system evolving during the survey? `climate::moisture` connects vertical observations to horizontal transport, a flux integral around a survey boundary and a local space–time moisture budget. The [Arctic case](arctic.md) compares the two estimators, tests predictions across missing flight segments and shows how the sign of convergence can depend on a single sounding.

The C++20 header-only library links `calx::linalg`. [Build and replay instructions](arctic.md#reproduce-the-analysis) cover the offline checks and an optional comparison with real observations. Public functions use the namespace `climate::moisture`.

| Header | Analysis |
|---|---|
| [column.hpp](include/climate/moisture/column.hpp) | Pressure support, vapor amount, vector transport, moisture-weighted wind, shear and spherical coordinates |
| [boundary.hpp](include/climate/moisture/boundary.hpp) | Bidirectional flow across an open path, net inward flow and area-average convergence on a closed convex polygon |
| [budget.hpp](include/climate/moisture/budget.hpp) | Moving sondes on common pressure levels, local gradients, storage, convergence, geometry diagnostics and blocked prediction errors |
| [sensitivity.hpp](include/climate/moisture/sensitivity.hpp) | Whole-profile and whole-group deletions with joint covariance for integrated terms |

## Start with a common pressure layer

Use decreasing pressure in Pa, specific humidity in kg of water vapor per kg of moist air, and winds **toward** east and north in m/s. Convert humidity supplied as a mixing ratio $r$ using $q=r/(1+r)$. Convert meteorological wind from azimuth $\alpha$ to $(-s\sin\alpha,-s\cos\alpha)$ at speed $s$, with $\alpha$ clockwise from north. Latitude and east-positive longitude are in degrees. Time is seconds relative to one common origin.

```cpp
#include <climate/moisture/boundary.hpp>
#include <iostream>

int main() {
    using namespace climate::moisture;
    Layer layer{95000., 65000., 20000.};
    Sounding profile{
        {98000., .009, {2., 10.}},
        {80000., .006, {3., 12.}},
        {62000., .003, {8., 14.}}
    };
    auto coverage = inspect(profile, layer);
    if (!coverage.complete()) return 1;
    auto c = integrate(profile, layer);
    std::cout << c.water << " mm, northward transport "
              << c.transport.along(0.) << " kg/(m s)\n";

    // Two idealized columns on an eastward survey leg. Left is north.
    std::vector<Station> path{
        {{0., 179.8}, c.transport, 0.},
        {{0., -179.8}, {20., -40.}, 240.}
    };
    auto flow = crossing(path, {50000., 300.});
    std::cout << flow.net() << " kg/s net, " << flow.right
              << " kg/s southward\n";
}
```

Each `Layer{bottom,top,max_gap}` specifies a required pressure range and a sampling limit. Omit unavailable readings. `inspect` reports missing pressure depth at both ends, interior pressure depth skipped because of wide gaps, widest intersecting sampling interval and usable fraction. An interval crossing a boundary must satisfy the gap test at its full original width. Every retained sounding must cover the entire slab. The integration never extrapolates to the surface or rescales a partial column. Use site-specific surface pressure near terrain and define a common above-ground slab before comparing horizontal gradients.

For constant $g=9.80665$ m/s², the hydrostatic mass of moist air per unit area in a pressure interval is $dp/g$ when integrated from low to high pressure. With horizontal wind $\mathbf v$, vapor amount and transport follow from

$$
W=\frac1g\int_{p_t}^{p_b}q\,dp,\qquad
\mathbf F=\frac1g\int_{p_t}^{p_b}q\mathbf v\,dp,\qquad
\bar{\mathbf v}_q=\mathbf F/W .
$$

`water` is kg/m², numerically mm of liquid water. `transport` is kg/(m s). The magnitude of this vector allows opposing flows to cancel. `wind_spread` is the square root of the moisture-weighted mean of $|\mathbf v-\bar{\mathbf v}_q|^2$. Both wind diagnostics are absent for a dry column. Linear interpolation of $q$ and each wind component separately makes the moments polynomials of degree at most three. Two Gauss points per clipped interval integrate them exactly under that interpolation assumption. Measurement error and unresolved vertical structure still matter.

## Carry vectors into a common frame

A sonde moves as it descends. Pass the level positions and `integrate(profile,layer,center)` when computing vectors in a shared frame. Omitting `center` assumes all supplied wind components already share axes. `local(center,point,wind)` reports the geodesic displacement in the central tangent plane and the wind parallel transported to the center. Longitudes may straddle the antimeridian. At the pole the specified longitude defines the axes.

The library uses a sphere of radius 6,371,000 m. Given radial unit vectors $a$ at the center and $b$ at the sample, let $\gamma$ be the central angle. The displacement in the central east and north directions comes from $R\gamma[b-(a\cdot b)a]/\sin\gamma$. For a wind $v$ tangent at $b$, parallel transport along the shorter arc gives

$$
v_a=v-\frac{v\cdot a}{1+a\cdot b}(a+b).
$$

This rotation preserves length. The local calculation requires points on the near hemisphere. A linear approximation may lose accuracy much sooner. With large extents or sharp fronts, test smaller sectors and use forecast or reanalysis fields to investigate representativeness.

## Cross a line or enclose an area

For `crossing` or `enclose`, each station's transport must be expressed in **its own** tangent frame. Supply `Limits{max_length,max_span}` for the longest permitted arc in meters and the largest representative time difference across stations in seconds. Both require a scientific choice appropriate to the phenomenon. The time limit checks nominal survey timing. It cannot correct for a moving front.

For consecutive radial unit vectors $a,b$, the normal to the short arc pointing left is constant in Earth-centered coordinates, $n=(a\times b)/|a\times b|$. Assume $n\cdot\mathbf F$ varies linearly between the endpoints. Each leg reports the integrals of its positive and negative parts, splitting at an interior sign change. Thus gross flow in both directions remains visible even when net flow is small.

`enclose` expects an ordered, strictly convex, local spherical polygon. Leave out the repeated closing vertex. The code checks each edge against all other vertices and requires the normalized vertex mean to place the polygon on its near hemisphere. It rejects ambiguous arcs, collinear edges and self-intersections. Spherical triangle solid angles give area $A$ following [van Oosterom and Strackee](https://pubmed.ncbi.nlm.nih.gov/6832789/). Net inward flux in kg/s divided by $A$ estimates **area-average convergence** in kg/(m² s). Reversing the vertex order leaves this result unchanged.

## Separate transport gradients and local change

This example observes three stations twice. The independent temporal repeats allow storage to be separated from spatial gradients. The changing water content and uniform northward wind are synthetic.

```cpp
#include <climate/moisture/sensitivity.hpp>
#include <iostream>

int main() {
    using namespace climate::moisture;
    std::vector<Sounding> data;
    std::vector<Location> sites{{45., -1.}, {45., 1.}, {46., 0.}};
    Location center{45.3, 0.};
    for (auto site : sites) {
        double y = local(center, site, {}).displacement.north;
        Vector wind = local(site, center, {0., 12.}).wind;
        for (double t : {-1200., 1200.}) {
            double q = .005 - 1.e-8*y + 1.e-7*t;
            data.push_back({{90000., q, wind, site, t},
                            {60000., q, wind, site, t}});
        }
    }
    auto plan = uniform({90000., 60000., 30000.}, center, 0., 6);
    auto result = jackknife(data, plan);
    auto& terms = result.full.integrated;
    std::cout << 3600*terms.convergence << " mm/h convergence, "
              << 3600*terms.tendency.value() << " mm/h local storage\n";
    if (!result.full.validation || !result.covariance) return 1;
    return 0;
}
```

`uniform` creates an equally spaced pressure mesh including both endpoints. A `Plan` can also carry an irregular descending mesh. `analyze` first maps positions and winds to the central frame, then interpolates humidity, winds, displacements and time to each requested pressure. Products are formed after interpolation. At each pressure fit the following model independently to $f=q,u,v,qu,qv$ using the same pivoted QR factorization,

$$
f_i=f_0+f_x x_i+f_y y_i+f_t(t_i-t_0)+\epsilon_i .
$$

Locations vary with pressure. Spatial derivatives are in m⁻¹ and time derivatives in s⁻¹ times the units of $f$. At the center of these geodesic normal coordinates, derivatives of parallel-transported vector components give the covariant derivative. `temporal=false` omits the time regressor and withholds storage and residual. The time-dependent model needs at least five soundings. The steady model needs at least four. Both require full rank at every pressure. A fitted plane can predict unphysical negative humidity outside its useful range. Inspect the pressure-level estimates and test the target region with independent observations.

| Member of `Terms` | At one pressure, with $u,v$ eastward and northward |
|---|---|
| `convergence` | $C=-\partial_x(qu)-\partial_y(qv)$ |
| `advection` | $A=-u_0 q_x-v_0 q_y$ |
| `mass` | $M=-q_0(u_x+v_y)$ |
| `mismatch()` | $C-A-M$ |
| `tendency` | $q_t$ |
| `residual()` | $q_t-C$ |

A smooth field obeys the product rule pointwise. Fitting a plane to a product generally differs from multiplying fitted planes and differentiating at the center. Report the discrepancy. It can expose curvature, incomplete spatial sampling or correlated variations and has no independent source interpretation.

`Budget::integrated` uses trapezoidal pressure integration of the level estimates divided by gravity. Use a mesh refinement check. `integrate` instead uses every original sampling interval for a single column. Integrated rates are kg/(m² s). Positive convergence contributes to local moistening. In a fixed slab, storage minus horizontal convergence includes transport through both pressure boundaries, vapor sources and sinks, and errors in sampling and modeling. Even an exact horizontal estimate cannot determine rainfall on its own.

## Check the survey before drawing conclusions

* `Budget::worst` reports the largest sample leverage, the variance multiplier at the evaluation center, maximum slope variance inflation factor and maximum radius across pressure levels. High leverage can indicate a location supported by only one profile. High variance inflation can mean a time trend is nearly indistinguishable from progression along the flight path. The QR rank tolerance is $10^{-10}$ after centering and scaling the slopes. For a thin pivoted factorization $XP=QR$, sample leverage is the squared row norm of $Q$. The center variance multiplier is $|R^{-T}P^Tx_0|^2$ for the centered and scaled evaluation row $x_0^T$. The triangular solve avoids forming a normal matrix when the flight geometry approaches degeneracy.
* `analyze(sample,plan)` predicts each omitted profile by dividing its fitted-minus-measured residual by $1-h_{ii}$ at each level. This is the exact linear deletion identity, also called PRESS. `analyze(sample,plan,labels)` withholds all profiles with one common integer label together and explicitly refits. All levels use the same split. The per-profile errors are integrated before computing water and vector RMS. Training-mean errors use the identical splits. Validation is absent on loss of rank or when $1-h_{ii}\le10^{-8}$. Averages over the remaining soundings are useful baselines.
* `jackknife` additionally re-estimates all terms after deleting each profile or labeled group. With $G$ equal-sized groups, the joint covariance is $(G-1)/G$ times the sum of outer products of the deletion estimates centered at their average. Use `Quantity` and `standard_error` or the covariance in `values` order. The matrix includes algebraically dependent terms. Avoid inverting it. Unequal deletion sizes or an unavailable fit suppress the covariance. Grouping keeps vertically dependent observations together. A small number of nearby or temporally correlated groups can make errors unreliable. Treat such results as sensitivity checks.
* Malformed input raises `std::invalid_argument`. Unsupported pressure intervals, exceeded survey limits and aliased gradients raise `std::domain_error`. [Tests](tests/check_moisture.cpp) cover polynomial moments, wind reversal, polar frame rotation, an exact spherical octant integral, a synthetic space–time design, aliasing, pressure refinement and grouped holdouts.

## Scientific context

[Bony and Stevens (2019)](https://journals.ametsoc.org/doi/full/10.1175/JAS-D-18-0141.1) compare boundary integrals and regression for divergence from dropsondes. [Dorff et al. (2024)](https://acp.copernicus.org/articles/24/8771/2024/acp-24-8771-2024.html) analyze observability with synthetic Arctic soundings. Their [2025 field study](https://acp.copernicus.org/articles/25/8329/2025/) combines dropsondes with remote sensing for multiple budget components. These studies motivate retaining drift, acquisition time and alternative sampling designs.

The [2025 atmospheric river reconnaissance program description](https://journals.ametsoc.org/view/journals/bams/106/11/BAMS-D-24-0160.1.xml) discusses observations targeted to weather systems and the usual surface-to-300-hPa IVT calculation. [Ralph et al. (2019)](https://pubs.usgs.gov/publication/70202024) use both intensity and duration in their atmospheric river scale. A single elevated transport value, especially in a truncated pressure slab, cannot establish event geometry, duration or impacts. The [2026 GFSv16 data-impact study](https://agupubs.onlinelibrary.wiley.com/doi/10.1029/2025JD044818) addresses a separate question about assimilating observations into forecasts. Demonstrating forecast value requires independent forecast experiments beyond the retrospective validation here.
