#include "test.hpp"
#include <random>
#include <chemistry/alloys/equilibrium.hpp>

int main() {
  Suite s;
  Real t = 450, rt = R * t;
  Section ideal({Solution{{10}, {-25}, {}}}, t);
  auto p = ideal.support(-35 + rt * std::log(3.L));
  s.check("inverted ideal composition", p.contacts[0].x - .75L, 2e-14);
  s.check("ideal grand potential", p.intercept - 10 - rt * std::log(.25L), 2e-10);
  p = ideal.support(-35 - 30 * rt);
  s.check("log odds in the dilute regime", p.contacts[0].x * (1 + std::exp(30.L)) - 1, 1e-12);
  p = ideal.support(80 * rt);
  s.require("pure limit flags unresolved solubility", p.contacts[0].trace_limit && !p.contacts[0].state.derivatives);
  auto end = equilibrium(ideal, 0);
  s.require("endpoint has no unique dual slope", !end.slope);
  s.check("endpoint G", end.extremes[0].average.gibbs - 10, 1e-14);
  auto homogeneous = equilibrium(ideal, .329L);
  s.check("interior tangent", *homogeneous.slope + 35 - rt * std::log(.329L / .671L), 1e-10);
  s.require("regular homogeneous response", response(homogeneous).has_value());

  Solution regular{{}, {}, {{rt * std::log(9.L) / .8L}}};
  Section split({regular}, t);
  auto state = equilibrium(split, .3L);
  if (s.require("nonconvex homogeneous phase splits",
                state.extremes.size() == 1 && state.extremes[0].portions.size() == 2)) {
    auto& mix = state.extremes[0];
    s.check("exact lower binodal", mix.portions[0].contact.x - .1L, 2e-12);
    s.check("exact upper binodal", mix.portions[1].contact.x - .9L, 2e-12);
    s.check("lever rule", mix.portions[1].fraction - .25L, 2e-12);
    s.check("common tangent", state.slope.value(), 1e-9);
    s.check("dual closure", mix.gap, 2e-9);
    s.require("driving force for separation", evaluate(regular, t, .3L).energy.gibbs > mix.average.gibbs);
  }
  s.require("binodal endpoint lacks smooth response", !response(equilibrium(split, .1L)));
  auto critical = equilibrium(Section({Solution{{}, {}, {{2 * rt}}}}, t), .5L);
  s.require("critical response withheld", !response(critical));

  Model lines{Compound{.1L, {2}}, Compound{.6L, {-8}}, Compound{.9L, {1}}, Compound{.7L, {11}}};
  auto stoich = equilibrium(Section(lines, t), .7L);
  s.check("fixed compounds displace a higher phase", stoich.lower_bound + 5, 1e-10);
  s.check("slope of a faceted hull", *stoich.slope - 30, 1e-10);
  s.check("fraction of right compound", stoich.extremes[0].portions.back().fraction - 1.L / 3, 1e-12);
  s.check("exposed vertex", equilibrium(Section(lines, t), .6L).lower_bound + 8, 1e-12);
  s.check("restricted hull endpoint", equilibrium(Section(lines, t), .1L).lower_bound - 2, 1e-12);
  s.require("one-compound model", !equilibrium(Section({lines[0]}, t), .1L).slope);
  s.require("identical ties give distinct extremes",
            equilibrium(Section({lines[0], lines[0]}, t), .1L).extremes.size() == 2);

  // Adding a common affine reference to every phase shifts G and mu
  // without changing equilibrium compositions or phase fractions.
  Solution complex{{1100, 3}, {-600, -2}, {{9000}, {}, {-10000}, {}, {45000}}};
  Compound fixed{.58L, {-2060}};
  Model phases{complex, fixed};
  Section origin(phases, 400);
  complex.a.h += 20000;
  complex.b.h += 20600;
  fixed.value.h += 20000 + 600 * fixed.x;
  Section shifted({complex, fixed}, 400);
  Real gap = 0, imbalance = 0, translation = 0, slope = 0, violation = 0;
  bool aligned = true;
  for (Index k = 1; k < 64; ++k) {
    Real x = k / 64.L;
    auto e = equilibrium(origin, x), f = equilibrium(shifted, x);
    auto& a = e.extremes[0];
    auto& b = f.extremes[0];
    gap = std::max(gap, std::abs(a.gap));
    translation = std::max(translation, std::abs(e.lower_bound + 20000 + 600 * x - f.lower_bound));
    slope = std::max(slope, std::abs(*f.slope - *e.slope - 600));
    Real total = 0, feed = 0;
    aligned &= a.portions.size() == b.portions.size();
    for (Index j = 0; j < a.portions.size(); ++j) {
      auto z = a.portions[j];
      feed += z.fraction * z.contact.x;
      total += z.fraction;
      if (j < b.portions.size())
        aligned &=
            z.contact.phase == b.portions[j].contact.phase && std::abs(z.fraction - b.portions[j].fraction) < 1e-10L;
    }
    imbalance = std::max({imbalance, std::abs(feed - x), std::abs(total - 1)});
    for (Index j = 0; j <= 400; ++j) {
      auto y = j / 400.L;
      violation = std::max(violation, e.lower_bound + (y - x) * (*e.slope) - origin.point(0, y).state.energy.gibbs);
    }
  }
  s.check("maximum grid support violation", violation, 2e-8);
  s.check("maximum Gibbs gap", gap, 2e-8);
  s.check("mass conservation", imbalance, 2e-13);
  s.check("affine shift in G", translation, 2e-8);
  s.check("affine shift in slope", slope, 2e-8);
  s.require("reference-independent lever fractions", aligned);
  rejects<std::domain_error>(s, "outside hull", [&] { equilibrium(Section(lines, t), .95L); });
  rejects(s, "empty phase set", [&] { Section({}, t); });
  rejects(s, "too many phases", [&] { Section(Model(65, lines[0]), t); });
  rejects(s, "negative feed", [&] { equilibrium(ideal, -.1L); });
  rejects(s, "nonfinite slope", [&] { ideal.support(nan_real); });
  rejects<std::out_of_range>(s, "unknown phase", [&] { ideal.support(10, 2); });
  rejects<std::domain_error>(s, "sub-resolution interior feed",
                             [&] { equilibrium(ideal, std::numeric_limits<Real>::epsilon()); });
  // Deterministic sampling stress test. Each supporting line must lie
  // below every phase at compositions chosen independently of the solver.
  std::mt19937_64 generator{0xAC3F84164ULL};
  auto draw = [&]() { return 2 * static_cast<Real>(generator()) / generator.max() - 1; };
  Real miss = 0, closure = 0;
  bool ordered = true;
  for (int sample = 0; sample < 72; ++sample) {
    Model set;
    Real temperature = 700 + 550 * draw();
    Real feed = .5L + .499999L * draw();
    for (int j = 0; j < 3; ++j) {
      Solution z{{draw() * 10000, draw() * 12}, {draw() * 10000, draw() * 12}, {}};
      for (int k = 0; k < 7; ++k)
        z.interaction.push_back({draw() * 21000, draw() * 18});
      set.push_back(z);
    }
    for (int j = 0; j < 2; ++j)
      set.push_back(Compound{.5L + .5L * draw(), {draw() * 10000}});
    Section section(set, temperature);
    auto eq = equilibrium(section, feed);
    auto mu = *eq.slope;
    ordered &= section.support(mu - 10).contacts.front().x <= feed + 1.e-10L &&
               section.support(mu + 10).contacts.back().x >= feed - 1.e-10L;
    for (auto& mix : eq.extremes) {
      Real sum = 0;
      for (auto& p : mix.portions)
        sum += p.contact.x * p.fraction;
      closure = std::max(closure, std::abs(sum - feed));
    }
    for (int j = 0; j < 300; ++j)
      for (int k = 0; k < 3; ++k) {
        auto y = (draw() + 1) / 2;
        auto point = section.point(k, y);
        miss = std::max(miss, eq.lower_bound + mu * (y - feed) - point.state.energy.gibbs);
      }
    for (int k = 3; k < 5; ++k) {
      auto y = std::get<Compound>(set[k]).x;
      auto point = section.point(k, y);
      miss = std::max(miss, eq.lower_bound + mu * (y - feed) - point.state.energy.gibbs);
    }
  }
  s.require("monotone support around generated feeds", ordered);
  s.check("global support in generated models", miss, 1e-7);
  s.check("mass balance in generated models", closure, 2e-13);
  return s.done();
}
