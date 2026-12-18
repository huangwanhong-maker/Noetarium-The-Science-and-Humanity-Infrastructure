#include <chemistry/aerosol/sections.hpp>
#include "test.hpp"

using namespace chemistry::aerosol;

namespace {
SectionalParcel example(double tension = .035) {
  return {{{{2, .45, 75000}, 1280, .1, {.21, 5e-6, .35}}, {{4, 40, 50000}, 1200, .08, {.18, 6e-6, .9}}},
          {{4000, {.02, 1400, .05}, {.01, 0}}, {600, {.80, 1500, .3}, {.2, .2}}, {30, {.70, 1000, .01}, {.1, .05}}},
          tension};
}

std::vector<double> masses(const SectionalParcel& p) {
  auto m = p.gas_ug_m3();
  for (const auto& b : p.sections)
    m.insert(m.end(), b.particle_ug_m3.begin(), b.particle_ug_m3.end());
  return m;
}
} // namespace

int main() {
  Suite s;
  // Six independent equations with gas eliminated, see references.py.
  constexpr std::array curved_ref{.320097421360428,  3.691582347485487, .159956214923033, .014676224199098,
                                  1.128868316997511, .18556958392207,   .391078046719028, .108171844393345};
  constexpr std::array flat_ref{.288900656944556,  3.673593845503167, .242617275870611, .026584754637646,
                                1.092055661693893, .191209364151449,  .376426405490939, .108612035707738};
  auto curved = evolve(example(), 3600).parcel;
  auto flat = evolve(example(0), 3600).parcel;
  auto fine = evolve(example(), 3600, 298.15, {1e-9, 1e-6}).parcel;
  s.check("shared reservoir with Kelvin term, Radau", max_difference(masses(curved), curved_ref), 2e-7);
  s.check("shared reservoir flat interface, Radau", max_difference(masses(flat), flat_ref), 3e-7);
  s.check("tighter local tolerance, Radau", max_difference(masses(fine), curved_ref), 2e-8);
  auto modes = curved.dry_modes();
  s.check("small-mode growth with curvature", modes[0].median_nm - 41.66459646089644, 5e-6);
  s.check("large-mode growth with curvature", modes[2].median_nm - 411.6426367108767, 8e-6);
  s.require("curvature suppresses condensation into smallest mode", modes[0].median_nm < flat.dry_modes()[0].median_nm);
  s.require("larger mode gains redistributed vapour", modes[2].median_nm > flat.dry_modes()[2].median_nm);
  s.check("CCN at 1.2 percent with curvature", activated(modes, .012).number_cm3 - 630, 0);
  s.check("CCN at 1.2 percent with flat organics", activated(flat.dry_modes(), .012).number_cm3 - 4630, 0);
  auto reordered = example();
  std::reverse(reordered.sections.begin(), reordered.sections.end());
  auto permuted = evolve(reordered, 3600).parcel;
  std::reverse(permuted.sections.begin(), permuted.sections.end());
  s.check("section order invariance", max_difference(masses(curved), masses(permuted)), 2e-12);
  auto resumed = evolve(evolve(example(), 1200).parcel, 2400).parcel;
  s.check("restart on shared inventories", max_difference(masses(curved), masses(resumed)), 5e-7);

  auto single = example(0);
  single.sections = {single.sections[1]};
  Parcel one{600, single.sections[0].seed, single.compounds, {.2, .2}};
  auto implicit = evolve(one, 800).parcel;
  auto linear = evolve(single, 800).parcel;
  s.check("one-section limit versus nonlinear implicit solver",
          max_difference(implicit.particle_ug_m3, linear.sections[0].particle_ug_m3), 1e-5);
  auto eq = one.equilibrium();
  single.sections[0].particle_ug_m3 = eq.particle_ug_m3;
  auto fixed = evolve(single, 3600).parcel;
  s.check("one-section equilibrium is stationary", max_difference(fixed.gas_ug_m3(), eq.gas_ug_m3), 2e-14);
  auto split = example(0);
  split.sections = {Section{300, {.4, 1500, .3}, {.1, .1}}, Section{300, {.4, 1500, .3}, {.1, .1}}};
  auto twin = evolve(split, 800).parcel;
  s.check("splitting identical populations leaves gas unchanged", max_difference(twin.gas_ug_m3(), linear.gas_ug_m3()),
          1e-6);
  s.check("identical populations evolve symmetrically",
          max_difference(twin.sections[0].particle_ug_m3, twin.sections[1].particle_ug_m3), 1e-12);
  // One nonvolatile tracer of negligible volume leaves the collision
  // rates fixed. Its gas decays exponentially at the sum of the rates.
  SectionalParcel trace{{{{1., 0, 0}, 1e25, .1, {.21, 5e-6, .35}}},
                        {{4000, {.02, 1400, .05}, {0}}, {600, {.80, 1500, .3}, {0}}, {30, {.70, 1000, .01}, {0}}}};
  double sum = 0;
  std::vector<double> rates;
  for (auto mode : trace.dry_modes()) {
    rates.push_back(condensation_sink_s(mode.median_nm, mode.number_cm3, 298.15, trace.compounds[0].gas));
    sum += rates.back();
  }
  auto tracer = evolve(trace, 600, 298.15, {1e-10, 1e-7}).parcel;
  double remain = std::exp(-sum * 600);
  s.check("competing exponential sinks", tracer.gas_ug_m3()[0] - remain, 1e-7);
  double largest = 0;
  for (std::size_t i = 0; i < rates.size(); ++i)
    largest = std::max(largest, std::abs(tracer.sections[i].particle_ug_m3[0] - (1 - remain) * rates[i] / sum));
  s.check("tracer divided by collection rate", largest, 1e-7);
  auto frozen = example();
  frozen.compounds[1].gas.accommodation = 0;
  auto exchanged = evolve(frozen, 300).parcel;
  s.check("blocked reservoir stays fixed", exchanged.gas_ug_m3()[1] - frozen.gas_ug_m3()[1], 0);
  for (auto& c : trace.compounds)
    c.inventory.total_ug_m3 = 0;
  auto empty = evolve(trace, 100);
  s.require("zero inventory remains zero", empty.parcel.gas_ug_m3()[0] == 0 && empty.accepted == 1);
  s.require("reject conflicting global total", rejects([] {
              auto p = example();
              p.compounds[0].inventory.total_ug_m3 = .3;
              evolve(p, 1);
            }));
  s.require("reject missing section", rejects([] {
              auto p = example();
              p.sections.clear();
              evolve(p, 1);
            }));
  s.require("reject incorrect mass dimensions", rejects([] {
              auto p = example();
              p.sections[2].particle_ug_m3.clear();
              evolve(p, 1);
            }));
  s.require("reject empty seed", rejects([] {
              auto p = example();
              p.sections[1].seed.mass_ug_m3 = 0;
              evolve(p, 1);
            }));
  s.require("reject negative organic surface tension", rejects([] { evolve(example(-.035), 1); }));
  return s.done();
}
