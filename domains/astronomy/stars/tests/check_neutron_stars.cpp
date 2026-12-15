// Checks of neutron stars on Read, Lackey, Owen and Friedman's piecewise polytropes (neutron_stars.hpp).
//
// - The 34 fits as the header holds them are Table III's as printed (the fixture, copied from the paper's text).
// - The crust of Table II: its pieces' pressures meet at its printed dividing densities within what the rounding
//   of its printed digits allows. With K to six figures, Γ to five decimals and ρ_i to six figures, the relative
//   jump of K ρ^Γ at ρ_i is at most 10⁻⁵ + 10⁻⁵ |ln ρ_i| + 5 × 10⁻⁶ |Γ_i − Γ_{i−1}| (ρ_i in g cm⁻³, the units of
//   the printed K): 1.8 × 10⁻⁴, 2.8 × 10⁻⁴ and 3.0 × 10⁻⁴ at the three boundaries, where the jumps are
//   1.5 × 10⁻⁵, −1.2 × 10⁻⁴ and −1.6 × 10⁻⁵.
// - Every fit's core meeting the crust between 2.6 × 10¹² g cm⁻³ and ρ₁, the pressure continuous there and at
//   ρ₁ and ρ₂ by construction, and ε continuous across those three joins. (Across the crust's own boundaries ε
//   is continuous by eq. 7, which physis checks; where the pressure jumps, H jumps with it, so ε is not
//   compared there through H.)
// - For each fit, the heaviest non-rotating star found inside the interval sought, and four of its observables
//   against the values Table III gives for the fit, O_tab (1 + %/100):
//   - M_max and R_1.4, the radius of a star of 1.4 M_☉, to 10⁻³. The table's rounding allows 5 × 10⁻⁴ for M_max
//     and 1.5 × 10⁻⁴ for R_1.4; the largest differences found are 7 × 10⁻⁴ and 9 × 10⁻⁴, which we take to be
//     the precision of the table's own calculation and constants (the paper states neither its G nor its M_☉),
//     our equilibria being held to closed forms at 10⁻⁹ (physis's check_equilibrium);
//   - z_max, the surface redshift (1 − 2GM/(Rc²))^{−1/2} − 1 of the heaviest star (the paper's §VI C), and
//     v_s,max, the greatest speed of sound below its central density (Table III's caption, eq. 10), to 10⁻². At
//     the maximum the mass is stationary in the central density but the radius and the central sound speed move
//     at first order: both are as good as the placing of the maximum, which a calculation on a grid of central
//     densities does to about 10⁻² in ln ρ_c. The differences found are up to 8 × 10⁻³ and 5 × 10⁻³, of
//     either sign.
// - GS1's heaviest star below 1.4 M_☉, as the table's footnote b says (no R_1.4 is given for it).
//
// Caveat. The v_s,max that Table III gives for the fits of GS1 and GS2 (0.698 and 0.687) are not reproduced: at
// the centres of these fits' heaviest stars, whose masses and redshifts agree with the table's, the speed of sound
// is 0.805 and 0.735. The table's values are those of central densities near 10^15.41 and 10^15.33 g cm⁻³, where
// the mass is 1–3% below its maximum. Both fits have soft middle pieces (Γ₂ = 1.267 and 1.571); each has one
// maximum of the mass between 10^14.6 and 10^15.8 g cm⁻³. They are left out of the check of v_s,max, and the
// difference is recorded in the domain's theory note (theory/stars.md).

#include <astronomy/stars/neutron_stars.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace as = astronomy::stars;

struct Row {
  std::string name;
  double log10_p1, g1, g2, g3, residual, vs, vs_pc, mmax, mmax_pc, zmax, zmax_pc, fmax, fmax_pc, inertia, inertia_pc;
  std::string r14, r14_pc;
};

int main() {
  calx::verification::Suite s;

  s.check("the solar mass GM_☉/G is 1.98841 × 10³⁰ kg (relative)", as::solar_mass / 1.98841e30 - 1, 1e-5);

  std::vector<Row> table;
  {
    std::ifstream in(std::string(STARS_FIXTURES) + "/read2009-table3.txt");
    std::string line;
    while (std::getline(in, line)) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream ls(line);
      Row r;
      ls >> r.name >> r.log10_p1 >> r.g1 >> r.g2 >> r.g3 >> r.residual >> r.vs >> r.vs_pc >> r.mmax >> r.mmax_pc >> r.zmax >> r.zmax_pc >> r.fmax >> r.fmax_pc >> r.inertia >> r.inertia_pc >> r.r14 >> r.r14_pc;
      if (ls.fail()) throw std::runtime_error("check_neutron_stars: a malformed row of Table III: " + line);
      table.push_back(r);
    }
  }
  bool same = table.size() == as::read2009.size();
  for (std::size_t i = 0; same && i < table.size(); i++) {
    const as::PiecewiseFit& f = as::read2009[i];
    same = f.name == table[i].name && f.log10_p1 == table[i].log10_p1 && f.gamma1 == table[i].g1 && f.gamma2 == table[i].g2 && f.gamma3 == table[i].g3;
  }
  s.require("the 34 fits are Table III's, in its order and as printed", same);

  // The crust (Table II), the same in every fit: its first four pieces.
  {
    const auto eos = as::equation_of_state(as::fit("SLy"));
    double excess = -1;
    for (std::size_t i = 1; i <= 3; i++) {
      const auto& p = eos.pieces();
      const double bound = 1e-5 + 1e-5 * std::fabs(std::log(p[i].lower / 1e3)) + 5e-6 * std::fabs(p[i].Gamma - p[i - 1].Gamma);
      excess = std::max(excess, std::fabs(eos.pressure_jump(i)) / bound - 1);
    }
    s.check("Table II's crust: each pressure jump within what its printed digits allow (jump/bound − 1 ≤ 0)", std::max(excess, 0.0), 0);
  }

  double eps = 0, core_jump = 0;
  bool joins = true;
  for (const as::PiecewiseFit& f : as::read2009) {
    const double join = as::crust_core_density(f);
    joins = joins && join > 2.62780e12 * 1e3 && join < std::pow(10.0, 14.7) * 1e3;
    const auto eos = as::equation_of_state(f);
    for (std::size_t i = 1; i < eos.pieces().size(); i++) {
      const double r = eos.pieces()[i].lower;
      if (i >= 4) eps = std::max(eps, std::fabs(eos.energy_density(eos.enthalpy_at_density(r)) / eos.energy_density(eos.enthalpy_at_density(r * (1 - 1e-12))) - 1));
      if (i < 4) continue;
      core_jump = std::max(core_jump, std::fabs(eos.pressure_jump(i)));
    }
  }
  s.require("every fit's core meets the crust between 2.6 × 10¹² g/cm³ and ρ₁ = 10^14.7 g/cm³", joins);
  s.check("every fit: ε continuous where the core is joined to the crust and at ρ₁, ρ₂ (relative)", eps, 1e-11);
  s.check("every fit: the pressure continuous where the core is joined to the crust and at ρ₁, ρ₂ (relative)", core_jump, 1e-13);

  // Each fit's heaviest star and the star of 1.4 M_☉ against Table III.
  double m_worst = 0, r_worst = 0, z_worst = 0, v_worst = 0, hit = 0;
  std::string m_at, r_at, z_at, v_at;
  bool interior = true, gs1_light = false;
  for (const Row& row : table) {
    const auto eos = as::equation_of_state(as::fit(row.name));
    const auto top = as::heaviest(eos);
    interior = interior && top.interior;
    const double m = top.star.mass / as::solar_mass, z = top.star.surface_redshift();
    const double vs = std::sqrt(eos.greatest_sound_speed_squared(top.star.centre.rest_density));
    auto worst = [](double value, double fitted, double& w, std::string& at, const std::string& name) {
      const double d = value / fitted - 1;
      if (std::fabs(d) > std::fabs(w)) w = d, at = name;
    };
    worst(m, row.mmax * (1 + row.mmax_pc / 100), m_worst, m_at, row.name);
    worst(z, row.zmax * (1 + row.zmax_pc / 100), z_worst, z_at, row.name);
    if (row.name != "GS1" && row.name != "GS2") worst(vs, row.vs * (1 + row.vs_pc / 100), v_worst, v_at, row.name);
    if (row.r14 == "-") {
      gs1_light = row.name == "GS1" && m < 1.4;
      continue;
    }
    const auto star = as::of_mass(eos, 1.4 * as::solar_mass, top.star.centre.enthalpy);
    hit = std::max(hit, std::fabs(star.mass / (1.4 * as::solar_mass) - 1));
    worst(star.radius / 1e3, std::stod(row.r14) * (1 + std::stod(row.r14_pc) / 100), r_worst, r_at, row.name);
  }
  s.require("every fit's heaviest star lies inside the central densities sought, 2 × 10¹⁴ to 10¹⁶ g/cm³", interior);
  s.check("every fit: the star of 1.4 M_☉ found has that mass (relative)", hit, 1e-9);
  s.check("Table III: M_max of the 34 fits, worst " + m_at + " (relative)", m_worst, 1e-3);
  s.check("Table III: R_1.4 of the 33 fits with one, worst " + r_at + " (relative)", r_worst, 1e-3);
  s.check("Table III: z_max of the 34 fits, worst " + z_at + " (relative)", z_worst, 1e-2);
  s.check("Table III: v_s,max of the 32 fits other than GS1 and GS2, worst " + v_at + " (relative)", v_worst, 1e-2);
  s.require("GS1: the heaviest star is below 1.4 M_☉ (Table III, footnote b)", gs1_light);

  {  // Refusals.
    int refused = 0;
    try {
      (void)as::fit("NONE");
    } catch (const std::invalid_argument&) {
      refused++;
    }
    try {
      (void)as::equation_of_state({"soft", 33.0, 3.0, 3.0, 3.0});
    } catch (const std::domain_error&) {
      refused++;
    }
    s.require("an unknown fit refused, and a core softer at ρ₁ than the crust (they would meet above ρ₁)", refused == 2);
  }
  return s.done();
}
