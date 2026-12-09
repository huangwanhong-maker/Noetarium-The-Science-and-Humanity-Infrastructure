// Checks of coupled learning in a network of tubes (flow_learning.hpp).
//
// - Hagen–Poiseuille: doubling a radius multiplies the conductance by 16, and two tubes in series divide the pressure
//   as k₁/(k₁ + k₂) (1e−14).
// - The conductance reading is the resistor network under a change of variables: 50 steps on the allosteric task give
//   the resistor network's conductances, times the Poiseuille factor (relative 1e−10), at a rate small enough that no
//   conductance reaches a bound; at a rate 10/3 times larger one does, and the two part (the bounds differ).
// - The radius reading changes each conductance, to first order, by (4k/r)² α_r/α times the resistor rule's change
//   (relative 1e−3 at a small step).
// - The radius reading learns the allosteric task (four chosen pressures from 100 Pa across one pair) to below 1e−8 of
//   its starting cost.
// - At these pressures the flow is laminar and fully developed after learning: the Reynolds number is of order ten
//   (far below transition) and the entrance length is under a tenth of each tube; the power dissipated is reported.
// - Materials: silicone and water, no critical raw material.

#include <physical_computing/learning/flow_learning.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

using namespace physical_computing;
using namespace physical_computing::learning;

int main() {
  calx::verification::Suite s;

  // Hagen–Poiseuille.
  {
    const double mu = 1e-3;
    const double ratio = poiseuille_conductance(4e-4, 0.01, mu) / poiseuille_conductance(2e-4, 0.01, mu);
    FlowLearningNetwork series(3, {{0, 1}, {1, 2}}, {0.01, 0.02}, {0, 2}, {1});
    series.set_radii({2e-4, 3e-4});
    const auto k = series.conductances();
    const double p = series.network().read({100.0, 0.0})[0];
    s.check("Poiseuille: k ∝ r⁴ and tubes in series", std::max(std::fabs(ratio - 16.0), std::fabs(p / (100.0 * k[0] / (k[0] + k[1])) - 1.0)), 1e-14);
  }

  calx::random::Stream g(3, 1, 0, 0);
  const std::size_t n = 16;
  const auto tubes = random_graph(n, 40, g);
  const std::vector<double> lengths(tubes.size(), 0.01);
  const std::vector<Example> task{{{100.0, 0.0}, {20.0, 80.0, 50.0, 35.0}}};
  const double eta = 0.1, alpha = 3e-5;  // α in Pa⁻² on k/k_ref

  // The conductance reading against the resistor network: the worst relative difference after 50 steps, and the least
  // conductance the resistor network reached.
  const auto compare = [&](double rate) {
    FlowLearningNetwork flow(n, tubes, lengths, {0, 1}, {10, 11, 12, 13}, 2e-4, 1e-3, 1e-9, 1.0);
    ElementLimits wide;
    wide.k_min = 1e-12, wide.k_max = 1e12;
    CoupledLearningNetwork resistor(n, tubes, {0, 1}, {10, 11, 12, 13}, wide);
    LearningSettings st;
    st.eta = eta, st.alpha = rate;
    flow.train(task, 50, eta, rate, FlowLearningNetwork::Rule::conductance);
    resistor.train(task, 50, st);
    const auto kf = flow.conductances();
    const auto& kr = resistor.network().conductances();
    double worst = 0, least = 1e300;
    for (std::size_t e = 0; e < kf.size(); e++) {
      worst = std::max(worst, std::fabs(kf[e] / (kr[e] * flow.reference_conductance()) - 1.0));
      least = std::min(least, kr[e]);
    }
    return std::pair{worst, least};
  };
  {
    const auto [worst, least] = compare(alpha);
    s.check("conductance reading: the resistor network's trajectory under the change of variables", worst, 1e-10, "least k/k_ref " + std::to_string(least));
    const auto [worst3, least3] = compare(alpha * 10 / 3);
    s.require("conductance reading: at a rate that drives a conductance to its bound the two part", least3 <= 1e-12 && worst3 > 0.1,
              "worst " + std::to_string(worst3));
  }

  // The radius reading, to first order.
  {
    FlowLearningNetwork a(n, tubes, lengths, {0, 1}, {10, 11, 12, 13}), b = a;
    const double r0 = 2e-4, alpha_r = alpha * r0 * r0 / 16 * 1e-3;  // a small step
    const auto k0 = a.network().conductances();
    a.step(task[0], eta, alpha_r, FlowLearningNetwork::Rule::radius);
    b.step(task[0], eta, alpha * 1e-3, FlowLearningNetwork::Rule::conductance);
    const auto ka = a.network().conductances(), kb = b.network().conductances();
    double worst = 0;
    for (std::size_t e = 0; e < k0.size(); e++) {
      const double factor = (4 * k0[e] / r0) * (4 * k0[e] / r0) * alpha_r / (alpha * 1e-3);
      const double dk_r = ka[e] - k0[e], dk_c = kb[e] - k0[e];
      if (std::fabs(dk_c) > 1e-12) worst = std::max(worst, std::fabs(dk_r / (factor * dk_c) - 1.0));
    }
    s.check("radius reading: to first order the resistor rule rescaled by (4k/r)² α_r/α", worst, 1e-3);
  }

  // The radius reading learns.
  {
    FlowLearningNetwork flow(n, tubes, lengths, {0, 1}, {10, 11, 12, 13});
    const double c0 = flow.mean_cost(task);
    flow.train(task, 2000, eta, 1e-4 * 2e-4 * 2e-4 / 16, FlowLearningNetwork::Rule::radius);  // α_r in m² Pa⁻²
    const double c1 = flow.mean_cost(task);
    s.check("radius reading: the allosteric task learnt", c1 / c0, 1e-8, "from " + std::to_string(c0) + " Pa^2");
    const auto regime = flow.free_regime(task[0].input);
    s.require("laminar and fully developed: Re below 100, entrance length under a tenth of a tube", regime.reynolds < 100 && regime.entrance_fraction < 0.1,
              "Re " + std::to_string(regime.reynolds) + ", entrance " + std::to_string(regime.entrance_fraction) + ", power " + std::to_string(regime.power * 1e6) + " µW");
    s.require("materials: no critical raw material", flow.describe().materials.critical().empty());
  }
  return s.done();
}
