#include "common.hpp"
#include <economics/equilibrium/pressure.hpp>

namespace {
void attribution(Suite& s) {
  const auto b = economy();
  const auto y = simulate(b, disruption(b));
  const auto use = Rectangular::from_rows({{60, 10}, {50, 20}});
  const auto tech = Rectangular::from_rows({{.8, 1}, {1, 1.1}});
  const auto p = pressure(b, y.output_hat, use, tech);
  s.check("unchanged physical units", p.baseline - 140, 0);
  s.check("origin total", p.scenario - 124.91149898904317, 1e-8);
  s.check("permutations scale", p.scale + 4.48071756213422, 1e-8);
  s.check("permutations geography", p.geography + .12163147637579, 1e-8);
  s.check("permutations sector mix", p.sectors + 1.4061288011353, 1e-8);
  s.check("permutations technique", p.technique + 9.08002317131153, 1e-8);
  s.check("additive attribution", p.baseline + p.scale + p.geography + p.sectors + p.technique - p.scenario, 1e-12);
  s.check("mapped cell uses real quantity", p.after(0, 0) - 60 * y.output_hat(0, 0) * .8, 1e-12);
  auto scaled = b;
  for (auto& m : scaled.purchases)
    for (double& x : m.a)
      x *= 1e-6;
  const auto scaled_p = pressure(scaled, y.output_hat, use, tech);
  s.check("addends invariant to currency units",
          std::abs(scaled_p.scale - p.scale) + std::abs(scaled_p.geography - p.geography) +
              std::abs(scaled_p.sectors - p.sectors) + std::abs(scaled_p.technique - p.technique),
          1e-11);

  const auto neutral = Rectangular::from_rows({{1, 1}, {1, 1}});
  auto twice = neutral;
  for (auto& v : twice.a)
    v = 2;
  const auto scale = pressure(b, twice, use, neutral);
  s.check("pure scale effect", scale.scale - 140, 1e-12);
  s.check("no mix change", std::abs(scale.geography) + std::abs(scale.sectors) + std::abs(scale.technique), 1e-12);
  const auto tech_only = pressure(b, neutral, use, tech);
  s.check("isolated technique change", tech_only.technique + 10, 1e-12);
  s.check("unchanged economy", std::abs(tech_only.scale) + std::abs(tech_only.geography) + std::abs(tech_only.sectors),
          1e-12);
  const auto zero = pressure(b, neutral, use, Rectangular(2, 2));
  s.check("zero emission intensity", zero.scenario, 0);
  s.check("zero intensity phase out", zero.technique + 140, 1e-12);
  const auto absent = pressure(b, y.output_hat, Rectangular(2, 2), tech);
  s.check("zero initial inventory remains absent", absent.scenario, 0);
}

void isolation(Suite& s) {
  const auto b = pair_market();
  const auto one = Rectangular::from_rows({{1}, {1}});
  const auto use = Rectangular::from_rows({{2}, {4}});
  const auto change = Rectangular::from_rows({{1.5}, {.5}});
  const auto geo = pressure(b, change, use, one);
  s.check("isolated relocation", geo.geography + 1, 1e-13);
  s.check("relocation conserves gross output", geo.scale, 1e-13);
  Benchmark region{{Matrix(1), Matrix(1)}, {Matrix(1), Matrix(1)}, {Matrix(2)}, {3, 5}};
  region.purchases[0](0, 0) = region.purchases[1](0, 0) = 100;
  const auto mix = pressure(region, change.transpose(), use.transpose(), one.transpose());
  s.check("pure sector shift", mix.sectors + 1, 1e-13);
  s.check("one region has no geographic contribution", mix.geography, 1e-13);
  s.require("incompatible inventories", rejects([&] { pressure(b, one, use.transpose(), one); }));
  auto invalid = use;
  invalid(0, 0) = -1;
  s.require("negative pressure", rejects([&] { pressure(b, one, invalid, one); }));
  s.require("negative intensity", rejects([&] { pressure(b, one, use, invalid); }));
  invalid(0, 0) = nan_value;
  s.require("missing output", rejects([&] { pressure(b, invalid, use, one); }));
  invalid(0, 0) = std::numeric_limits<double>::max();
  s.require("inventory overflow", rejects<std::overflow_error>([&] { pressure(b, one, invalid, change); }));
}
} // namespace

int main() {
  Suite s;
  attribution(s);
  isolation(s);
  return s.done();
}
