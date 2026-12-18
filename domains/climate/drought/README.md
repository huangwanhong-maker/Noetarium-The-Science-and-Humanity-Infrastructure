# Precipitation deficits and atmospheric water demand

Two complementary calculations answer different questions. The standardized precipitation index (SPI) locates a rainfall accumulation in its historical distribution for that season. The climatic water balance subtracts reference grass evapotranspiration from precipitation. With equal precipitation, a warmer or drier atmosphere can change the balance while leaving SPI unchanged. Use `climate::drought` for both C++20 headers.

## Estimate daily reference evapotranspiration

[evapotranspiration.hpp](include/climate/drought/evapotranspiration.hpp) follows the daily grass-reference calculation in [FAO Irrigation and Drainage Paper 56, chapter 3](https://www.fao.org/4/X0490e/x0490e07.htm) and [chapter 4](https://www.fao.org/4/X0490e/x0490e08.htm).

```cpp
#include <climate/drought/evapotranspiration.hpp>
#include <chrono>
#include <iostream>

int main() {
  using namespace std::chrono;
  using namespace climate::drought;
  const auto date = 2001y/July/6;
  const auto sun = solar_day(date, 50.8);
  const double incoming = solar_from_sunshine(sun, 9.25);
  const auto grass = fao56({date,50.8,100.,21.5,12.3,84.,63.,10./3.6,10.,incoming});
  std::cout << grass.net_mj_m2 << " MJ/m² and " << grass.et0_mm << " mm/day\n";
}
```

The arguments to `fao56` are Gregorian date, latitude in degrees north, elevation in metres, daily maximum and minimum temperature in °C, maximum and minimum relative humidity in percent, wind speed in m/s, measurement height in metres and incoming solar energy in MJ/m² for the day. Use a measured daily solar total when available. The optional Ångström estimate uses observed bright sunshine hours, calculated day length and local coefficients, default 0.25 and 0.50.

For daily soil heat flux zero, net radiation $R_n$ in MJ/m², two-metre wind $u_2$ in m/s and vapour pressure deficit $D$ in kPa, the calculation is

$$
ET_0 = \frac{0.408 \Delta R_n+\gamma \frac{900}{T+273}u_2D}
{\Delta+\gamma(1+0.34u_2)}.
$$

The code computes pressure and the psychrometric constant $\gamma$ from elevation, the saturation pressure slope $\Delta$ at mean temperature and the mean saturation pressure from the two daily extrema. Vapour pressure uses paired temperature and humidity extrema. Net shortwave uses albedo 0.23. Daily outgoing longwave uses the fourth powers of the two absolute temperatures and the FAO humidity and cloud factors. `radiative_mm` and `aerodynamic_mm` separate the contributions.

The FAO example at Uccle on day 187 gives 3.88 mm/day, reproduced here to 0.001 mm/day without intermediate rounding. The year in the code only fixes the ordinal day. [The tests](tests/check_drought.cpp) also check FAO example 8 in the southern hemisphere, daylight, radiation components, the wind profile, saturated air and polar conditions.

- `solar_day` uses the 365-day empirical cycle with the actual Gregorian day number, limiting the sunset angle to handle polar night and continuous daylight. The daily cloud estimate requires positive clear-sky radiation.
- `limited_solar_ratio` reports when the incoming to clear-sky ratio was capped at one in the longwave term. `atypical_longwave` flags a negative empirical humidity or cloud factor. Investigate the inputs and local parameterization before using such a day. The output retains the signed estimate.
- Input guards cover −90 to 70 °C, −500 to 9,000 m elevation and 1 to 100 m wind measurement height. They only check a numerical input envelope. The method assumes near-surface measurements over a short, well-watered reference crop. Urban canyons and heterogeneous land covers require local evaluation. Actual plant water use, soil moisture, irrigation and runoff require their own models.

## Aggregate fluxes and fit SPI

[drought.hpp](include/climate/drought/drought.hpp) accepts chronological `Flux{date, precipitation_mm, et0_mm}` or directly `Month{year_month, precipitation_mm}`. Both precipitation and evapotranspiration use daily totals in the flux series. `monthly_balance` sums complete calendar months and returns `rain`, `et0_mm`, `balance_mm` and the two valid-day counts. An incomplete field is unavailable. Missing evapotranspiration leaves the rainfall series usable. The balance is $P-ET_0$ in mm. A negative balance indicates atmospheric demand exceeding precipitation.

```cpp
#include <climate/drought/drought.hpp>
#include <chrono>
#include <iostream>
#include <vector>

int main() {
  using namespace std::chrono;
  using namespace climate::drought;
  std::vector<Month> rain;
  for (int i = 0; i < 42*12; ++i)
    rain.push_back({1980y/January + months{i}, double((17*i + (i/12)*(i/12))%59)});
  const auto index = spi(rain, 3, 1980, 2019);
  std::cout << index.series.back().spi << "  " << events(index.series).size() << '\n';
}
```

`spi` fills omitted months with NaN, forms complete rolling accumulations at the requested scale, and fits a separate distribution per ending calendar month. Both endpoints of each calibration window must fall inside the reference period. With a 40-year baseline and a three-month scale, January and February each have at most 39 calibration totals. The default minimum is 30 totals per ending month, including zeros, with at least two positive totals. The [WMO SPI guide](https://www.droughtmanagement.info/literature/WMO_standardized_precipitation_index_user_guide_en_2012.pdf) discusses record length, scale selection and limitations. Inspect the fit diagnostics and positive counts before trusting sparse tails.

For positive totals, the gamma shape $a$ solves $\log a-\psi(a)=\log \bar x-\overline{\log x}$ and the scale is $\bar x/a$. `fit` reports the zero mass $q$, positive and total sample counts and `FitStatus`. An insufficient sample or a shape outside the solver range $10^{-4}<a<10^4$ gives an unavailable standardized value. The implementation uses Calx's digamma and incomplete gamma functions and Tyche's normal quantiles.

For a positive accumulation $x$, the transformed probability is $q+(1-q)F_\Gamma(x)$. The default places the zero atom at $q/2$. Use `ZeroRule::upper` to assign $q$ instead. The normal score uses the smaller tail with a probability floor of $10^{-12}$, configurable through `standardized`. Zero-mass conventions and distribution fit can materially affect dry-climate results. See [Stagge et al. on candidate distributions](https://doi.org/10.1002/joc.4267) and the [Copernicus drought indicator](https://drought.emergency.copernicus.eu/data/factsheets/factsheet_spi.pdf).

`events` keeps consecutive negative SPI runs whose minimum reaches the supplied negative trigger, default −1. Each event reports its first and last month, duration, first minimum, peak month and cumulative severity $\sum(-SPI)$. Missing months split runs. Adjacency to missing values or a series endpoint sets the corresponding censoring flag. The accumulated deficit is in standardized index-months.

Run `check_climate_drought` for the FAO examples, masks, season-specific calibration, zero totals and censored runs. [The independent SciPy script](tests/reference.py) computes the synthetic gamma fits, normal scores and three-month results. The [ERA5 drought products](https://www.ecmwf.int/en/forecasts/datasets/monthly-drought-indices-1940-present-derived-era5-reanalysis) also provide standardized water-balance indicators. This module reports raw climatic balance and precipitation-only SPI. A standardized balance would require a distribution for signed accumulations and independent calibration.
