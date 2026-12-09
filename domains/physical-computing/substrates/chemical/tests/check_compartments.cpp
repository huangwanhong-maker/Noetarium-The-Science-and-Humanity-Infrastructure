// Checks of the bistable compartments (compartments.hpp).
//
// - Schlögl's network, its constants set from the roots (0.05, 0.4, 1), has physis's mass-action rate equal to the
//   cubic −k₂(x − x₁)(x − x₂)(x − x₃) at 41 points of [0, 1.2] (to 2e−6, the constants being rationals of denominator
//   10⁶) and zero at the roots.
// - Two compartments: the fold D_c of the written state (x₃, x₁), from physis's continuation in D and from Newton's
//   method on the equilibrium with det J = 0, agree (to 1e−6).
// - Writing: a pulse into the first compartment is kept there alone at D = 0.9 D_c and recruits the second at
//   D = 1.1 D_c.
// - The chain at strong coupling (D = 50): the front moves at Huxley's √D √(k₂/2)(x₁ + x₃ − 2x₂) sites per unit time
//   (within 3%, the lattice's correction at a front about ten sites wide).
// - Propagation failure: over D = 0.003, 0.01, 0.03, 0.1, 0.3 the front stands still (|speed| < 10⁻³ sites per unit
//   time) up to a threshold and moves beyond it, never the reverse.

#include <physical_computing/chemical/compartments.hpp>

#include <physis/dynamics/continuation.hpp>
#include <physis/dynamics/flows.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>

using namespace physical_computing;
using physis::dynamics::State;

int main() {
  calx::verification::Suite s;
  const chemical::SchloglCell cell;
  {
    const auto net = cell.network();
    double worst = 0;
    for (int i = 0; i <= 40; i++) {
      const double x = 0.03 * i;
      std::vector<double> c{x}, dc(1);
      physis::chemistry::mass_action(net, c, dc);
      worst = std::max(worst, std::fabs(dc[0] - cell.f(x)));
    }
    s.check("Schlögl: mass action is the declared cubic", worst, 2e-6);
  }
  const chemical::TwoCompartments two{cell};
  double Dc = 0;
  {
    auto f = [&](const State& z, double D, State& out) {
      const auto r = two.rate(z[0], z[1], D);
      out[0] = r[0], out[1] = r[1];
    };
    physis::dynamics::ContinuationOptions o;
    o.step = 0.001, o.max_step = 0.005, o.mu_min = 0, o.mu_max = 1, o.max_points = 20000;
    const auto B = physis::dynamics::continue_equilibria(f, {cell.high, cell.low}, 0.0, o);
    double found = -1;
    for (const auto& p : B.bifurcations)
      if (p.kind == physis::dynamics::Bifurcation::Kind::fold && found < 0) found = p.mu;
    double guess_x = cell.high, guess_y = cell.low;
    for (const auto& p : B.points)
      if (std::fabs(p.mu - found) < 0.01) guess_x = p.x[0], guess_y = p.x[1];
    const auto nf = two.fold({guess_x, guess_y, found});
    Dc = nf[2];
    s.check("two compartments: the fold D_c by continuation and by Newton", found - nf[2], 1e-6);
  }
  {
    auto write = [&](double D) {
      State z{cell.low, cell.low};
      const auto rhs = [&](double t, const State& w, State& dw) {
        const auto r = two.rate(w[0], w[1], D);
        dw[0] = r[0] + (t < 5 ? 0.5 : 0.0), dw[1] = r[1];
      };
      physis::dynamics::integrate(rhs, 0.0, 400.0, z, 0.01);
      return z;
    };
    const auto lo = write(0.9 * Dc), hi = write(1.1 * Dc);
    s.require("writing: kept alone below D_c, recruits the neighbour above", lo[0] > cell.threshold && lo[1] < cell.threshold && hi[0] > cell.threshold && hi[1] > cell.threshold,
              "D_c " + std::to_string(Dc) + "; at 0.9 D_c (" + std::to_string(lo[0]) + ", " + std::to_string(lo[1]) + "), at 1.1 D_c (" + std::to_string(hi[0]) + ", " +
                  std::to_string(hi[1]) + ")");
  }
  {
    const double D = 50, v = chemical::chain_front_speed(cell, D), huxley = std::sqrt(D) * cell.front_speed();
    s.check("chain: Huxley's speed at strong coupling (relative)", v / huxley - 1, 0.03);
  }
  {
    std::string pattern, speeds;
    bool moving = false, monotone = true;
    for (double D : {0.003, 0.01, 0.03, 0.1, 0.3}) {
      const double v = chemical::chain_front_speed(cell, D, 60, 400);
      const bool m = std::fabs(v) >= 1e-3;
      if (moving && !m) monotone = false;
      moving = moving || m;
      pattern += m ? "1" : "0";
      speeds += " " + std::to_string(v);
    }
    s.require("chain: pinned up to a threshold coupling, moving beyond it", monotone && pattern.front() == '0' && pattern.back() == '1',
              "moving " + pattern + ", speeds" + speeds);
  }
  return s.done();
}
