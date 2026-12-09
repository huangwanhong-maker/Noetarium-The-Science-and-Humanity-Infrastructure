// Checks of quorum sensing (quorum.hpp).
//
// - The density at which the collective ON state appears, found by counting stationary states, is ch48's
//   Λ_crit(n) = n (n−1)^{−(n−1)/n} for five cooperativities, and the state at which it appears is (n−1)^{1/n}.
// - That threshold is not the toggle's: the two differ by (n−1)^{2/n} and agree only at n = 2, and it is the
//   quorum form that ch46 prints for the toggle (held here against both headers).
// - Hysteresis survives a basal leak exactly while ε₀ < (n−1)²/(4n), found by scanning Λ at each leak.
// - Each Yukawa kernel integrates to one, and the reciprocal of its square integral is ρ N_eff: the three
//   closed forms 4ρℓ, 4πρℓ² and 8πρℓ³ are held to quadrature.
// - A monolayer at a declared density averages over 10³ to 10⁶ cells for ℓ_Q of 100 to 500 µm, as ch48 says,
//   and cuts the bursting noise of bursting.hpp by that factor while the shared part stays.
// - In the consensus the four equilibria are at rest, ln(x_A/x_B) rises at exactly the margin, and every
//   margin decides for its own majority.
// - The time to unanimity obeys ch48's bound with no slack, and grows like ln(1/ε) with a slope near one,
//   where the bound's is two.
// - The error bound's erfc form lies below its exponential form, and ch48's quoted exponent 6.25 at
//   N_eff = 10⁴ and Δ₀ = 0.05 is the bursting variance 4/3, not the unbursted 4/9 the theorem defines; with
//   4/9 the same quorum errs below 10⁻⁸.

#include <physical_computing/living/quorum.hpp>
#include <physical_computing/living/toggle_switch.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace physical_computing;

namespace {

// The least Λ at which an ON state exists, by bisection on the count of stationary states.
double switching_lambda(double hill, double leak) {
  double lo = 1e-6, hi = 60;
  for (int k = 0; k < 80; k++) {
    const double m = 0.5 * (lo + hi);
    living::QuorumField q;
    q.lambda = m, q.leak = leak, q.hill = hill;
    (q.switched() ? hi : lo) = m;
  }
  return 0.5 * (lo + hi);
}

// Whether any Λ gives three stationary states at this leak: the signature of hysteresis.
bool hysteresis(double hill, double leak) {
  for (int i = 1; i <= 600; i++) {
    living::QuorumField q;
    q.lambda = 0.05 * i, q.leak = leak, q.hill = hill;
    if (q.states().size() >= 3) return true;
  }
  return false;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. The threshold.
  {
    double worst = 0, worst_state = 0;
    for (double n : {1.5, 2.0, 3.0, 4.0, 6.0}) {
      const double found = switching_lambda(n, 0.0), expected = living::QuorumField::critical_lambda(n);
      worst = std::max(worst, std::fabs(found - expected) / expected);
      living::QuorumField q;
      q.lambda = expected * (1 + 1e-9), q.leak = 0, q.hill = n;
      const auto states = q.states(200000);
      // The two ON states are born together at y = (n−1)^{1/n}.
      const double born = states.size() >= 2 ? states[states.size() / 2] : 0;
      worst_state = std::max(worst_state, std::fabs(born - living::QuorumField::critical_state(n)) /
                                              living::QuorumField::critical_state(n));
    }
    s.check("quorum: the counted threshold is Λ_crit(n) = n (n−1)^{−(n−1)/n}", worst, 1e-6);
    s.check("quorum: and the ON state is born at (n−1)^{1/n}", worst_state, 1e-3);
  }

  // 2. The quorum threshold against the toggle's.
  {
    s.check("quorum: at n = 2 the two thresholds agree",
            living::QuorumField::critical_lambda(2) - living::Toggle::critical_drive(2), 1e-15);
    double worst = 0;
    bool apart = true;
    for (double n : {3.0, 4.0, 6.0}) {
      worst = std::max(worst, std::fabs(living::QuorumField::critical_lambda(n) / living::Toggle::critical_drive(n) -
                                        std::pow(n - 1, 2 / n)));
      if (!(living::QuorumField::critical_lambda(n) > living::Toggle::critical_drive(n) * 1.1)) apart = false;
    }
    s.check("quorum: above it they differ by exactly (n−1)^{2/n}", worst, 1e-14);
    s.require("quorum: so the quorum threshold is the larger", apart);
    double printed = 0;
    for (double n : {1.5, 3.0, 4.0, 6.0})
      printed = std::max(printed, std::fabs(living::QuorumField::critical_lambda(n) -
                                            living::Toggle::critical_drive_as_printed(n)));
    s.check("quorum: and it is the form ch46 prints for the toggle", printed, 1e-14);
  }

  // 3. The cusp in the leak.
  {
    bool as_stated = true;
    for (double n : {2.0, 3.0, 4.0}) {
      const double cusp = living::QuorumField::cusp_leak(n);
      if (!hysteresis(n, 0.9 * cusp)) as_stated = false;   // below the cusp it survives
      if (hysteresis(n, 1.1 * cusp)) as_stated = false;    // above it the switch is graded
    }
    s.require("quorum: hysteresis survives a leak exactly while ε₀ < (n−1)²/(4n)", as_stated);
    s.check("quorum: which is one eighth at n = 2", living::QuorumField::cusp_leak(2) - 0.125, 1e-16);
  }

  // 4. The kernels and N_eff.
  {
    double worst_mass = 0, worst_cells = 0;
    for (int d = 1; d <= 3; d++) {
      living::QuorumAveraging a;
      a.dimension = d, a.length = 1, a.density = 1;
      worst_mass = std::max(worst_mass, std::fabs(a.kernel_integral(false) - 1));
      worst_cells = std::max(worst_cells, std::fabs(1 / a.kernel_integral(true) / a.effective_cells() - 1));
    }
    s.check("quorum: each kernel integrates to one", worst_mass, 2e-4);
    s.check("quorum: and the reciprocal of its square integral is ρ N_eff", worst_cells, 2e-3);
  }

  // 5. What a film averages.
  {
    living::QuorumAveraging film;
    film.dimension = 2, film.density = 0.1;  // declared: a monolayer at a tenth of a cell a square micrometre
    bool in_range = true;
    for (double length : {100.0, 200.0, 500.0}) {  // ℓ_Q in micrometres, ch48's range
      film.length = length;
      const double cells = film.effective_cells();
      if (!(cells > 1e3 && cells < 1e6)) in_range = false;
    }
    s.require("quorum: a declared monolayer averages 10³ to 10⁶ cells over ch48's screening lengths", in_range);
    film.length = 200;
    const double single = 11.0 / 200;  // the bursting noise of bursting.hpp's declared gene, F/p̄
    const double shared = 0.04;
    s.check("quorum: the collective noise is the single cell's over N_eff plus the shared part",
            film.collective_noise(single, shared) - (single / film.effective_cells() + shared), 1e-18);
    s.require("quorum: which is the shared part to four figures", film.collective_noise(single, shared) / shared - 1 < 1e-3);
  }

  // 6. The consensus's equilibria and its Lyapunov identity.
  {
    const living::Consensus c;
    double worst_rest = 0;
    for (const std::array<double, 3>& e : {std::array<double, 3>{1, 0, 0}, {0, 1, 0}, {0, 0, 1},
                                           {1.0 / 3, 1.0 / 3, 1.0 / 3}}) {
      physis::dynamics::State x{e[0], e[1], e[2]}, dx(3);
      c(0.0, x, dx);
      worst_rest = std::max({worst_rest, std::fabs(dx[0]), std::fabs(dx[1]), std::fabs(dx[2])});
    }
    s.check("consensus: all four of ch48's equilibria are at rest", worst_rest, 1e-16);
    double worst_lyapunov = 0;
    for (double margin : {0.02, 0.2, 0.6}) {
      auto state = living::Consensus::from_margin(margin);
      for (int step = 0; step < 20; step++) {
        state = c.run(state, 0.1);
        physis::dynamics::State x{state[0], state[1], state[2]}, dx(3);
        c(0.0, x, dx);
        const double rate = dx[0] / x[0] - dx[1] / x[1];  // d/dτ ln(x_A/x_B)
        worst_lyapunov = std::max(worst_lyapunov, std::fabs(rate - (x[0] - x[1])));
      }
    }
    s.check("consensus: ln(x_A/x_B) rises at exactly the margin", worst_lyapunov, 1e-14);
    bool decides = true;
    for (double margin : {0.001, 0.05, 0.5, -0.05, -0.5}) {
      const auto end = c.run(living::Consensus::from_margin(margin), 60);
      if (margin > 0 ? !(end[0] > 0.999) : !(end[1] > 0.999)) decides = false;
    }
    s.require("consensus: every margin decides for its own majority", decides);
  }

  // 7. The time to unanimity.
  {
    const living::Consensus c;
    bool within = true;
    for (double margin : {0.01, 0.1, 0.4})
      for (double epsilon : {1e-2, 1e-3, 1e-4})
        if (c.time_to(margin, epsilon) > living::Consensus::time_bound(margin, epsilon)) within = false;
    s.require("consensus: ch48's bound holds with no slack at all", within);
    const double a = c.time_to(0.1, 1e-2), b = c.time_to(0.1, 1e-4);
    const double slope = (b - a) / std::log(1e2);
    s.check("consensus: the time grows like ln(1/ε) with a slope near one", slope - 1, 0.05);
    s.require("consensus: where the bound's slope is two", std::fabs(slope - 2) > 0.5);
  }

  // 8. The error of the wrong consensus.
  {
    const double cells = 1e4, margin = 0.05;
    s.require("consensus: the erfc bound lies below its exponential relaxation",
              living::Consensus::error_bound(margin, cells) < living::Consensus::error_bound_exponential(margin, cells));
    // ch48's quoted ½exp(−6.25) < 10⁻³ is the bursting variance 4/3.
    const double bursting = living::Consensus::error_bound_exponential(margin, cells, 4.0 / 3);
    s.check("consensus: with the bursting variance 4/3 the exponent is ch48's 6.25",
            -std::log(2 * bursting) - 6.25, 1e-12);
    s.require("consensus: and the error is below a thousandth", bursting < 1e-3);
    const double unbursted = living::Consensus::error_bound_exponential(margin, cells);
    s.check("consensus: with the unbursted 4/9 the exponent is 18.75", -std::log(2 * unbursted) - 18.75, 1e-12);
    s.require("consensus: and the error is below 10⁻⁸", unbursted < 1e-8);
  }

  // The description.
  {
    const auto d = living::Consensus().describe();
    s.require("consensus: its boundary is named among the hazards", d.materials.hazards.size() == 2);
    s.require("consensus: it answers with a bit", d.outputs.size() == 2 && d.outputs[0].unit == "bit");
  }

  return s.done();
}
