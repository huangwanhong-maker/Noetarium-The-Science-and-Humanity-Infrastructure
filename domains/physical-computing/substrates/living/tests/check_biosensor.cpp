// Checks of the contained cellular biosensor (biosensor.hpp).
//
// - The capsule's diffusion delay is R²/(π²D), which is ch51's printed 4.05 s at R = 200 µm and D = 10⁻⁹ m² s⁻¹,
//   and its τ₉₀ the printed 9.3 s with an instant reporter; it scales as R² and as 1/D.
// - The Thiele effectiveness factor is held to a quadrature of the exact radial profile, which is itself held to
//   the spherical reaction–diffusion equation it solves; η(0.5) = 0.9837, so ch51's "Φ ≲ 0.5 gives η ≥ 0.98" is
//   right, and the exact boundary is found by inverting η.
// - The absorbing-sphere flux 4πDac is derived here from its own profile, so the arrivals a cell counts are
//   4πDacτ: ch51's first noise term, printed 1/(4Dacτ), is exactly π times that count's reciprocal, and so is
//   the more conservative of the two by a factor π.
// - The bound's three terms each fall as 1/τ, the sum falls as 1/(M N), and which term binds depends on the
//   concentration: the arrival term far below a nanomolar, the reporter term at a nanomolar and above.
// - At 1 nM the bound allows a relative error of about 10⁻⁴, so ch51's sub-nanomolar claim holds in its own
//   terms; but the concentration at which the bound's error reaches one lies far below the concentration at
//   which a single molecule reaches a cell within the window, where a variance bound of this form says nothing.
// - The ATP rate a declared precision needs inverts the thermodynamic term exactly.
// - The wall-plug account (§7c): 10⁷ cells cost 16.61 µW of metabolism, and EC14's claimed 4200× advantage for
//   S10_Cellular_Bioelec on W9_Soil_Biosensing leaves 61 nW for the whole read-out chain against a declared
//   70 mW node. With a 1 mW read-out it is 69×; duty-cycled to a hundredth it is 2600×. The account reports the
//   five boundaries it has no term for and that every figure in it is declared.
//
// Nothing is held to this simulator's own earlier output.
#include <physical_computing/living/biosensor.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace living = physical_computing::living;

namespace {

// The volume average of the capsule's own radial profile, by Simpson's rule: an independent reading of η.
double averaged_profile(const living::Capsule& capsule, std::size_t intervals = 20000) {
  const double radius = capsule.radius, step = radius / static_cast<double>(intervals);
  double sum = 0;
  for (std::size_t i = 0; i <= intervals; i++) {
    const double r = std::min(radius, static_cast<double>(i) * step);
    const double weight = (i == 0 || i == intervals) ? 1.0 : (i % 2 == 1 ? 4.0 : 2.0);
    sum += weight * capsule.profile(r) * r * r;
  }
  return (sum * step / 3) / (radius * radius * radius / 3);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double pi = std::numbers::pi_v<double>;
  const double avogadro = 6.02214076e23;  // the SI's defining constant

  // ---- the capsule ----
  {
    const living::Capsule capsule{200e-6, 1.0e-9, 0, 1e9};  // ch51's capsule with an instant reporter
    s.check("the diffusion delay is R²/(π²D), ch51's 4.05 s",
            std::fabs(capsule.diffusion_time() - 4.05), 0.005, "s");
    s.check("and τ₉₀ with an instant reporter is ch51's 9.3 s", std::fabs(capsule.response_time() - 9.33), 0.01, "s");
    living::Capsule wider = capsule, slower = capsule;
    wider.radius *= 2, slower.diffusivity /= 3;
    s.check("the delay scales as the radius squared", std::fabs(wider.diffusion_time() / capsule.diffusion_time() - 4), 1e-12);
    s.check("and inversely with the diffusivity", std::fabs(slower.diffusion_time() / capsule.diffusion_time() - 3), 1e-12);
    living::Capsule slow_reporter = capsule;
    slow_reporter.maturation = 1.0 / 600;
    s.require("a reporter of ten minutes dominates the delay", slow_reporter.response_time() > 100 * capsule.response_time());

    // The Thiele factor against the exact profile and the equation that profile solves.
    double worst_eta = 0, worst_residual = 0;
    bool falls = true;
    double previous = 2;
    for (double modulus : {0.1, 0.5, 1.0, 2.0, 5.0}) {
      living::Capsule reacting = capsule;
      reacting.consumption = modulus * modulus * capsule.diffusivity / (capsule.radius * capsule.radius);
      worst_eta = std::max(worst_eta, std::fabs(reacting.effectiveness() - averaged_profile(reacting)));
      if (!(reacting.effectiveness() < previous)) falls = false;
      previous = reacting.effectiveness();
      const double h = capsule.radius * 1e-4;
      for (double share : {0.3, 0.6, 0.9}) {
        const double r = share * capsule.radius;
        const double up = reacting.profile(r + h), down = reacting.profile(r - h), centre = reacting.profile(r);
        const double laplacian = (up - 2 * centre + down) / (h * h) + 2 * (up - down) / (2 * h * r);
        worst_residual = std::max(worst_residual, std::fabs(reacting.diffusivity * laplacian - reacting.consumption * centre));
      }
    }
    s.check("η is the volume average of the exact profile", worst_eta, 1e-9);
    s.require("and falls with the modulus", falls);
    s.check("the profile solves D(c'' + 2c'/r) = k c", worst_residual, 1e-6, "per second");
    s.check("η(0) = 1 through its series", std::fabs(living::Capsule::effectiveness_at(0) - 1), 1e-18);
    s.check("η(0.5) = 0.98372, so ch51's Φ ≲ 0.5 does give η ≥ 0.98",
            std::fabs(living::Capsule::effectiveness_at(0.5) - 0.9837205), 1e-6);
    s.require("the modulus that just passes 0.98 is a little above 0.5",
              living::Capsule::modulus_for(0.98) > 0.5 && living::Capsule::modulus_for(0.98) < 0.56);
    s.check("η → 3/Φ for a strongly consuming capsule",
            std::fabs(living::Capsule::effectiveness_at(60) * 60 - 3), 0.06);
  }

  // ---- the arrivals a cell counts ----
  {
    const double diffusivity = 1e-9, cell_radius = 1e-6, concentration = 1e18;  // molecules m⁻³
    // The absorbing sphere's own profile c(r) = c₀(1 − a/r) gives the flux, derived here and not quoted.
    const double h = cell_radius * 1e-5;
    const auto profile = [&](double r) { return concentration * (1 - cell_radius / r); };
    const double gradient = (profile(cell_radius + h) - profile(cell_radius - h)) / (2 * h);
    const double flux = 4 * pi * cell_radius * cell_radius * diffusivity * gradient;
    s.check("the absorbing sphere's flux is 4πDac",
            std::fabs(flux - living::smoluchowski_rate(diffusivity, cell_radius, concentration)) / flux, 1e-8);

    living::Ensemble ensemble;
    ensemble.capsule = {200e-6, diffusivity, 0, 1.0 / 600};
    ensemble.cell_radius = cell_radius;
    const double window = 3600;  // longer than this capsule's τ₉₀ of about 1400 s
    s.check("ch51's printed arrival term is π times the count's reciprocal",
            std::fabs(ensemble.arrival_term(concentration, window) / ensemble.arrival_term_by_count(concentration, window) - pi), 1e-12);
    s.require("so the printed term is the more conservative of the two",
              ensemble.arrival_term(concentration, window) > ensemble.arrival_term_by_count(concentration, window));
    s.check("the count is the flux over the window",
            std::fabs(ensemble.arrivals_per_cell(concentration, window) - flux * window) / (flux * window), 1e-8);
    s.check("the arrival term falls as 1/τ",
            std::fabs(ensemble.arrival_term(concentration, window) / ensemble.arrival_term(concentration, 4 * window) - 4), 1e-12);
    s.check("and as 1/c₀",
            std::fabs(ensemble.arrival_term(concentration, window) / ensemble.arrival_term(10 * concentration, window) - 10), 1e-12);
    bool refused = false;
    try {
      ensemble.arrival_term(concentration, 0.5 * ensemble.capsule.response_time());
    } catch (const std::invalid_argument&) {
      refused = true;
    }
    s.require("a window shorter than τ₉₀ is refused, as ch51's theorem requires", refused);
  }

  // ---- the bound, and what binds it ----
  {
    living::Ensemble ensemble;
    ensemble.capsule = {200e-6, 1e-9, 0, 1.0 / 600};
    const double window = 3600, concentration = 1e-9 * 1e3 * avogadro;  // an hour, and 1 nM in molecules m⁻³
    const double variance = ensemble.relative_variance(concentration, window);
    const double parts = ensemble.arrival_term(concentration, window) + ensemble.thermodynamic_term(window) + ensemble.reporter_term(window);
    s.check("the bound is the three terms over the number of cells, with z² over it",
            std::fabs(variance - ensemble.confidence * ensemble.confidence / ensemble.cells() * parts) / variance, 1e-14);
    living::Ensemble larger = ensemble;
    larger.capsules *= 100;
    s.check("it falls as the number of cells", std::fabs(variance / larger.relative_variance(concentration, window) - 100), 1e-10);
    s.check("and as the window", std::fabs(variance / ensemble.relative_variance(concentration, 10 * window) - 10), 0.02);
    s.require("at a nanomolar the bound allows a relative error of about 10⁻⁴ and so admits ch51's sub-nanomolar claim",
              ensemble.relative_error(concentration, window) > 1e-5 && ensemble.relative_error(concentration, window) < 1e-3);
    s.require("at a nanomolar it is the reporter term that binds, not the arrivals",
              ensemble.reporter_term(window) > 100 * ensemble.arrival_term(concentration, window));
    s.require("far below a nanomolar it is the arrivals",
              ensemble.arrival_term(1e-18 * 1e3 * avogadro, window) > 100 * ensemble.reporter_term(window));
    // Where the bound stops meaning anything.
    const double limit = ensemble.detection_limit(window);
    s.check("the detection limit is where the relative error reaches one",
            std::fabs(ensemble.relative_error(limit, window) - 1), 1e-9);
    s.require("but fewer than one molecule reaches a cell there, so the bound is extrapolated past its last molecule",
              ensemble.arrivals_per_cell(limit, window) < 1 && limit < ensemble.one_molecule_floor(window));
    s.require("whereas at a nanomolar a cell counts millions of them",
              ensemble.arrivals_per_cell(concentration, window) > 1e6);
    s.check("the floor is one molecule by construction",
            std::fabs(ensemble.arrivals_per_cell(ensemble.one_molecule_floor(window), window) - 1), 1e-12);
    // The ATP a precision needs.
    const double needed = ensemble.atp_rate_for(1e-3, window);
    living::Ensemble spending = ensemble;
    spending.atp_rate = needed;
    s.check("the ATP rate a declared precision needs inverts the thermodynamic term",
            std::fabs(std::sqrt(spending.confidence * spending.confidence / spending.cells() * spending.thermodynamic_term(window)) - 1e-3), 1e-12);
    s.require("and it is of the order of 10⁻⁵ hydrolyses a second, so thermodynamics never binds this device",
              needed > 1e-6 && needed < 1e-4 &&
                  needed < 1e-9 * living::AtpLedger{}.hydrolyses_per_second_at_rest());
  }

  // ---- the wall-plug account (the brief's §7c) ----
  {
    const living::SensingArray array;  // 10⁷ cells, a 1 mW read-out at full duty, a ten-minute window
    s.check("10⁷ cells cost 16.61 µW of metabolism", std::fabs(array.core_power() - 16.60539e-6), 1e-11, "W");
    s.check("the account's energy is the wall's power over the window",
            std::fabs(array.wall_energy() - (array.core_power() + array.read_power) * array.window), 1e-18, "J");
    const double node = 70e-3;  // a declared always-on digital node: the caller's figure, not a measurement
    s.require("against a declared 70 mW node a continuously powered 1 mW read-out gives about 69×",
              array.advantage_against(node) > 68 && array.advantage_against(node) < 70);
    s.check("EC14's claimed 4200× leaves 61 nW for the whole read-out chain",
            std::fabs(array.allowed_read_power(node, 4200.0) - 6.1277e-8), 1e-11, "W");
    s.require("which is less than the cells' own metabolism, so the claim turns on the read-out and not on the cells",
              array.allowed_read_power(node, 4200.0) < array.core_power());
    living::SensingArray duty_cycled = array;
    duty_cycled.duty = 0.01;
    s.require("duty-cycled to a hundredth the ratio is about 2600×, within a factor two of the claim",
              duty_cycled.advantage_against(node) > 2500 && duty_cycled.advantage_against(node) < 2700 &&
                  4200.0 / duty_cycled.advantage_against(node) < 2);
    living::SensingArray metabolism_only = array;
    metabolism_only.read_power = 0;
    s.require("counting the cells alone gives 4200× only if the node is priced at 70 mW",
              std::fabs(metabolism_only.advantage_against(node) - 4215) < 20);
    const auto account = array.account();
    s.require("the account reports the five boundaries it has no term for", account.missing().size() == 5);
    s.check("and that every figure in it is declared", std::fabs(account.declared_share() - 1), 1e-15);
    s.require("the read-out, not the metabolism, is what the wall pays",
              account.dominant() == physical_computing::computer::Boundary::conversion && account.core_share() < 0.02);
  }

  // ---- the description ----
  {
    const auto d = living::SensingArray{}.describe();
    s.require("the description names the family, the substrate, two kinds and the material marks",
              d.family == "living" && !d.substrate.empty() && d.accepts.size() == 2 &&
                  d.materials.reuse == physical_computing::computer::Reuse::degrades_with_use &&
                  d.materials.hazards.size() == 2 && d.limits.size() >= 5);
  }

  return s.done();
}
