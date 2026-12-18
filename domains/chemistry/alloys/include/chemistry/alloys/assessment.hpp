// A minimal model calibrated to one three-phase equilibrium. This is
// a restricted inverse problem, not a full temperature-dependent assessment.
#pragma once
#include <chemistry/alloys/transitions.hpp>

namespace chemistry::alloys {
struct EutecticData {
  Real temperature, x_left, x_liquid, x_right;
};
struct Assessment {
  Model phases; // A-rich solid, liquid, B-rich solid
  Real slope;
  Real defect_b, defect_a; // pure B in A structure, pure A in B structure
  Real l0, l1;
};

namespace detail {
inline Term sum(Term a, Term b) { return {finite(a.h + b.h), finite(a.s + b.s), finite(a.cp + b.cp)}; }
} // namespace detail

// Ideal terminal solutions, constant endmember penalties, two constant
// liquid interactions. All terms are per mole of atoms. The two liquid
// inputs are differences relative to the pure solids.
inline Assessment calibrate(EutecticData e, Term melt_a, Term melt_b, Term solid_a = {}, Term solid_b = {}) {
  auto [t, a, x, b] = e;
  detail::temperature(t);
  if (!(0 < a && a < x && x < b && b < 1)) throw std::invalid_argument("alloys: unordered or degenerate eutectic");
  auto rt = R * t;
  // Solid chemical potentials after removing the common pure standard states.
  auto ma = rt * std::log1p(-a), mb = rt * std::log(b);
  auto defect_b = detail::finite(mb - rt * std::log(a));
  auto defect_a = detail::finite(ma - rt * std::log1p(-b));
  auto pa = (ma - thermal(melt_a, t).gibbs - rt * std::log1p(-x)) / (x * x);
  auto pb = (mb - thermal(melt_b, t).gibbs - rt * std::log(x)) / ((1 - x) * (1 - x));
  auto l1 = detail::finite((pa - pb) / 2);
  auto l0 = detail::finite(pa - (3 - 4 * x) * l1);
  using detail::sum;
  Model phases{Solution{solid_a, sum(solid_b, {defect_b}), {}},
               Solution{sum(solid_a, melt_a), sum(solid_b, melt_b), {{l0}, {l1}}},
               Solution{sum(solid_a, {defect_a}), solid_b, {}}};
  Section section(phases, t);
  auto mu = detail::finite(mb - ma + thermal(solid_b, t).gibbs - thermal(solid_a, t).gibbs);
  auto line = section.support(mu);
  if (line.contacts.size() != 3 || line.contacts[0].phase != 0 || line.contacts[1].phase != 1 ||
      line.contacts[2].phase != 2)
    throw std::domain_error("alloys: fitted common tangent is not globally stable");
  for (auto [phase, z] : {std::pair<Index, Real>{0, a}, {1, x}, {2, b}}) {
    auto state = section.point(phase, z);
    if (detail::relative(state, line) > line.tolerance || state.state.derivatives->curvature <= 0 ||
        std::abs(line.contacts[phase].x - z) > 1e-10L)
      throw std::domain_error("alloys: calibration lies on an unstable or unresolved branch");
  }
  // A local eutectic must favor the intermediate liquid on heating.
  auto heat = [&](Index i) { return line.contacts[i].state.energy.enthalpy; };
  auto dh = detail::finite(heat(1) - std::lerp(heat(0), heat(2), (x - a) / (b - a)));
  if (!(dh > line.tolerance)) throw std::domain_error("alloys: calibration has no positive heat of melting");
  return {std::move(phases), mu, defect_b, defect_a, l0, l1};
}
} // namespace chemistry::alloys
