#include "test.hpp"
#include <chemistry/alloys/support.hpp>

int main() {
  Suite s;
  auto c = fusion(470, 8700, -4.5L);
  auto m = thermal(c, 470);
  s.check("pure phase crossing", m.gibbs, 2e-11);
  s.check("heat of melting", m.enthalpy - 8700, 2e-11);
  s.check("fusion entropy", m.entropy - 8700.L / 470, 2e-13);
  s.check("reference entropy", thermal(c, standard_K).entropy - c.s, 1e-14);
  s.check("mass to atomic mole fraction", mole_fraction(.4L, 3, 2) - .5L, 2e-15);
  s.check("pure end member", mole_fraction(1, 3, 2) - 1, 0);

  Solution z{{3000, 20, 14}, {-300, 12, 29}, {{14230, 2, -2}, {6000, -5, 1}, {-3000, 3, 2}, {2100}, {550}, {310}, {420}}};
  constexpr Real x = .36L, t = 470, dx = 2e-6L, dt = 2e-3L;
  auto at = evaluate(z, t, x);
  auto p = at.energy;
  auto d = *at.derivatives;
  auto tx = evaluate(z, t + dt, x), ty = evaluate(z, t - dt, x);
  auto hi = evaluate(z, t, x + dx), lo = evaluate(z, t, x - dx);
  s.check("G = H - TS", p.gibbs - p.enthalpy + t * p.entropy, 1e-11);
  s.check("Euler relation", std::lerp(d.mu_a, d.mu_b, x) - p.gibbs, 1e-11);
  s.check("slope equals chemical potential difference", d.mu_b - d.mu_a - d.slope, 1e-11);
  s.check("entropy from dG/dT", (tx.energy.gibbs - ty.energy.gibbs) / (2 * dt) + p.entropy, 1e-8);
  s.check("heat capacity from dH/dT", (tx.energy.enthalpy - ty.energy.enthalpy) / (2 * dt) - p.heat_capacity, 1e-8);
  s.check("heat capacity from T dS/dT", t * (tx.energy.entropy - ty.energy.entropy) / (2 * dt) - p.heat_capacity, 1e-8);
  s.check("composition derivative", (hi.energy.gibbs - lo.energy.gibbs) / (2 * dx) - d.slope, 2e-5);
  s.check("composition curvature", (hi.derivatives->slope - lo.derivatives->slope) / (2 * dx) - d.curvature, 2e-5);
  s.check("enthalpy derivative", (hi.energy.enthalpy - lo.energy.enthalpy) / (2 * dx) - d.enthalpy_slope, 2e-5);
  s.check("Maxwell relation", (tx.derivatives->slope - ty.derivatives->slope) / (2 * dt) + d.entropy_slope, 1e-8);
  s.require("pure log limit", !evaluate(z, t, 0).derivatives && !evaluate(z, t, 1).derivatives);
  s.check("pure limit energy", evaluate(z, t, 0).energy.gibbs - thermal(z.a, t).gibbs, 1e-11);

  // Relabeling components flips every odd interaction term.
  auto reflected = z;
  std::swap(reflected.a, reflected.b);
  for (Index j = 1; j < reflected.interaction.size(); j += 2) {
    auto& term = reflected.interaction[j];
    term = {-term.h, -term.s, -term.cp};
  }
  auto rev = evaluate(reflected, t, 1 - x);
  s.check("label symmetry G", rev.energy.gibbs - p.gibbs, 1e-11);
  s.check("label symmetry mu_A", rev.derivatives->mu_b - d.mu_a, 1e-11);
  s.check("label symmetry curvature", rev.derivatives->curvature - d.curvature, 1e-10);

  Real tc = 563;
  Solution q{{}, {}, {{2 * R * tc}}};
  auto roots = spinodals(q, .75L * tc);
  if (s.require("regular solution spinodals", roots.size() == 2)) {
    s.check("lower root", roots.front() - .25L, 1e-12);
    s.check("upper root", roots.back() - .75L, 1e-12);
  }
  roots = spinodals(q, tc);
  s.require("double root at criticality", roots.size() == 1 && std::abs(roots[0] - .5L) < 1e-12L);
  s.require("above critical point", spinodals(q, tc + .1L).empty());
  Solution oscillatory{{}, {}, {{9000}, {}, {-10000}, {}, {45000}}};
  roots = spinodals(oscillatory, 400);
  s.require("six distinct inflections", roots.size() == 6 && std::is_sorted(roots.begin(), roots.end()));
  Real residual = 0;
  for (auto r : roots)
    residual = std::max(residual, std::abs(r * (1 - r) * evaluate(oscillatory, 400, r).derivatives->curvature));
  s.check("spinodal root residual", residual, 2e-8);

  rejects(s, "invalid term", [] { thermal({0, 0, nan_real}, 380); });
  rejects(s, "invalid temperature", [] { thermal({}, 0); });
  rejects(s, "nonphysical heat", [] { fusion(300, -1); });
  rejects(s, "invalid mass", [] { mole_fraction(.5L, 0, 12); });
  rejects(s, "invalid mass fraction", [] { mole_fraction(nan_real, 12, 14); });
  rejects(s, "invalid composition", [&] { evaluate(z, t, 1.1L); });
  rejects(s, "fixed compound off stoichiometry", [&] { evaluate(Compound{.5L, {}}, t, .3L); });
  rejects(s, "too many terms", [&] {
    z.interaction.push_back({});
    spinodals(z, t);
  });
  rejects<std::domain_error>(s, "ill-scaled interaction", [&] { spinodals(Solution{{}, {}, {{1e30L}}}, t); });
  return s.done();
}
