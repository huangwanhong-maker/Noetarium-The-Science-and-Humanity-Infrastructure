// Checks of evolutionary escape (escape.hpp).
//
// - The closed form solves the equation, which is held both to its own numerical derivative and to an
//   independent fourth-order integration written in this file and used nowhere in the header.
// - The mutation–selection balance is 1 − μ/(r − s), is at rest, and is stable with eigenvalue −a.
// - The transcritical bifurcation is at s = r − μ, which for EC8's parameters is 0.0449 and not the 0.045 the
//   suite reports: at s = r the balance is already gone and the solution is the pure decay x₀e^{−μg}, whose
//   half-collapse is ln 2 / μ although 250 generations leave the fraction above 0.97.
// - ch48's shift invariance holds exactly, including the pair the chapter quotes (safeguarded at s = 0.060 and
//   unprotected at s = 0.015), both held to the independent integration.
// - The suite's printed 0.758828 is its unit-step Euler loop, not the closed form, which is lower by between a
//   tenth of a per cent and a per cent; the map's error is first order in the step.
// - The half-collapse horizon returns half the starting fraction, falls with the burden, and is infinite for a
//   held population; ch48's printed horizon is its x₀ → 1 limit, always the shorter, within a thousandth.
// - The time at which one cell becomes a cheater is exactly exponential at rate μ, whatever the quorum
//   promoter's rates and whichever state the cell starts in (physis's phase-type law).
// - One cheater of advantage s takes a culture with probability of the order of s (Moran), so at 10⁸ cells
//   hundreds of lineages establish each generation and the deterministic frequency is the right limit.
// - A circuit priced by the family's ATP ledger takes between a hundred-thousandth and a thousandth of a
//   resting cell's budget, and EC8's rescue pays for about a thousand times that and no more.
//
// Nothing is held to this simulator's own earlier output.
#include <algorithm>
#include <cmath>

#include <calx/verification/check.hpp>
#include <physical_computing/living/escape.hpp>
#include <physis/dynamics/flows.hpp>

namespace living = physical_computing::living;

namespace {

// An independent fourth-order integration of dx/dg = b x(1 − x) − μ x, used nowhere in the header.
double integrated(const living::Burden& burden, double x0, double generations, double step = 0.002) {
  const double b = burden.advantage(), mu = burden.mutation;
  const auto field = [b, mu](double, const physis::dynamics::State& y, physis::dynamics::State& dy) {
    dy[0] = b * y[0] * (1 - y[0]) - mu * y[0];
  };
  physis::dynamics::State x{x0};
  physis::dynamics::integrate(field, 0.0, generations, x, step);
  return x[0];
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // EC8's declared parameters (validate_eccc_master.py, run_ec8_cellular_bioelectric).
  const double rescue = 0.045, mutation = 1e-4, x0 = 0.999, generations = 250;
  const double sweep[5] = {0.005, 0.015, 0.030, 0.060, 0.100};

  // 1. The closed form solves the equation.
  {
    double worst_residual = 0, worst_integrated = 0;
    for (double burden_value : sweep)
      for (double r : {0.0, rescue}) {
        const living::Burden burden{r, burden_value, mutation};
        for (double g : {0.0, 10.0, 120.0, 250.0}) {
          const double x = burden.fraction(x0, g), h = 1e-5;
          const double slope = (burden.fraction(x0, g + h) - burden.fraction(x0, std::max(0.0, g - h))) / (g > h ? 2 * h : h);
          worst_residual = std::max(worst_residual, std::fabs(slope - burden.rate(x)));
          worst_integrated = std::max(worst_integrated, std::fabs(burden.fraction(x0, g) - integrated(burden, x0, g)));
        }
      }
    s.check("the closed form satisfies dx/dg = b x(1 − x) − μ x", worst_residual, 1e-9, "generations⁻¹");
    s.check("the closed form against an independent Runge–Kutta integration", worst_integrated, 1e-9);
    s.check("x(0) = x₀", std::fabs(living::Burden{rescue, 0.03, mutation}.fraction(x0, 0) - x0), 1e-15);
  }

  // 2. The mutation–selection balance and its stability.
  {
    double worst_balance = 0, worst_rest = 0, worst_slope = 0;
    bool held_above = true;
    for (double burden_value : {0.0, 0.01, 0.02, 0.03, 0.044}) {
      const living::Burden burden{rescue, burden_value, mutation};
      const double b = burden.advantage(), expected = 1 - mutation / b;
      worst_balance = std::max(worst_balance, std::fabs(burden.balance() - expected));
      worst_rest = std::max(worst_rest, std::fabs(burden.rate(burden.balance())));
      const double h = 1e-7, x = burden.balance();
      const double slope = (burden.rate(x + h) - burden.rate(x - h)) / (2 * h);
      worst_slope = std::max(worst_slope, std::fabs(slope + burden.growth()));  // the eigenvalue is −a
      if (!burden.held() || !(burden.balance() > 0)) held_above = false;
    }
    s.check("the balance is x* = 1 − μ/(r − s)", worst_balance, 1e-14);
    s.check("the balance is at rest", worst_rest, 1e-17, "generations⁻¹");
    s.check("the balance is stable with eigenvalue −a", worst_slope, 1e-7, "generations⁻¹");
    s.require("below the critical burden the engineered type is held above zero", held_above);
  }

  // 3. The transcritical bifurcation at s = r − μ, and EC8's reported threshold of r itself.
  {
    const double critical = living::Burden::critical_burden(rescue, mutation);
    s.check("the critical burden is r − μ", std::fabs(critical - 0.0449), 1e-15, "generations⁻¹");
    // Two subtractions near r = 0.045: the rate vanishes to the last bit of that scale, and the balance there is
    // pure cancellation, which is what makes the bifurcation a limit of the model and not a setting of a dial.
    s.check("the growth rate vanishes there", std::fabs(living::Burden{rescue, critical, mutation}.growth()), 1e-17, "generations⁻¹");
    s.require("and the balance there is zero to within that cancellation",
              std::fabs(living::Burden{rescue, critical, mutation}.balance()) < 1e-12);
    const living::Burden just_below{rescue, critical - 1e-5, mutation}, just_above{rescue, critical + 1e-5, mutation};
    s.require("just below the critical burden a balance exists, just above it does not",
              just_below.balance() > 0 && just_above.balance() == 0 && !just_above.held());
    // At EC8's reported threshold s = r the balance is already gone: b = 0, so the equation is pure decay at μ.
    const living::Burden at_reported{rescue, rescue, mutation};
    double worst_decay = 0;
    for (double g : {1.0, 50.0, 250.0, 2000.0})
      worst_decay = std::max(worst_decay, std::fabs(at_reported.fraction(x0, g) - x0 * std::exp(-mutation * g)));
    s.check("at s = r the solution is the pure decay x₀ e^{−μg}", worst_decay, 1e-12);
    s.check("its half-collapse is ln 2 / μ", std::fabs(at_reported.half_collapse(x0) - std::log(2) / mutation), 1e-9, "generations");
    s.require("so the fraction at 250 generations is still high although nothing holds it",
              at_reported.fraction(x0, generations) > 0.97 && !at_reported.held());
  }

  // 4. ch48's shift invariance, and the pair the chapter quotes.
  {
    double worst_shift = 0;
    for (double burden_value : sweep)
      for (double g : {10.0, 100.0, 250.0}) {
        const living::Burden with{rescue, burden_value, mutation};
        worst_shift = std::max(worst_shift, std::fabs(with.fraction(x0, g) - with.without_rescue().fraction(x0, g)));
      }
    s.check("x(g; r, s) = x(g; 0, s − r) exactly", worst_shift, 1e-15);
    const living::Burden safeguarded{rescue, 0.060, mutation}, unprotected{0.0, 0.015, mutation};
    s.check("the chapter's pair: safeguarded at s = 0.060 equals unprotected at s = 0.015",
            std::fabs(safeguarded.fraction(x0, generations) - unprotected.fraction(x0, generations)), 1e-15);
    s.check("and both equal an independent integration", std::fabs(safeguarded.fraction(x0, generations) - integrated(unprotected, x0, generations)), 1e-9);
  }

  // 5. The error of EC8's own Euler loop, which is where the chapter's printed 0.758828 comes from.
  {
    const living::Burden unprotected{0.0, 0.015, mutation};
    const double map = unprotected.euler_fraction(x0, generations, 1.0), exact = unprotected.fraction(x0, generations);
    s.check("the unit-step map reproduces the suite's printed 0.758828", std::fabs(map - 0.758828), 5e-7);
    s.require("the closed form is lower, by between a tenth of a per cent and one per cent",
              exact < map && (map - exact) / exact > 1e-3 && (map - exact) / exact < 1e-2);
    double worst_ratio = 0;
    for (double burden_value : {0.015, 0.030}) {
      const living::Burden b{0.0, burden_value, mutation};
      const double coarse = std::fabs(b.euler_error(x0, generations, 0.25));
      const double fine = std::fabs(b.euler_error(x0, generations, 0.125));
      worst_ratio = std::max(worst_ratio, std::fabs(coarse / fine - 2));
    }
    s.check("the map's error is first order in the step", worst_ratio, 0.1);
    s.check("a hundredth-generation step agrees with the closed form", std::fabs(unprotected.euler_error(x0, generations, 0.01)), 1e-4);
  }

  // 6. The half-collapse horizon, exactly and as ch48 prints it.
  {
    const living::Burden unprotected{0.0, 0.015, mutation};
    const double horizon = unprotected.half_collapse(x0);
    s.check("the half-collapse horizon returns half the starting fraction", std::fabs(unprotected.fraction(x0, horizon) - x0 / 2), 1e-12);
    s.require("it is beyond EC8's 250 generations, as its fraction there being above a half requires",
              horizon > generations && unprotected.fraction(x0, generations) > 0.5);
    s.check("ch48's printed horizon is the x₀ → 1 limit of it",
            std::fabs(living::Burden{0.0, 0.015, mutation}.printed_half_collapse(1.0) - living::Burden{0.0, 0.015, mutation}.half_collapse(1.0)), 1e-9, "generations");
    // At x₀ < 1 the printed form carries a spurious factor x₀ in its numerator. It is always the shorter of
    // the two, and the gap grows as the burden falls, but it stays under a thousandth of the horizon itself.
    double worst_gap = 0;
    bool always_shorter = true;
    for (double burden_value : {0.002, 0.015, 0.030}) {
      const living::Burden b{0.0, burden_value, mutation};
      const double printed = b.printed_half_collapse(x0), exact = b.half_collapse(x0);
      if (!(printed < exact)) always_shorter = false;
      worst_gap = std::max(worst_gap, std::fabs(printed - exact) / exact);
    }
    s.require("at x₀ = 0.999 the printed horizon is the shorter of the two", always_shorter);
    s.check("and within a thousandth of the exact horizon", worst_gap, 1e-3);
    bool falls = true;
    double previous = INFINITY;
    for (double burden_value : {0.002, 0.005, 0.015, 0.03, 0.06}) {
      const double h = living::Burden{0.0, burden_value, mutation}.half_collapse(x0);
      if (!(h < previous)) falls = false;
      previous = h;
    }
    s.require("a heavier burden collapses sooner", falls);
    s.require("a held population never falls to half", std::isinf(living::Burden{rescue, 0.01, mutation}.half_collapse(x0)));
  }

  // 7. Reseeding from a stock.
  {
    const living::Burden unprotected{0.0, 0.015, mutation};
    const double interval = unprotected.reseed_interval(x0, 0.9);
    s.check("a reseeding interval lands on the declared fidelity", std::fabs(unprotected.fraction(x0, interval) - 0.9), 1e-12);
    double lowest = 1;
    for (int cycle = 0; cycle < 3; cycle++)
      for (double part : {0.25, 0.5, 0.75, 1.0}) lowest = std::min(lowest, unprotected.fraction(x0, part * interval));
    s.require("reseeding at that interval holds the culture above the fidelity", lowest >= 0.9 - 1e-12);
    s.require("the interval is a couple of hundred generations at this burden to hold nine tenths, and a tenth of that to hold ninety-nine hundredths",
              interval > 100 && interval < 300 && unprotected.reseed_interval(x0, 0.99) < interval / 3);
  }

  // 8. The first cheater in one cell: exactly exponential, whatever the promoter does.
  {
    const living::CheaterChain chain;
    const auto law = chain.escape_law(0.0);
    double worst_survival = 0, worst_density = 0;
    for (double t : {1.0, 10.0, 50.0, 200.0}) {
      worst_survival = std::max(worst_survival, std::fabs(law.survival(t) - chain.survival(t)));
      worst_density = std::max(worst_density, std::fabs(law.density(t) - chain.mutation * std::exp(-chain.mutation * t)));
    }
    s.check("the time to a cheater is exactly exponential in its survival", worst_survival, 1e-12);
    s.check("and in its density", worst_density, 1e-13, "per unit time");
    s.check("its mean is 1/μ", std::fabs(law.moment(1) - chain.mean_escape()), 1e-9, "time");
    s.check("its second moment is 2/μ²", std::fabs(law.moment(2) - 2 / (chain.mutation * chain.mutation)), 1e-4, "time²");
    double worst_independence = 0;
    for (const living::CheaterChain& other : {living::CheaterChain{5.0, 0.001, 0.008}, living::CheaterChain{0.001, 5.0, 0.008}})
      for (double on : {0.0, 1.0})
        worst_independence = std::max(worst_independence, std::fabs(other.escape_law(on).survival(37.0) - law.survival(37.0)));
    s.check("the law does not depend on the promoter's rates or on which state the cell starts in", worst_independence, 1e-12);
    s.check("what the promoter does decide is the share of time it is ON", std::fabs(chain.on_share() - 0.45 / 0.57), 1e-15);
  }

  // 9. One cheater against a culture: the Moran probability, and how many lineages establish.
  {
    const living::Takeover takeover{1000, 0.015, mutation};
    const double probability = takeover.probability();
    s.require("a single cheater of advantage s takes over with probability of the order of s",
              probability > 0.9 * takeover.burden && probability < 1.1 * takeover.burden);
    s.check("a neutral cheater takes over with probability 1/N", std::fabs(living::Takeover{1000, 0.0, mutation}.probability() - 1e-3), 1e-12);
    s.require("at 10⁸ cells many lineages establish every generation", takeover.establishing(1e8) > 100);
    s.require("and in a colony of a thousand fewer than one in a hundred generations does, so there the frequency is a mean over colonies and not a trajectory",
              takeover.establishing(1e3) < 1e-2);
  }

  // 10. What a circuit costs, and what that costs the population.
  {
    const living::CircuitCost cost;
    // A declared circuit: a thousand copies of a 300-residue protein from a hundred 1000-nucleotide messages.
    const double copies = 1000, residues = 300, messages = 100, nucleotides = 1000;
    const double share = cost.share(copies, residues, messages, nucleotides);
    const double energy = cost.energy_per_generation(copies, residues, messages, nucleotides);
    s.check("the circuit's energy is its proteins' and its messages' polymerisation",
            std::fabs(energy - (copies * residues * 4.5 + messages * nucleotides * 2) * 8.3027e-20), 1e-30, "J");
    s.require("it takes a small share of a resting cell's budget, between a hundred-thousandth and a thousandth",
              share > 1e-5 && share < 1e-3);
    const living::Burden unsafeguarded = cost.against(0.0, mutation, copies, residues, messages, nucleotides);
    s.require("that burden alone loses the circuit within a few thousand generations",
              unsafeguarded.half_collapse(x0) > 100 && unsafeguarded.half_collapse(x0) < 1e5);
    const living::Burden safeguarded = cost.against(rescue, mutation, copies, residues, messages, nucleotides);
    s.require("EC8's rescue holds that circuit, with a balance within a per cent of one",
              safeguarded.held() && safeguarded.balance() > 0.99);
    // How dear a circuit EC8's rescue can pay for: the multiple of the declared one at which it stops holding.
    double multiple = 1;
    while (multiple < 1e7 && cost.against(rescue, mutation, multiple * copies, residues, multiple * messages, nucleotides).held()) multiple *= 1.01;
    s.require("the rescue pays for a circuit about a thousand times dearer than the declared one, and no more",
              multiple > 500 && multiple < 5000);
    s.require("beyond it the circuit is lost however well the safeguard works",
              !cost.against(rescue, mutation, 2 * multiple * copies, residues, 2 * multiple * messages, nucleotides).held());
  }

  // 11. The description.
  {
    const auto d = living::Burden{rescue, 0.03, mutation}.describe();
    s.require("the description names the family, the substrate, a kind and the material marks",
              d.family == "living" && !d.substrate.empty() && d.accepts.size() == 1 &&
                  d.materials.reuse == physical_computing::computer::Reuse::degrades_with_use &&
                  !d.materials.hazards.empty() && d.limits.size() >= 5);
  }

  return s.done();
}
