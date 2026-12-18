#include <chemistry/aerosol/partition.hpp>
#include "test.hpp"

using namespace chemistry::aerosol;

int main() {
  Suite s;
  constexpr double ref = 298.15;
  std::array<Vapour, 1> single{{{4., 2., 75000.}}};
  auto alone = partition(single, 0);
  s.check("unseeded single-bin mass above threshold", alone.mass_ug_m3 - 2, 1e-15);
  s.check("excess inventory is fully partitioned", alone.sensitivity->d_mass_d_total[0] - 1, 3e-15);
  s.check("single-bin thermal derivative", alone.sensitivity->d_mass_d_K + 2 * (75000 / R / ref - 1) / ref, 1e-15);
  auto seeded = partition(single, 1);
  s.check("positive quadratic root with seed", seeded.mass_ug_m3 - (3 + std::sqrt(17.)) / 2, 2e-15);
  s.check("ideal gas conversion for constant vapour pressure", saturation_ug_m3({1., 20., 0.}, 350., 280.) - 16., 2e-14);
  s.check("reference C* preserved", saturation_ug_m3(single[0], ref) - 2, 0);
  single[0].total_ug_m3 = 1.5;
  auto below = partition(single, 0);
  s.check("below onset all gas", below.gas_ug_m3[0] - 1.5, 0);
  s.check("below onset mass derivative", below.sensitivity->d_mass_d_total[0], 0);
  single[0].total_ug_m3 = 2.;
  s.require("onset has no two-sided sensitivity", !partition(single, 0).sensitivity);
  single[0].total_ug_m3 = std::nextafter(2., 3.);
  s.check("one ulp above onset", partition(single, 0).mass_ug_m3 - (single[0].total_ug_m3 - 2), 1e-30);
  std::array<Vapour, 2> jointly{{{1.5, 2., 0}, {.75, 2., 0}}};
  s.check("co-condensation below individual thresholds", partition(jointly, 0).mass_ug_m3 - .25, 2e-15);
  s.check("empty inventory leaves seed", partition({}, 2.).mass_ug_m3 - 2, 0);
  std::array<Vapour, 3> low_star{{{.3, 0, 0}, {.5, 1e-28, 0}, {.1, 1e28, 0}}};
  auto extreme = partition(low_star, 0);
  s.check("nonvolatile material supplies absorbing phase", extreme.particle_ug_m3[0] - .3, 0);
  s.check("low volatility, finite gas at trace abundance", relative(extreme.gas_ug_m3[1], 6.25e-29), 1e-14);
  s.check("high volatility, finite condensed trace", relative(extreme.particle_ug_m3[2], 8e-30), 1e-14);
  single[0] = {1., 1., 0.};
  s.check("seed infinitesimally above phase threshold", relative(partition(single, 1e-40).mass_ug_m3, 1e-20), 2e-14);
  std::array<Vapour, 4> vapours{{{2, .1, 90000}, {6, 2, 78000}, {12, 20, 64000}, {4, 300, 51000}}};
  auto cold = partition(vapours, 1.2, 287);
  // Independent nonlinear vector solve in references.py.
  s.check("four-bin equilibrium",
          max_difference(cold.particle_ug_m3,
                         std::array{1.997165527238978, 5.801259849782774, 8.411434097420688, .452204713655847}),
          2e-13);
  s.check("temperature-dependent C*",
          max_difference(cold.saturation_ug_m3,
                         std::array{.02535069512579644, .6119204124368459, 7.620483469608121, 140.1377411982059}),
          2e-12);

  double temp_error = 0, mass_error = 0, phase_error = 0, slope_error = 0, inventory_error = 0;
  bool cooling = true, positive = true;
  double last = 1e10;
  for (double t : {255., 273., 287., 305., 315., 340.}) {
    auto r = partition(vapours, 1.2, t);
    double plus = partition(vapours, 1.2, t + 1e-4).mass_ug_m3;
    double minus = partition(vapours, 1.2, t - 1e-4).mass_ug_m3;
    temp_error = std::max(temp_error, std::abs((plus - minus) / 2e-4 - r.sensitivity->d_mass_d_K));
    mass_error = std::max(mass_error,
                          std::abs(std::accumulate(r.particle_ug_m3.begin(), r.particle_ug_m3.end(), 1.2) - r.mass_ug_m3));
    cooling &= r.mass_ug_m3 < last;
    last = r.mass_ug_m3;
    for (std::size_t i = 0; i < vapours.size(); ++i) {
      double p = r.particle_ug_m3[i], g = r.gas_ug_m3[i];
      positive &= p >= 0 && g >= 0;
      inventory_error = std::max(inventory_error, std::abs(p + g - vapours[i].total_ug_m3));
      phase_error = std::max(phase_error, relative(g, p * r.saturation_ug_m3[i] / r.mass_ug_m3));
      auto a = vapours, b = vapours;
      a[i].total_ug_m3 += 1e-4;
      b[i].total_ug_m3 -= 1e-4;
      double slope = (partition(a, 1.2, t).mass_ug_m3 - partition(b, 1.2, t).mass_ug_m3) / 2e-4;
      slope_error = std::max(slope_error, std::abs(slope - r.sensitivity->d_mass_d_total[i]));
    }
  }
  s.check("each inventory closes", inventory_error, 1e-14);
  s.check("absorbing phase mass closes", mass_error, 1e-14);
  s.check("partition law holds for every bin", phase_error, 2e-15);
  s.check("temperature sensitivity via central differences", temp_error, 1e-8);
  s.check("inventory sensitivity via central differences", slope_error, 1e-8);
  s.require("colder air favors condensation for these enthalpies", cooling);
  s.require("nonnegative phases", positive);
  auto split = std::vector<Vapour>(vapours.begin(), vapours.end());
  split[1].total_ug_m3 = 1.;
  split.push_back({5., 2., 78000});
  std::reverse(split.begin(), split.end());
  auto divided = partition(split, 1.2, 287);
  s.check("split and reorder identical volatility species", divided.mass_ug_m3 - cold.mass_ug_m3, 1e-13);
  for (auto& v : split)
    v.total_ug_m3 *= .3;
  auto warm = partition(split, .36, 304);
  s.check("dilution and warming equilibrium", warm.mass_ug_m3 - 1.6374040123665439, 5e-13);
  s.require("dilution induces evaporation", partition(split, .36, 287).mass_ug_m3 < .3 * cold.mass_ug_m3);
  s.require("reject negative vapour mass", rejects([] { partition(std::array{Vapour{-1., 1., 0.}}, 0.); }));
  s.require("reject negative C*", rejects([] { saturation_ug_m3({1., -1., 0.}, 300.); }));
  s.require("reject invalid enthalpy", rejects([] { saturation_ug_m3({1., 1., nan_input}, 300.); }));
  s.require("reject invalid seed", rejects([] { partition({}, nan_input); }));
  s.require("reject zero reference temperature", rejects([] { partition({}, 1., 300., 0.); }));
  s.require("signal underflow instead of a nonvolatile bin",
            rejects<std::underflow_error>([] { saturation_ug_m3({1., 1., 1e7}, 200.); }));
  return s.done();
}
