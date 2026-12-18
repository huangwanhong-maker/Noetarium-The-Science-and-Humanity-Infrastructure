#include "test.hpp"
#include "../examples/models.hpp"

int main() {
  Suite s;
  // Symmetric ideal binary has closed-form liquidus and eutectic.
  Real tm = 560, h = 7600;
  auto melt = fusion(tm, h);
  Model ideal{Compound{0, {}}, Solution{melt, melt, {}}, Compound{1, {}}};
  auto te = h / (h / tm + R * std::log(2.L));
  auto inv = invariant(ideal, 0, 1, 2, {350, 560}, {-2000, 2000});
  s.check("ideal eutectic temperature", inv.temperature - te, 1e-9);
  s.check("ideal eutectic symmetry", inv.middle.x - .5L, 1e-12);
  s.check("eutectic latent heat", inv.transition_heat - h, 1e-10);
  s.check("eutectic product fraction", inv.right_fraction - .5L, 1e-12);
  auto x = .19L;
  auto liquidus = h / (h / tm - R * std::log1p(-x));
  auto b = boundary(ideal, 1, x, {350, 560});
  s.check("ideal liquidus", b.temperature - liquidus, 1e-9);
  s.check("ideal liquidus derivative", b.dT_dx.value() + liquidus * liquidus * R / h / (1 - x), 1e-8);
  s.require("left primary phase", b.tangent.contacts.size() == 2 && b.tangent.contacts[0].phase == 0);
  auto r = boundary(ideal, 1, 1 - x, {350, 560});
  s.check("right liquidus", r.temperature - liquidus, 1e-9);
  s.check("reflected derivative", *r.dT_dx + *b.dT_dx, 1e-8);
  s.require("eutectic cusp", !boundary(ideal, 1, .5L, {350, 560}).dT_dx);
  auto tie = coexistence(Section(ideal, liquidus), 0, 1, {-20000, 0});
  s.check("common tangent endpoint", tie.right.x - x, 1e-11);
  s.check("pure intercept", tie.intercept, 1e-10);
  s.check("common tangent slope", tie.slope - R * liquidus * std::log(x / (1 - x)), 1e-8);

  auto nominal = tin_bismuth::assessed();
  const auto& phases = nominal.phases;
  auto observed = tin_bismuth::data();
  auto fit = invariant(phases, 0, 1, 2, {380, 460}, {-5000, 10000});
  s.check("inverse recovers temperature", fit.temperature - observed.temperature, 1e-9);
  s.check("inverse recovers Sn-rich contact", fit.outer.left.x - observed.x_left, 1e-11);
  s.check("inverse recovers liquid contact", fit.middle.x - observed.x_liquid, 1e-11);
  s.check("inverse recovers Bi-rich contact", fit.outer.right.x - observed.x_right, 1e-11);
  s.check("inverse recovers slope", fit.outer.slope - nominal.slope, 1e-9);
  s.check("independent interaction L0", nominal.l0 - 589.91175991792L, 1e-8);
  s.check("independent interaction L1", nominal.l1 - 35.979924280166L, 1e-8);
  s.check("independent Bi penalty", nominal.defect_b - 6948.423529775332L, 1e-8);
  s.check("independent Sn penalty", nominal.defect_a - 20917.399158749L, 1e-8);
  s.check("Sn-Bi latent heat", fit.transition_heat - 8395.16118L, 1e-5);
  auto sn = boundary(phases, 1, .2L, {380, 530});
  auto alpha = sn.tangent.contacts.front();
  s.check("grand canonical solid check", sn.temperature - 462.175232616664L, 1e-9);
  auto solidus = boundary(phases, 0, alpha.x, {420, 500});
  s.check("solidus meets liquidus", solidus.temperature - sn.temperature, 1e-9);
  s.check("solidus incipient composition", solidus.tangent.contacts.back().x - .2L, 1e-11);
  Real dx = 1e-5L;
  auto p = boundary(phases, 0, alpha.x + dx, {420, 500});
  auto q = boundary(phases, 0, alpha.x - dx, {420, 500});
  s.check("nonideal solidus derivative", *solidus.dT_dx - (p.temperature - q.temperature) / (2 * dx), 1e-4);

  // A lower competing compound invalidates the local common tangent.
  auto unstable = ideal;
  unstable.push_back(Compound{.4L, {-3000}});
  rejects<std::domain_error>(s, "hidden invariant", [&] { invariant(unstable, 0, 1, 2, {350, 560}, {-2000, 2000}); });
  rejects<std::domain_error>(s, "metastable tie", [&] { coexistence(Section(ideal, te + 10), 0, 2, {-100, 100}); });
  rejects<std::domain_error>(s, "reversed tie", [&] { coexistence(Section(ideal, te - 10), 2, 0, {-100, 100}); });
  rejects<std::domain_error>(s, "unbracketed crossing", [&] { boundary(ideal, 1, x, {550, 560}); });
  rejects(s, "invalid bracket", [&] { boundary(ideal, 1, x, {560, 550}); });
  rejects(s, "fixed parent", [&] { boundary(ideal, 0, x, {380, 470}); });
  rejects(s, "reused phase", [&] { invariant(ideal, 0, 0, 1, {350, 560}, {-2000, 2000}); });
  rejects(s, "degenerate calibration", [&] { calibrate({420, .3L, .3L, .7L}, melt, melt); });
  rejects<std::domain_error>(s, "unstable calibrated liquid", [&] { calibrate({420, .1L, .5L, .9L}, {-9000}, {-9000}); });
  return s.done();
}
