#include <chemistry/aerosol/activation.hpp>
#include <chemistry/aerosol/uptake.hpp>
#include "test.hpp"

using namespace chemistry::aerosol;

namespace {
Parcel sample() {
  return {950,
          {1.2, 1320, .15},
          {{{2, .1, 90000}, 1300, .08, {.28, 4.2e-6, .05}},
           {{6, 2, 78000}, 1250, .17, {.24, 5e-6, .38}},
           {{12, 20, 64000}, 1200, .12, {.21, 5.8e-6, .8}},
           {{4, 300, 51000}, 1150, .04, {.18, 6e-6, .25}}},
          {0, 2, .4, .2}};
}
bool bounded(const Parcel& p) {
  for (std::size_t i = 0; i < p.compounds.size(); ++i)
    if (!(p.particle_ug_m3[i] >= 0 && p.particle_ug_m3[i] <= p.compounds[i].inventory.total_ug_m3)) return false;
  return true;
}
} // namespace

int main() {
  Suite s;
  auto initial = sample();
  auto dry = initial.dry();
  s.check("continuum correction", fuchs_sutugin(0, 1) - 1, 0);
  s.check("free molecular limit", fuchs_sutugin(1e12, .3) * 1e12 - .225, 1e-12);
  s.check("transition regime", fuchs_sutugin(1, .5) - 2. / (1 + .377 + 16. / 3), 1e-15);
  s.check("impermeable particle", fuchs_sutugin(1, 0), 0);
  s.check("empty mode sink", condensation_sink_s(100, 0, 290, {.2, 5e-6, .3}), 0);
  s.check("initial dry diameter", dry.diameter_nm - 182.35565050956416, 2e-12);
  std::vector<double> rates;
  for (const auto& c : initial.compounds)
    rates.push_back(condensation_sink_s(dry.diameter_nm, initial.number_cm3, 287, c.gas));
  s.check("independent radius and molecular speed calculation",
          max_difference(rates, std::array{.000177791547489, .001262441036059, .002485138293315, .001019215085421}),
          1e-15);
  auto velocity = std::sqrt(8 * R * 287 / (std::numbers::pi * .28));
  double ballistic = 950e6 * std::numbers::pi * std::pow(100e-9, 2) * velocity * .05 / 4;
  s.check("collision-limited sink", relative(condensation_sink_s(100, 950, 287, {.28, 5e6, .05}), ballistic), 1e-12);

  // Radau solves the coupled nonlinear equations directly in references.py.
  constexpr std::array cold_ref{1.06193070606005, 5.759877271385943, 8.219731309695524, .424483658354469};
  constexpr std::array warm_ref{.359325768427699, .580400561119196, .156500315163909, .00399746215071};
  auto loose = evolve(initial, 1800, 287, {1e-7, 1e-4});
  auto cold = evolve(initial, 1800, 287, {1e-9, 1e-6});
  auto diluted = cold.parcel.diluted(.3);
  auto warm = evolve(diluted, 2400, 304, {1e-9, 1e-6});
  double err = max_difference(cold.parcel.particle_ug_m3, cold_ref);
  s.check("cold growth against Radau", err, 3e-7);
  s.check("warm evaporation against Radau", max_difference(warm.parcel.particle_ug_m3, warm_ref), 4e-7);
  s.require("tighter error control improves solution", err < max_difference(loose.parcel.particle_ug_m3, cold_ref) / 50);
  s.require("adaptive integration exercised",
            cold.rejected > 0 && cold.extrapolated > 0 && cold.accepted > loose.accepted);
  s.require("particle and gas phases stay nonnegative", bounded(cold.parcel) && bounded(warm.parcel));
  s.check("final cold size", cold.parcel.dry().diameter_nm - 300.90895882402833, 1e-5);
  s.check("dilution preserves individual size", diluted.dry().diameter_nm - cold.parcel.dry().diameter_nm, 1e-12);
  s.check("dilution preserves composition", diluted.dry().kappa - cold.parcel.dry().kappa, 1e-15);
  s.check("dilution scales total inventory", diluted.compounds[2].inventory.total_ug_m3 - 3.6, 1e-14);
  s.check("warm size", warm.parcel.dry().diameter_nm - 197.3710870045916, 2e-5);
  auto cold_d = cold.parcel.dry(), warm_d = warm.parcel.dry();
  auto ccn = [&](DryMixture d) { return activated(std::array{Mode{1, d.diameter_nm, 1, d.kappa}}, .001).number_cm3; };
  s.require("same test supersaturation activates only the larger cold-grown particles",
            ccn(cold_d) == 1 && ccn(warm_d) == 0);
  auto eq = initial.equilibrium(287);
  s.require("low accommodation delays condensation", cold.parcel.particle_ug_m3.front() < .6 * eq.particle_ug_m3.front());
  auto equilibrated = initial;
  equilibrated.particle_ug_m3 = eq.particle_ug_m3;
  auto steady = evolve(equilibrated, 7200, 287);
  s.check("equilibrium is stationary", max_difference(steady.parcel.particle_ug_m3, eq.particle_ug_m3), 2e-13);
  auto relaxed = evolve(initial, 2e5, 287);
  s.check("kinetic limit recovers bulk equilibrium", max_difference(relaxed.parcel.particle_ug_m3, eq.particle_ug_m3),
          1e-5);
  auto monotone = evolve(initial, 1800, 287, {1e-8, 1e-5, 100000, false});
  s.require("positive two-half-step option", bounded(monotone.parcel) && monotone.extrapolated == 0);
  s.check("two-half-step solution converges", max_difference(monotone.parcel.particle_ug_m3, cold_ref), .01);
  auto blocked = initial;
  blocked.compounds[1].gas.accommodation = 0;
  auto exchanged = evolve(blocked, 1800, 287);
  s.check("zero accommodation freezes one component", exchanged.parcel.particle_ug_m3[1] - 2, 0);
  s.require("other compounds still exchange", exchanged.parcel.particle_ug_m3[0] > 0);
  std::reverse(initial.compounds.begin(), initial.compounds.end());
  std::reverse(initial.particle_ug_m3.begin(), initial.particle_ug_m3.end());
  auto permuted = evolve(initial, 1800, 287, {1e-9, 1e-6});
  std::reverse(permuted.parcel.particle_ug_m3.begin(), permuted.parcel.particle_ug_m3.end());
  s.check("order-independent simultaneous update",
          max_difference(permuted.parcel.particle_ug_m3, cold.parcel.particle_ug_m3), 1e-10);
  auto noop = evolve(initial, 0.);
  s.require("zero time is identity", noop.accepted == 0 && noop.parcel.particle_ug_m3 == initial.particle_ug_m3);
  s.require("reject invalid alpha", rejects([] { fuchs_sutugin(1, 1.1); }));
  s.require("reject invalid diffusivity", rejects([] { condensation_sink_s(100, 5, 300, {.2, -1, .1}); }));
  s.require("reject negative duration", rejects([] { evolve(sample(), -1); }));
  s.require("reject invalid tolerance", rejects([] { evolve(sample(), 1, 288, {0., 1e-5}); }));
  s.require("reject impossible inventory", rejects([] {
              auto p = sample();
              p.particle_ug_m3[2] = 13;
              evolve(p, 3);
            }));
  s.require("reject empty kinetic seed", rejects([] {
              auto p = sample();
              p.seed.mass_ug_m3 = 0;
              evolve(p, 3);
            }));
  s.require("reject invalid retained fraction", rejects([] { sample().diluted(0); }));
  s.require("reject size mismatch", rejects([] {
              auto p = sample();
              p.compounds.pop_back();
              p.dry();
            }));
  s.require("reject step budget exhaustion",
            rejects<std::runtime_error>([] { evolve(sample(), 1800, 287, {1e-12, 1e-9, 1}); }));
  return s.done();
}
